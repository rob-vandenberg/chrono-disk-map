#pragma once

#include <QObject>
#include <QSize>
#include <QString>

// --- Version ------------------------------------------------------------
// window_place.h 1.0.42

// --- Version history ----------------------------------------------------
// v1.0.42: The size kept at 100% and the place, between runs, for every window; no title bar counted
// v1.0.31: Copied whole from Chrono IP Scanner 1.5.131
// v1.1.66: Initial release

class QWidget;

namespace chrono_disk_map {

// A window keeps its size and place between runs (application-requirements.md 2.3): the size at 100% (the size on
// screen divided by the UI scaling), so it opens right at every scale, once the person resized it; and its place,
// saved as it hides. The first
// time it opens at the size setScaledWindowSize gave it, centred on the main window. Without `rememberPlace` only
// the size is kept and the window is placed by its owner.
class WindowPlace : public QObject
{
public:
    WindowPlace(QWidget* window, const QString& key, bool rememberPlace = true);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void place();
    QWidget* m_window;
    QString m_key;
    bool m_rememberPlace;
    bool m_placed = false;
    bool m_resizedByPerson = false;
};

} // namespace chrono_disk_map
