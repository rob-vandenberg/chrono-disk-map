#include "language_switch.h"

#include <QApplication>
#include <QEvent>
#include <QTranslator>
#include <QWidget>

#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// language_switch.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 8.4)
// v1.3.111: Initial release: the language changes at once (changelist BW)

namespace chrono_disk_map {

namespace {

const QString settersName = QStringLiteral("chrono-translated-texts");

// The texts of one widget, set again when Qt tells the widget the language changed.
class TextSetters : public QObject
{
public:
    explicit TextSetters(QWidget* owner)
        : QObject(owner)
    {
        setObjectName(settersName);
        owner->installEventFilter(this);
    }

    void add(std::function<void()> setTexts) { m_setters.push_back(std::move(setTexts)); }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == parent() && event->type() == QEvent::LanguageChange) {
            for (const std::function<void()>& setTexts : m_setters) {
                setTexts();
            }
        }
        return false;
    }

private:
    std::vector<std::function<void()>> m_setters;
};

} // namespace

void showLanguage(const QString& code)
{
    static QTranslator program;
    static QTranslator qtTexts;
    static QString shown = QStringLiteral("en_US");
    if (code == shown) {
        return;
    }
    shown = code;
    QApplication::removeTranslator(&qtTexts);
    QApplication::removeTranslator(&program);
    // US English needs nothing above the file setUpApplication installed. A language whose file is missing shows
    // US English too.
    if (code != QLatin1String("en_US")
        && program.load(QStringLiteral(":/i18n/chrono-disk-map_%1").arg(code))) {
        QApplication::installTranslator(&program);
        if (qtTexts.load(QStringLiteral(":/i18n/qtbase_%1").arg(code))) {
            QApplication::installTranslator(&qtTexts);
        }
    }
}

void showTranslated(QWidget* owner, std::function<void()> setTexts)
{
    setTexts();
    auto* setters = dynamic_cast<TextSetters*>(owner->findChild<QObject*>(settersName, Qt::FindDirectChildrenOnly));
    if (setters == nullptr) {
        setters = new TextSetters(owner);
    }
    setters->add(std::move(setTexts));
}

} // namespace chrono_disk_map
