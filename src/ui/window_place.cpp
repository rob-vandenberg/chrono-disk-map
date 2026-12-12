#include "window_place.h"

#include "fixed_dialog.h"
#include "settings/program_scale.h"

#include <QEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QWidget>

// --- Version ------------------------------------------------------------
// window_place.cpp 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Copied whole from Chrono IP Scanner 1.5.131
// v1.1.66: Initial release

namespace chrono_disk_map {

namespace {

QSize scaled(const QSize& atFullSize)
{
    return {scaledSize(atFullSize.width()), scaledSize(atFullSize.height())};
}

} // namespace

QSize frameAround(const QWidget* window)
{
    return window->frameGeometry().size() - window->geometry().size();
}

WindowPlace::WindowPlace(QWidget* window, QSettings& settings, const QString& key, QSize first, QSize smallest)
    : QObject(window)
    , m_window(window)
    , m_settings(settings)
    , m_key(key)
    , m_first(first)
    , m_smallest(smallest)
{
    window->installEventFilter(this);
}

bool WindowPlace::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window && event->type() == QEvent::Show && !m_placed) {
        m_placed = true;
        place();
        // Some desktops tell the title bar's size only once the window is on screen: placed again then.
        QMetaObject::invokeMethod(this, &WindowPlace::place, Qt::QueuedConnection);
    }
    if (watched == m_window && event->type() == QEvent::Hide && m_placed) {
        // The size at 100%, so that it scales with the program; the place as it is.
        const double scale = programScale() / 100.0;
        m_settings.setValue(m_key + QStringLiteral("-size"), QSizeF(m_window->size()) / scale);
        m_settings.setValue(m_key + QStringLiteral("-position"), m_window->pos());
    }
    return QObject::eventFilter(watched, event);
}

void WindowPlace::place()
{
    const QSize frame = frameAround(m_window);
    // Never larger than the screen it opens on, so its buttons stay in reach; its smallest size neither.
    const QScreen* screen = m_window->screen();
    const QSize room = screen != nullptr ? screen->availableGeometry().size() - frame : QSize(1 << 20, 1 << 20);
    if (m_smallest.isValid()) {
        m_window->setMinimumSize((scaled(m_smallest) - frame).boundedTo(room));
    }
    const QSizeF kept = m_settings.value(m_key + QStringLiteral("-size")).toSizeF();
    const QPoint where = m_settings.value(m_key + QStringLiteral("-position")).toPoint();
    if (!kept.isEmpty()) {
        m_window->resize((kept * (programScale() / 100.0)).toSize().boundedTo(room));
    } else if (m_first.isValid()) {
        m_window->resize((scaled(m_first) - frame).boundedTo(room));
    }
    if (m_settings.contains(m_key + QStringLiteral("-position")) && QGuiApplication::screenAt(where + QPoint(1, 1)) != nullptr) {
        m_window->move(where);
    } else {
        centreOnMainWindow(m_window);
    }
}

} // namespace chrono_disk_map
