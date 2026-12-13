#include "window_place.h"

#include "fixed_dialog.h"
#include "settings/program_scale.h"

#include <QEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QWidget>

// --- Version ------------------------------------------------------------
// window_place.cpp 1.0.42

// --- Version history ----------------------------------------------------
// v1.0.42: The size kept at 100% and the place, between runs, for every window; no title bar counted
// v1.0.31: Copied whole from Chrono IP Scanner 1.5.131
// v1.1.66: Initial release

namespace chrono_disk_map {

namespace {

constexpr double largestPartOfScreen = 0.9;

} // namespace

WindowPlace::WindowPlace(QWidget* window, const QString& key, bool rememberPlace)
    : QObject(window)
    , m_window(window)
    , m_key(key)
    , m_rememberPlace(rememberPlace)
{
    window->installEventFilter(this);
}

bool WindowPlace::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window && event->type() == QEvent::Show && !m_placed) {
        m_placed = true;
        place();
    }
    // Only a size the person gave it is kept: one the program set, or the smallest size pushed on it at a small
    // scale, is not, or the window would grow a little at every run. The window system reports the person's own
    // resizing as a spontaneous event.
    if (watched == m_window && event->type() == QEvent::Resize && event->spontaneous() && m_window->isVisible())
        m_resizedByPerson = true;
    if (watched == m_window && event->type() == QEvent::Hide && m_placed) {
        // The size at 100%, so that it opens right at every scale; the place as it is. A maximized window keeps the
        // size it had before.
        QSettings settings;
        if (m_resizedByPerson && !m_window->isMaximized())
            settings.setValue(m_key + QStringLiteral("/size-at-full-scale"), QSizeF(m_window->size()) * 100.0 / programScale());
        if (m_rememberPlace)
            settings.setValue(m_key + QStringLiteral("/position"), m_window->pos());
    }
    return QObject::eventFilter(watched, event);
}

void WindowPlace::place()
{
    const QSettings settings;
    const QSizeF kept = settings.value(m_key + QStringLiteral("/size-at-full-scale")).toSizeF();
    if (!kept.isEmpty()) {
        // Never larger than the screen holds, so its buttons stay in reach (application-requirements.md 10.5.8)
        QSize size = (kept * programScale() / 100.0).toSize();
        if (const QScreen* screen = m_window->screen())
            size = size.boundedTo(screen->availableGeometry().size() * largestPartOfScreen);
        m_window->resize(size);
    }
    if (!m_rememberPlace)
        return;
    const QPoint where = settings.value(m_key + QStringLiteral("/position")).toPoint();
    if (settings.contains(m_key + QStringLiteral("/position")) && QGuiApplication::screenAt(where + QPoint(1, 1)) != nullptr)
        m_window->move(where);
    else
        centreOnMainWindow(m_window);
}

} // namespace chrono_disk_map
