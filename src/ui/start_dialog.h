#pragma once

#include <QDialog>

// --- Version ------------------------------------------------------------
// start_dialog.h 0.0.7

// --- Version history ----------------------------------------------------
// v0.0.7: Initial release

class MountTable;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QTabWidget;

// The start dialog "Choose your Space" (SPECIFICATION.md chapter 3): the real disk partitions, "/home" and "A
// folder", a Path row, and the Snapshots tab. It checks the chosen place before it asks for a scan.
class StartDialog : public QDialog
{
    Q_OBJECT

public:
    StartDialog(const MountTable& mounts, QWidget* parent = nullptr);

    QListWidget* placeList() const { return m_places; }
    QLineEdit* pathField() const { return m_path; }
    // Checks the path in the Path field and asks for its scan; a path that cannot be scanned shows why
    void startPath();

signals:
    void scanRequested(const QString& path);
    void snapshotRequested(const QString& file);

private:
    QWidget* createPlacesTab(const MountTable& mounts);
    QWidget* createSnapshotsTab();
    void choosePlace(QListWidgetItem* item);
    void startPlace(QListWidgetItem* item);
    void pickFolder(bool scanAtOnce);
    void pickSnapshot();
    void startSnapshot();

    QTabWidget* m_tabs = nullptr;
    QListWidget* m_places = nullptr;
    QLineEdit* m_path = nullptr;
    QLineEdit* m_snapshotFile = nullptr;
};

// Why a path cannot be scanned, or an empty text when it can.
QString whyNotScannable(const QString& path);
