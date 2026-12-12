#include "ui/start_dialog.h"

#include "core/mount_table.h"
#include "core/snapshot.h"

#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QSettings>
#include <QSizeGrip>
#include <QTabWidget>
#include <QUrl>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// start_dialog.cpp 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: The drop area has the theme's base colour (application-requirements.md 9.2)
// v0.2.19: Opening a snapshot: chosen, typed or dropped; a file that is no snapshot is refused
// v0.0.7: Initial release

namespace {

constexpr int pathRole = Qt::UserRole;
constexpr int pickFolderRole = Qt::UserRole + 1;
const QString lastPathKey = QStringLiteral("StartDialog/lastPath");

QString iconOf(PartitionKind kind)
{
    switch (kind) {
    case PartitionKind::solidState:
        return QStringLiteral(":/partition-solid-state.svg");
    case PartitionKind::removable:
        return QStringLiteral(":/partition-removable.svg");
    case PartitionKind::optical:
        return QStringLiteral(":/partition-optical.svg");
    case PartitionKind::hardDisk:
        break;
    }
    return QStringLiteral(":/partition-hard-disk.svg");
}

}  // namespace

QString whyNotScannable(const QString& path)
{
    if (path.trimmed().isEmpty())
        return QStringLiteral("No path was given.");
    const QFileInfo place(path);
    if (!place.exists())
        return QStringLiteral("The path does not exist.");
    if (!place.isDir())
        return QStringLiteral("The path is not a folder.");
    if (!place.isReadable() || !place.isExecutable())
        return QStringLiteral("You have no permission to read this folder.");
    return {};
}

StartDialog::StartDialog(const MountTable& mounts, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Choose your Space"));
    m_tabs = new QTabWidget(this);
    m_tabs->addTab(createPlacesTab(mounts), QStringLiteral("Drives or Paths"));
    m_tabs->addTab(createSnapshotsTab(), QStringLiteral("Snapshots"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 0);
    layout->addWidget(m_tabs);
    auto* grip = new QSizeGrip(this);
    layout->addWidget(grip, 0, Qt::AlignRight | Qt::AlignBottom);
    resize(330, 275);
    // Enter in a field starts what that field holds, once: no button reacts to Enter by itself
    for (QPushButton* button : findChildren<QPushButton*>()) {
        button->setAutoDefault(false);
        button->setDefault(false);
    }
}

QWidget* StartDialog::createPlacesTab(const MountTable& mounts)
{
    auto* page = new QWidget(this);
    m_places = new QListWidget(page);
    m_places->setViewMode(QListView::IconMode);
    m_places->setIconSize(QSize(32, 32));
    m_places->setGridSize(QSize(70, 70));  // four in a row in the dialog's 330 pixels (3.1.1)
    m_places->setResizeMode(QListView::Adjust);
    m_places->setMovement(QListView::Static);
    m_places->setWordWrap(true);
    m_places->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    for (const Partition& partition : mounts.realDiskPartitions()) {
        const QString mountPoint = QFile::decodeName(partition.mountPoint);
        const QString text = partition.label.isEmpty()
                                 ? QStringLiteral("(%1)").arg(mountPoint)
                                 : QStringLiteral("%1 (%2)").arg(partition.label, mountPoint);
        auto* item = new QListWidgetItem(QIcon(iconOf(partition.kind)), text, m_places);
        item->setData(pathRole, mountPoint);
    }
    auto* home = new QListWidgetItem(QIcon(QStringLiteral(":/place-home.svg")), QStringLiteral("/home"), m_places);
    home->setData(pathRole, QStringLiteral("/home"));
    auto* folder = new QListWidgetItem(QIcon(QStringLiteral(":/place-folder.svg")), QStringLiteral("A folder"),
                                       m_places);
    folder->setData(pickFolderRole, true);
    connect(m_places, &QListWidget::itemClicked, this, &StartDialog::choosePlace);
    // A double-click scans at once, on every desktop (a single click only selects, 3.1.3)
    connect(m_places, &QListWidget::itemDoubleClicked, this, &StartDialog::startPlace);

    auto* pathButton = new QPushButton(QStringLiteral("Path:"), page);
    m_path = new QLineEdit(page);
    m_path->setText(QSettings().value(lastPathKey).toString());
    auto* start = new QPushButton(QStringLiteral("Start"), page);
    connect(pathButton, &QPushButton::clicked, this, [this] { pickFolder(false); });
    connect(start, &QPushButton::clicked, this, &StartDialog::startPath);
    connect(m_path, &QLineEdit::returnPressed, this, &StartDialog::startPath);

    auto* row = new QHBoxLayout;
    row->addWidget(pathButton);
    row->addWidget(m_path, 1);
    row->addWidget(start);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->addWidget(m_places, 1);
    layout->addLayout(row);
    return page;
}

QWidget* StartDialog::createSnapshotsTab()
{
    auto* page = new QWidget(this);
    auto* area = new QLabel(QStringLiteral("Drop here a snapshot, or choose one"), page);
    area->setAlignment(Qt::AlignCenter);
    // The drop area has the theme's base colour, and follows a change of theme by itself
    area->setAutoFillBackground(true);
    area->setBackgroundRole(QPalette::Base);
    area->setFrameShape(QFrame::StyledPanel);
    area->setAcceptDrops(true);
    area->installEventFilter(this);
    m_dropArea = area;
    auto* fileButton = new QPushButton(QStringLiteral("File:"), page);
    m_snapshotFile = new QLineEdit(page);
    auto* start = new QPushButton(QStringLiteral("Start"), page);
    connect(fileButton, &QPushButton::clicked, this, &StartDialog::pickSnapshot);
    connect(start, &QPushButton::clicked, this, &StartDialog::startSnapshot);
    connect(m_snapshotFile, &QLineEdit::returnPressed, this, &StartDialog::startSnapshot);
    auto* row = new QHBoxLayout;
    row->addWidget(fileButton);
    row->addWidget(m_snapshotFile, 1);
    row->addWidget(start);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->addWidget(area, 1);
    layout->addLayout(row);
    return page;
}

void StartDialog::choosePlace(QListWidgetItem* item)
{
    if (item->data(pickFolderRole).toBool())
        pickFolder(true);  // "A folder": the folder picker, and the chosen folder is scanned at once
    else
        m_path->setText(item->data(pathRole).toString());
}

void StartDialog::startPlace(QListWidgetItem* item)
{
    if (item->data(pickFolderRole).toBool())
        return;  // the click already opened the folder picker
    m_path->setText(item->data(pathRole).toString());
    startPath();
}

void StartDialog::pickFolder(bool scanAtOnce)
{
    const QString folder = QFileDialog::getExistingDirectory(this, QStringLiteral("Choose a folder to scan"),
                                                             m_path->text());
    if (folder.isEmpty())
        return;
    m_path->setText(folder);
    if (scanAtOnce)  // "A folder" scans the chosen folder at once; the "Path:" button only fills the field
        startPath();
}

void StartDialog::startPath()
{
    const QString path = QDir::cleanPath(m_path->text().trimmed());
    const QString reason = whyNotScannable(path);
    if (!reason.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Choose your Space"),
                             QStringLiteral("Cannot scan \"%1\".\n%2").arg(m_path->text(), reason));
        return;  // the dialog stays open (3.1.4)
    }
    QSettings().setValue(lastPathKey, path);
    emit scanRequested(path);
    accept();
}

void StartDialog::pickSnapshot()
{
    const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("Choose a snapshot"),
                                                      m_snapshotFile->text(),
                                                      QStringLiteral("Snapshots (*.cdmsnap)"));
    if (!file.isEmpty())
        m_snapshotFile->setText(file);
}

void StartDialog::startSnapshot()
{
    // A file that is no snapshot shows why, and the dialog stays open (3.2.2)
    const QString file = m_snapshotFile->text().trimmed();
    QString error;
    if (file.isEmpty())
        error = QStringLiteral("Please choose a snapshot file.");
    else if (!QFileInfo(file).isFile())
        error = QStringLiteral("The file does not exist.");
    else
        looksLikeSnapshot(file, &error);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Choose your Space"),
                             QStringLiteral("\"%1\" cannot be opened.\n%2").arg(file, error));
        return;
    }
    // Only a snapshot that really opened closes the dialog: a damaged one is refused with the dialog still open
    bool opened = false;
    emit snapshotRequested(file, &opened);
    if (opened)
        accept();
}

bool StartDialog::eventFilter(QObject* watched, QEvent* event)
{
    // A snapshot dropped on the white area is opened (3.2.1)
    if (watched == m_dropArea && event->type() == QEvent::DragEnter) {
        auto* drag = static_cast<QDragEnterEvent*>(event);
        if (!drag->mimeData()->urls().isEmpty() && drag->mimeData()->urls().first().isLocalFile())
            drag->acceptProposedAction();
        return true;
    }
    if (watched == m_dropArea && event->type() == QEvent::Drop) {
        auto* drop = static_cast<QDropEvent*>(event);
        const QList<QUrl> urls = drop->mimeData()->urls();
        if (!urls.isEmpty() && urls.first().isLocalFile()) {
            drop->acceptProposedAction();
            m_snapshotFile->setText(urls.first().toLocalFile());
            startSnapshot();
        }
        return true;
    }
    return QDialog::eventFilter(watched, event);
}
