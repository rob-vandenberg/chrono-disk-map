#include "core/us_english.h"
#include "ui/c_message_box.h"
#include "ui/keyboard_shortcuts.h"
#include "ui/settings/appearance.h"
#include "ui/settings/key_capture_dialog.h"
#include "ui/settings/section_shortcuts.h"
#include "ui/settings/settings_sections.h"
#include "ui/settings/settings_window.h"
#include "ui/settings/theme.h"
#include "ui/app_settings.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>

// --- Version ------------------------------------------------------------
// test_keyboard_shortcuts.cpp 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Initial release (application-requirements.md section 19)

using namespace chrono_disk_map;

namespace {

// Clicks the button with these words in the message box that opens next, and says what the box said
void answerNextBox(const QString& words, QString* said = nullptr)
{
    QTimer::singleShot(0, [words, said] {
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box);
        if (said != nullptr)
            *said = box->text() + QLatin1Char('|') + box->informativeText();
        for (QAbstractButton* button : box->buttons())
            if (button->text() == words) {
                button->click();
                return;
            }
        QFAIL(qPrintable(QStringLiteral("No button \"%1\"").arg(words)));
    });
}

} // namespace

class TestKeyboardShortcuts : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        installUsEnglish();
        useProgramFont();
        QSettings().remove(QStringLiteral("keyboard-shortcuts"));
        m_store = std::make_unique<QSettings>(m_folder.filePath(QStringLiteral("settings.conf")), QSettings::IniFormat);
        m_appearance = std::make_unique<Appearance>(*m_store, Theme::Light);
    }

    void cleanup() { QSettings().remove(QStringLiteral("keyboard-shortcuts")); }

    void a_key_given_is_kept_and_the_standard_keys_are_not_written()
    {
        QAction back(QStringLiteral("Go &back"));
        back.setShortcut(QKeySequence(Qt::Key_Backspace));
        {
            KeyboardShortcuts shortcuts;
            shortcuts.add(QStringLiteral("go-back"), &back);
            QCOMPARE(shortcuts.nameOf(QStringLiteral("go-back")), QStringLiteral("Go back"));
            shortcuts.save({{QStringLiteral("go-back"), {QKeySequence(Qt::ALT | Qt::Key_Left)}}});
        }
        QCOMPARE(QSettings().value(QStringLiteral("keyboard-shortcuts/go-back")).toStringList(),
                 QStringList(QStringLiteral("Alt+Left")));
        // The next run: the action starts with its standard key and gets the kept one
        back.setShortcut(QKeySequence(Qt::Key_Backspace));
        KeyboardShortcuts next;
        next.add(QStringLiteral("go-back"), &back);
        next.load();
        QCOMPARE(back.shortcuts(), QList<QKeySequence>({QKeySequence(Qt::ALT | Qt::Key_Left)}));
        // Back to the standard key: nothing is written down
        next.save({{QStringLiteral("go-back"), {QKeySequence(Qt::Key_Backspace)}}});
        QVERIFY(!QSettings().contains(QStringLiteral("keyboard-shortcuts/go-back")));
    }

    void the_list_shows_every_key_with_its_buttons_and_no_key_in_grey()
    {
        Actions actions;
        SettingsWindow window(*m_store, *m_appearance, AppSettings(), nullptr, nullptr, &actions.shortcuts);
        auto* section = qobject_cast<ShortcutsSection*>(window.section(settings_sections::keyboardShortcuts));
        QVERIFY(section);
        QStringList texts;
        for (const QLabel* label : section->findChildren<QLabel*>())
            if (label->isVisibleTo(section) || !label->isHidden())
                texts << label->text();
        QVERIFY(texts.contains(QStringLiteral("Go back")));
        QVERIFY(texts.contains(QStringLiteral("no key")));
        // Two keys for More detail: one +, two ×; one × for Go back; + only for About
        int plus = 0;
        int cross = 0;
        for (const QToolButton* button : section->findChildren<QToolButton*>()) {
            if (button->isHidden())
                continue;
            plus += button->text() == QStringLiteral("+");
            cross += button->text() == QStringLiteral("×");
        }
        QCOMPARE(plus, 3);
        QCOMPARE(cross, 3);
    }

    void a_key_of_another_action_is_moved_only_after_ok()
    {
        Actions actions;
        SettingsWindow window(*m_store, *m_appearance, AppSettings(), nullptr, nullptr, &actions.shortcuts);
        auto* section = qobject_cast<ShortcutsSection*>(window.section(settings_sections::keyboardShortcuts));
        QVERIFY(section);
        QString said;
        answerNextBox(QStringLiteral("Cancel"), &said);
        section->giveKey(QStringLiteral("about"), QKeySequence(Qt::Key_Backspace));
        QCOMPARE(said, QStringLiteral("This key has already been assigned|Backspace is assigned to \"Go back\". "
                                      "Reassign it to \"About\"?"));
        QVERIFY(section->shownKeys(QStringLiteral("about")).isEmpty());
        QVERIFY(!section->hasChanges());
        answerNextBox(QStringLiteral("OK"));
        section->giveKey(QStringLiteral("about"), QKeySequence(Qt::Key_Backspace));
        QCOMPARE(section->shownKeys(QStringLiteral("about")), QList<QKeySequence>({QKeySequence(Qt::Key_Backspace)}));
        QVERIFY(section->shownKeys(QStringLiteral("go-back")).isEmpty());
        QVERIFY(section->hasChanges());
        // The keys work at once, while the window is open, and are kept only by OK (application-requirements.md 5.2)
        QCOMPARE(actions.about.shortcuts(), QList<QKeySequence>({QKeySequence(Qt::Key_Backspace)}));
        QVERIFY(actions.back.shortcuts().isEmpty());
        QVERIFY(!QSettings().contains(QStringLiteral("keyboard-shortcuts/about")));
        section->apply();
        QVERIFY(QSettings().contains(QStringLiteral("keyboard-shortcuts/about")));
    }

    void a_reserved_key_is_refused_and_restore_defaults_brings_the_standard_keys()
    {
        Actions actions;
        SettingsWindow window(*m_store, *m_appearance, AppSettings(), nullptr, nullptr, &actions.shortcuts);
        auto* section = qobject_cast<ShortcutsSection*>(window.section(settings_sections::keyboardShortcuts));
        QVERIFY(section);
        QString said;
        answerNextBox(QStringLiteral("OK"), &said);
        section->giveKey(QStringLiteral("about"), QKeySequence(Qt::Key_Tab));
        QCOMPARE(said, QStringLiteral("The Tab key is reserved and cannot be assigned.|"));
        QVERIFY(section->shownKeys(QStringLiteral("about")).isEmpty());
        // × removes at once, without a question
        QToolButton* remove = nullptr;
        for (QToolButton* button : section->findChildren<QToolButton*>())
            if (!button->isHidden() && button->text() == QStringLiteral("×") && remove == nullptr)
                remove = button;
        QVERIFY(remove);
        remove->click();
        QVERIFY(section->hasChanges());
        QVERIFY(actions.back.shortcuts().isEmpty());
        // Cancel puts the keys back
        section->revert();
        QCOMPARE(actions.back.shortcuts(), QList<QKeySequence>({QKeySequence(Qt::Key_Backspace)}));
        section->showDefaults();
        QVERIFY(!section->hasChanges());
    }

    void the_new_key_dialog_takes_a_key_and_esc_cancels()
    {
        KeyCaptureDialog ask(QStringLiteral("About"));
        QCOMPARE(ask.windowTitle(), QStringLiteral("Press the new key"));
        QTimer::singleShot(0, &ask, [&ask] {
            QTest::keyClick(&ask, Qt::Key_Control, Qt::ControlModifier);  // Ctrl alone is no key
            QVERIFY(ask.isVisible());
            QTest::keyClick(&ask, Qt::Key_K, Qt::ControlModifier);
        });
        QCOMPARE(ask.exec(), int(QDialog::Accepted));
        QCOMPARE(ask.key(), QKeySequence(Qt::CTRL | Qt::Key_K));
        KeyCaptureDialog cancelled(QStringLiteral("About"));
        QTimer::singleShot(0, &cancelled, [&cancelled] { QTest::keyClick(&cancelled, Qt::Key_Escape); });
        QCOMPARE(cancelled.exec(), int(QDialog::Rejected));
        QVERIFY(cancelled.key().isEmpty());
    }

private:
    // Three actions as the main window has them: one key, two keys, none
    struct Actions
    {
        QAction back{QStringLiteral("Go back")};
        QAction more{QStringLiteral("More detail")};
        QAction about{QStringLiteral("About")};
        KeyboardShortcuts shortcuts;
        Actions()
        {
            back.setShortcut(QKeySequence(Qt::Key_Backspace));
            more.setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_Plus), QKeySequence(Qt::CTRL | Qt::Key_Equal)});
            shortcuts.add(QStringLiteral("go-back"), &back);
            shortcuts.add(QStringLiteral("more-detail"), &more);
            shortcuts.add(QStringLiteral("about"), &about);
        }
    };

    QTemporaryDir m_folder;
    std::unique_ptr<QSettings> m_store;
    std::unique_ptr<Appearance> m_appearance;
};

QTEST_MAIN(TestKeyboardShortcuts)
#include "test_keyboard_shortcuts.moc"
