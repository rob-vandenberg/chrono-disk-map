#include "settings/section_shortcuts.h"

#include "keyboard_shortcuts.h"
#include "settings/key_capture_dialog.h"
#include "settings/program_scale.h"
#include "ui/c_message_box.h"

#include <QGridLayout>
#include <QLabel>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_shortcuts.cpp 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Initial release (application-requirements.md section 19)

namespace chrono_disk_map {

namespace {

// The columns of the list (19.2 item 2): the name, the key, × and +
enum Column { nameColumn, keyColumn, removeColumn, buttonGapColumn, addColumn };

// Between the key and the buttons (19.2 item 7), and the standard gaps between the rest
constexpr int keyToButtons = 24;
constexpr int nameToKey = 12;
constexpr int betweenButtons = 6;
constexpr int betweenRows = 6;

QString keyName(const QKeySequence& key)
{
    return key.toString(QKeySequence::NativeText);
}

} // namespace

ShortcutsSection::ShortcutsSection(const SettingsContext& context)
    : m_shortcuts(context.shortcuts)
    , m_list(new QWidget)
    , m_grid(new QGridLayout(m_list))
{
    // One list that scrolls, as high as the window leaves (19.2 item 1)
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(m_list);
    rows()->addWidget(scroll, 1);
    fillHeight();
    whenScaled(this, [this] { fillList(); });
}

void ShortcutsSection::load()
{
    m_keys.clear();
    if (m_shortcuts != nullptr)
        for (const KeyboardShortcuts::Entry& entry : m_shortcuts->entries())
            m_keys.insert(entry.id, m_shortcuts->keysOf(entry.id));
    m_loaded = m_keys;
    fillList();
}

void ShortcutsSection::apply()
{
    if (m_shortcuts != nullptr)
        m_shortcuts->save(m_keys);
    m_loaded = m_keys;
}

void ShortcutsSection::showDefaults()
{
    if (m_shortcuts == nullptr)
        return;
    for (const KeyboardShortcuts::Entry& entry : m_shortcuts->entries())
        m_keys.insert(entry.id, entry.standard);
    fillList();
    emit changed();
}

void ShortcutsSection::store()
{
    if (m_shortcuts != nullptr)
        m_shortcuts->show(m_keys);
}

void ShortcutsSection::revert()
{
    if (m_shortcuts != nullptr)
        m_shortcuts->show(m_loaded);
}

bool ShortcutsSection::hasChanges() const
{
    return m_keys != m_loaded;
}

void ShortcutsSection::fillList()
{
    // Later, not now: the button that was clicked may still be busy with its click
    while (QLayoutItem* item = m_grid->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
    for (int row = 0; row < m_grid->rowCount(); ++row)
        m_grid->setRowStretch(row, 0);
    m_grid->setHorizontalSpacing(0);
    m_grid->setVerticalSpacing(scaledSize(betweenRows));
    m_grid->setColumnStretch(nameColumn, 1);
    m_grid->setColumnMinimumWidth(buttonGapColumn, scaledSize(betweenButtons));
    if (m_shortcuts == nullptr)
        return;
    int row = 0;
    for (const KeyboardShortcuts::Entry& entry : m_shortcuts->entries()) {
        const QString id = entry.id;
        auto* name = new QLabel(m_shortcuts->nameOf(id));
        name->setWordWrap(true);  // a long name wraps onto more lines (19.2 item 2)
        name->setContentsMargins(0, 0, scaledSize(nameToKey), 0);
        m_grid->addWidget(name, row, nameColumn, Qt::AlignVCenter);
        const QList<QKeySequence> keys = m_keys.value(id);
        auto button = [this](const QString& text, int column, int at) {
            auto* made = new QToolButton;
            made->setText(text);
            m_grid->addWidget(made, at, column, Qt::AlignVCenter);
            return made;
        };
        auto* add = button(QStringLiteral("+"), addColumn, row);
        add->setAccessibleName(tr("Add a key"));
        add->setObjectName(QStringLiteral("add-") + id);
        connect(add, &QToolButton::clicked, this, [this, id] { addKey(id); });
        if (keys.isEmpty()) {
            // "no key" in grey, where the keys stand, and only + (19.2 item 4)
            auto* none = new QLabel(tr("no key"));
            none->setForegroundRole(QPalette::PlaceholderText);
            none->setContentsMargins(0, 0, scaledSize(keyToButtons), 0);
            m_grid->addWidget(none, row, keyColumn, Qt::AlignVCenter);
            ++row;
            continue;
        }
        // Every key on its own row, + only on the first (19.2 items 3 and 5)
        for (const QKeySequence& key : keys) {
            auto* shown = new QLabel(keyName(key));
            shown->setContentsMargins(0, 0, scaledSize(keyToButtons), 0);
            m_grid->addWidget(shown, row, keyColumn, Qt::AlignVCenter);
            auto* remove = button(QStringLiteral("×"), removeColumn, row);
            remove->setAccessibleName(tr("Remove this key"));
            connect(remove, &QToolButton::clicked, this, [this, id, key] { removeKey(id, key); });
            ++row;
        }
    }
    m_grid->setRowStretch(row, 1);
}

void ShortcutsSection::addKey(const QString& id)
{
    KeyCaptureDialog ask(m_shortcuts->nameOf(id), window());
    if (ask.exec() != QDialog::Accepted || ask.key().isEmpty())
        return;
    giveKey(id, ask.key());
}

void ShortcutsSection::giveKey(const QString& id, const QKeySequence& key)
{
    const QString title = tr("Keyboard shortcuts");
    // A key the program keeps for itself (19.6)
    if (KeyboardShortcuts::isReserved(key)) {
        CMessageBox::warning(window(), title, tr("The %1 key is reserved and cannot be assigned.").arg(keyName(key)));
        return;
    }
    if (m_keys.value(id).contains(key))
        return;
    // Every action works in the whole main window, so a key of another action would be ambiguous (19.5)
    for (auto other = m_keys.begin(); other != m_keys.end(); ++other) {
        if (other.key() == id || !other.value().contains(key))
            continue;
        CMessageBox ask(CMessageBox::Question, title, tr("This key has already been assigned"),
                        CMessageBox::Ok | CMessageBox::Cancel, window());
        ask.setInformativeText(tr("%1 is assigned to \"%2\". Reassign it to \"%3\"?")
                                   .arg(keyName(key), m_shortcuts->nameOf(other.key()), m_shortcuts->nameOf(id)));
        ask.setDefaultButton(CMessageBox::Cancel);
        if (ask.exec() != CMessageBox::Ok)
            return;
        other.value().removeAll(key);
        break;
    }
    m_keys[id].append(key);
    fillList();
    emit changed();
}

void ShortcutsSection::removeKey(const QString& id, const QKeySequence& key)
{
    // At once, without a question (19.4)
    m_keys[id].removeAll(key);
    fillList();
    emit changed();
}

SettingsSection* createShortcutsSection(const SettingsContext& context)
{
    return new ShortcutsSection(context);
}

} // namespace chrono_disk_map
