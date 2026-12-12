#pragma once

#include <QObject>
#include <QSize>
#include <QString>

// --- Version ------------------------------------------------------------
// window_place.h 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Copied whole from Chrono IP Scanner 1.5.131
// v1.1.66: Initial release

class QSettings;
class QWidget;

namespace chrono_disk_map {

// A window keeps its size and position (APPLICATION-REQUIREMENTS.md, section 2.2): it opens where it was left; the
// first time at `first` and centred on the main window. `first` and `smallest` are at 100%, the title bar included,
// and scale; an empty one is the window's own.
class WindowPlace : public QObject
{
public:
    WindowPlace(QWidget* window, QSettings& settings, const QString& key, QSize first = {}, QSize smallest = {});

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void place();
    QWidget* m_window;
    QSettings& m_settings;
    QString m_key;
    QSize m_first;
    QSize m_smallest;
    bool m_placed = false;
};

// The size of the title bar and the frame around the window, now that it shows; nothing before.
QSize frameAround(const QWidget* window);

} // namespace chrono_disk_map
