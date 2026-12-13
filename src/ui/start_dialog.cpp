#include "ui/start_dialog.h"
#include "window_place.h"
#include "ui/settings/program_scale.h"
#include "ui/settings/scaled_sizes.h"

#include "core/mount_table.h"
#include "core/snapshot.h"
#include "ui/language_switch.h"

#include <QCoreApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QFontMetrics>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include "ui/c_message_box.h"
#include <QMimeData>
#include <QPushButton>
#include <QSettings>
#include <QSizeGrip>
#include <QTabWidget>
#include <QUrl>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// start_dialog.cpp 1.0.42

// --- Version history ----------------------------------------------------
// v1.0.42: Its size kept between runs (2.3)
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v1.0.39: "A folder...": a dialog opens next (the owner)
// v1.0.35: Place icons 64 px, names 120 px wide on one line (the owner)
// v1.0.30: Every size at 100%, scaled with the UI scaling (application-requirements.md 10)
// v1.0.29: Every text through tr(), set again on a change of language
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
        return QCoreApplication::translate("StartDialog", "No path was given.");
    const QFileInfo place(path);
    if (!place.exists())
        return QCoreApplication::translate("StartDialog", "The path does not exist.");
    if (!place.isDir())
        return QCoreApplication::translate("StartDialog", "The path is not a folder.");
    if (!place.isReadable() || !place.isExecutable())
        return QCoreApplication::translate("StartDialog", "You have no permission to read this folder.");
    return {};
}

StartDialog::StartDialog(const MountTable& mounts, QWidget* parent)
    : QDialog(parent)
{
    m_tabs = new QTabWidget(this);
    m_tabs->addTab(createPlacesTab(mounts), QString());
    m_tabs->addTab(createSnapshotsTab(), QString());
    // Every text in the language in use, and again when it changes (application-requirements.md 8.4)
    chrono_disk_map::showTranslated(this, [this] {
        setWindowTitle(tr("Choose your Space"));
        m_tabs->setTabText(0, tr("Drives or Paths"));
        m_tabs->setTabText(1, tr("Snapshots"));
        m_folderItem->setText(tr("A folder..."));
        m_pathButton->setText(tr("Path:"));
        m_startPath->setText(tr("Start"));
        static_cast<QLabel*>(m_dropArea)->setText(tr("Drop here a snapshot, or choose one"));
        m_fileButton->setText(tr("File:"));
        m_startSnapshot->setText(tr("Start"));
    });
    auto* layout = new QVBoxLayout(this);
    chrono_disk_map::setScaledMargins(layout, QMargins(4, 4, 4, 0));
    layout->addWidget(m_tabs);
    auto* grip = new QSizeGrip(this);
    layout->addWidget(grip, 0, Qt::AlignRight | Qt::AlignBottom);
    chrono_disk_map::setScaledWindowSize(this, QSize(520, 350));  // the owner, Q55: its size at 100%, kept and scaled
    // Its size kept between runs (2.3); its place is the middle of the view area, set by the main window (chapter 3)
    new chrono_disk_map::WindowPlace(this, QStringLiteral("start-dialog"), false);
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
    // Icons of 64 px with their name on one line, 120 px wide, below them (the owner, 12 December 2026); a longer
    // name ends in "…". The cell is as high as the icon, the line of text and the room around them.
    chrono_disk_map::whenScaled(m_places, [this] {
        constexpr int iconSide = 64;
        constexpr int textWidth = 120;
        constexpr int roomAround = 12;
        const int textHeight = QFontMetrics(chrono_disk_map::programFontAtFullSize()).height();
        m_places->setIconSize(QSize(chrono_disk_map::scaledSize(iconSide), chrono_disk_map::scaledSize(iconSide)));
        m_places->setGridSize(QSize(chrono_disk_map::scaledSize(textWidth),
                                    chrono_disk_map::scaledSize(iconSide + textHeight + roomAround)));
    });
    m_places->setResizeMode(QListView::Adjust);
    m_places->setMovement(QListView::Static);
    m_places->setWordWrap(false);
    m_places->setTextElideMode(Qt::ElideRight);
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
    auto* folder = new QListWidgetItem(QIcon(QStringLiteral(":/place-folder.svg")), QString(), m_places);
    folder->setData(pickFolderRole, true);
    m_folderItem = folder;
    connect(m_places, &QListWidget::itemClicked, this, &StartDialog::choosePlace);
    // A double-click scans at once, on every desktop (a single click only selects, 3.1.3)
    connect(m_places, &QListWidget::itemDoubleClicked, this, &StartDialog::startPlace);

    auto* pathButton = new QPushButton(page);
    m_pathButton = pathButton;
    m_path = new QLineEdit(page);
    m_path->setText(QSettings().value(lastPathKey).toString());
    auto* start = new QPushButton(page);
    m_startPath = start;
    connect(pathButton, &QPushButton::clicked, this, [this] { pickFolder(false); });
    connect(start, &QPushButton::clicked, this, &StartDialog::startPath);
    connect(m_path, &QLineEdit::returnPressed, this, &StartDialog::startPath);

    auto* row = new QHBoxLayout;
    row->addWidget(pathButton);
    row->addWidget(m_path, 1);
    row->addWidget(start);
    auto* layout = new QVBoxLayout(page);
    chrono_disk_map::setScaledMargins(layout, QMargins(2, 2, 2, 2));
    layout->addWidget(m_places, 1);
    layout->addLayout(row);
    return page;
}

QWidget* StartDialog::createSnapshotsTab()
{
    auto* page = new QWidget(this);
    auto* area = new QLabel(page);
    area->setAlignment(Qt::AlignCenter);
    // The drop area has the theme's base colour, and follows a change of theme by itself
    area->setAutoFillBackground(true);
    area->setBackgroundRole(QPalette::Base);
    area->setFrameShape(QFrame::StyledPanel);
    area->setAcceptDrops(true);
    area->installEventFilter(this);
    m_dropArea = area;
    auto* fileButton = new QPushButton(page);
    m_fileButton = fileButton;
    m_snapshotFile = new QLineEdit(page);
    auto* start = new QPushButton(page);
    m_startSnapshot = start;
    connect(fileButton, &QPushButton::clicked, this, &StartDialog::pickSnapshot);
    connect(start, &QPushButton::clicked, this, &StartDialog::startSnapshot);
    connect(m_snapshotFile, &QLineEdit::returnPressed, this, &StartDialog::startSnapshot);
    auto* row = new QHBoxLayout;
    row->addWidget(fileButton);
    row->addWidget(m_snapshotFile, 1);
    row->addWidget(start);
    auto* layout = new QVBoxLayout(page);
    chrono_disk_map::setScaledMargins(layout, QMargins(2, 2, 2, 2));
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
    const QString folder = QFileDialog::getExistingDirectory(this, tr("Choose a folder to scan"),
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
        CMessageBox::warning(this, tr("Choose your Space"),
                             tr("Cannot scan \"%1\".\n%2").arg(m_path->text(), reason));
        return;  // the dialog stays open (3.1.4)
    }
    QSettings().setValue(lastPathKey, path);
    emit scanRequested(path);
    accept();
}

void StartDialog::pickSnapshot()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Choose a snapshot"),
                                                      m_snapshotFile->text(),
                                                      tr("Snapshots (*.cdmsnap)"));
    if (!file.isEmpty())
        m_snapshotFile->setText(file);
}

void StartDialog::startSnapshot()
{
    // A file that is no snapshot shows why, and the dialog stays open (3.2.2)
    const QString file = m_snapshotFile->text().trimmed();
    QString error;
    if (file.isEmpty())
        error = tr("Please choose a snapshot file.");
    else if (!QFileInfo(file).isFile())
        error = tr("The file does not exist.");
    else
        looksLikeSnapshot(file, &error);
    if (!error.isEmpty()) {
        CMessageBox::warning(this, tr("Choose your Space"),
                             tr("\"%1\" cannot be opened.\n%2").arg(file, error));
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
