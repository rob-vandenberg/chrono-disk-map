#pragma once

#include <QDialog>

// --- Version ------------------------------------------------------------
// start_dialog.h 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: The buttons and the folder item kept, for their texts in another language
// v0.2.19: Opening a snapshot: chosen, typed or dropped
// v0.0.7: Initial release

class MountTable;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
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
    QLineEdit* snapshotField() const { return m_snapshotFile; }
    // Checks the snapshot file in the File field and asks for it to be opened; a file that is no snapshot shows why
    void startSnapshot();

signals:
    void scanRequested(const QString& path);
    // The receiver opens the snapshot and sets opened (when given) to whether it could; the dialog stays open if not
    void snapshotRequested(const QString& file, bool* opened);

private:
    QWidget* createPlacesTab(const MountTable& mounts);
    QWidget* createSnapshotsTab();
    void choosePlace(QListWidgetItem* item);
    void startPlace(QListWidgetItem* item);
    void pickFolder(bool scanAtOnce);
    void pickSnapshot();
    bool eventFilter(QObject* watched, QEvent* event) override;

    QTabWidget* m_tabs = nullptr;
    QListWidget* m_places = nullptr;
    QLineEdit* m_path = nullptr;
    QLineEdit* m_snapshotFile = nullptr;
    QWidget* m_dropArea = nullptr;
    QListWidgetItem* m_folderItem = nullptr;
    QPushButton* m_pathButton = nullptr;
    QPushButton* m_startPath = nullptr;
    QPushButton* m_fileButton = nullptr;
    QPushButton* m_startSnapshot = nullptr;
};

// Why a path cannot be scanned, or an empty text when it can.
QString whyNotScannable(const QString& path);
