#include "ui/export_window.h"
#include "ui/settings/appearance.h"

#include "core/export_configurations.h"
#include "core/filter_run.h"
#include "core/snapshot.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressDialog>
#include <QSaveFile>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// export_window.cpp 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Noto Sans Mono for the preview and the template (application-requirements.md 14)
// v0.3.25: Every icon is drawn by us, none taken from the desktop's theme
// v0.2.19: The snapshot is written as a binary file
// v0.2.18: Initial release

namespace {
constexpr qint64 previewLength = 100000;  // characters: a big tree shows its first part ("partial data", 13.1.7)
constexpr int previewBudgetMilliseconds = 15;

// The items of the template editors' right-click menu (13.1.8): submenu path, then the text it inserts
struct InsertItem
{
    const char* path;
    const char* text;
};
const InsertItem insertItems[] = {
    {"Tags/Folder\\/File/Path", "<%pathfile%>"},
    {"Tags/Folder\\/File/Path", "<%path%>"},
    {"Tags/Folder\\/File/Path", "<%file%>"},
    {"Tags/Folder\\/File/Path", "<%filename%>"},
    {"Tags/Folder\\/File/Path", "<%fileext%>"},
    {"Tags/Folder\\/File/Size", "<%size%>"},
    {"Tags/Folder\\/File/Size", "<%sizebytes%>"},
    {"Tags/Folder\\/File/Size", "<%disksize%>"},
    {"Tags/Folder\\/File/Size", "<%disksizebytes%>"},
    {"Tags/Folder\\/File/Date and Time/File create", "<%filecreatedate%>"},
    {"Tags/Folder\\/File/Date and Time/File create", "<%filecreatetime%>"},
    {"Tags/Folder\\/File/Date and Time/File create", "<%filecreateage%>"},
    {"Tags/Folder\\/File/Date and Time/File modify", "<%filemodifydate%>"},
    {"Tags/Folder\\/File/Date and Time/File modify", "<%filemodifytime%>"},
    {"Tags/Folder\\/File/Date and Time/File modify", "<%filemodifyage%>"},
    {"Tags/Folder\\/File/Date and Time/File access", "<%fileaccessdate%>"},
    {"Tags/Folder\\/File/Date and Time/File access", "<%fileaccesstime%>"},
    {"Tags/Folder\\/File/Date and Time/File access", "<%fileaccessage%>"},
    {"Tags/Folder\\/File/Attributes", "<%isfile%>"},
    {"Tags/Folder\\/File/Attributes", "<%isfolder%>"},
    {"Tags/Folder\\/File/Attributes", "<%iscontainer%>"},
    {"Tags/Folder\\/File/Attributes", "<%containsfiles%>"},
    {"Tags/Folder\\/File/Attributes", "<%containsfolders%>"},
    {"Tags/Folder\\/File/Attributes", "<%containscontainers%>"},
    {"Tags/Folder\\/File/Attributes", "<%nestinglevel%>"},
    {"Tags/Counters", "<%count%>"},
    {"Tags/Counters", "<%filecount%>"},
    {"Tags/Counters", "<%foldercount%>"},
    {"Tags/Counters", "<%containercount%>"},
    {"Tags/Counters", "<%localcount%>"},
    {"Tags/Counters", "<%localfilecount%>"},
    {"Tags/Counters", "<%localfoldercount%>"},
    {"Tags/Counters", "<%localcontainercount%>"},
    {"Commands/Formatting", "{&br}"},
    {"Commands/Formatting", "{&tab}"},
    {"Commands/Formatting", "{leftpad{text}{padtext}{length}}"},
    {"Commands/Formatting", "{rightpad{text}{padtext}{length}}"},
    {"Commands/Special chars", "{&curlyop}"},
    {"Commands/Special chars", "{&curlycl}"},
    {"Commands/Special chars", "{&angleop}"},
    {"Commands/Special chars", "{&anglecl}"},
    {"Commands/Scripting", "{script}"},
    {"Commands/Scripting", "{nest{text}}"},
    {"Commands/Scripting", "{if{v1}==v2?{result}}"},
    {"Commands/Scripting", "{if{v1}==v2?{result}:{else}}"},
};

// "Text file (*.txt)|*.txt" becomes the file dialog's "Text file (*.txt)" and the suffix "txt"
QPair<QString, QString> splitExtension(const QString& extension)
{
    const QString description = extension.section(QLatin1Char('|'), 0, 0).trimmed();
    QString pattern = extension.section(QLatin1Char('|'), 1, 1).trimmed();
    if (pattern.isEmpty())
        pattern = description;
    const QString suffix = pattern.section(QLatin1Char('.'), -1).remove(QLatin1Char('*')).remove(QLatin1Char(')'));
    QString filter = description.isEmpty() ? pattern : description;
    if (!filter.contains(QLatin1Char('(')) && !pattern.isEmpty())
        filter += QStringLiteral(" (") + pattern + QStringLiteral(")");
    return {filter, suffix};
}
}  // namespace

ExportWindow::ExportWindow(const FileTree& tree, NodeIndex focus, const FilterRun* filter, QWidget* parent)
    : QDialog(parent), m_tree(tree), m_focus(focus), m_filter(filter), m_configurations(loadExportConfigurations())
{
    setWindowTitle(QStringLiteral("Chrono Disk Map - Export current view focus"));
    setSizeGripEnabled(true);
    resize(760, 560);

    auto* bar = new QToolBar(this);
    auto addTool = [bar](const char* icon, const QString& text) {
        QAction* action = bar->addAction(QIcon(QStringLiteral(":/icon-%1.svg").arg(QLatin1String(icon))), text);
        action->setToolTip(text);
        return action;
    };
    exportAction = addTool("export-save", QStringLiteral("Export to file"));
    bar->addSeparator();
    storeAction = addTool("export-store", QStringLiteral("Store configuration"));
    deleteAction = addTool("export-delete", QStringLiteral("Delete configuration"));
    bar->addSeparator();
    importAction = addTool("export-import", QStringLiteral("Import configuration"));
    exportConfigurationAction = addTool("export-export", QStringLiteral("Export configuration"));

    m_editButton = new QToolButton(this);
    m_editButton->setCheckable(true);
    m_editButton->setIcon(QIcon(QStringLiteral(":/icon-pencil.svg")));
    m_editButton->setToolTip(QStringLiteral("Edit configuration"));
    m_editButton->setText(QStringLiteral("Edit configuration"));
    m_list = new QComboBox(this);
    m_list->setObjectName(QStringLiteral("configurations"));
    auto* row = new QHBoxLayout;
    row->addWidget(new QLabel(QStringLiteral("Configuration"), this));
    row->addWidget(m_editButton);
    row->addWidget(m_list, 1);

    // Global parameters
    auto* global = new QWidget(this);
    m_fileName = new QLineEdit(global);
    m_fileExtension = new QLineEdit(global);
    m_fileExtension->setPlaceholderText(QStringLiteral("Example: TextFile|*.txt"));
    m_blockSorting = new QComboBox(global);
    m_blockSorting->addItems({QStringLiteral("It doesn't matter"), QStringLiteral("Files first"), QStringLiteral("Folders first")});
    m_fineSorting = new QComboBox(global);
    m_fineSorting->addItems({QStringLiteral("It doesn't matter"), QStringLiteral("Sort by size"), QStringLiteral("Sort by name")});
    m_descending = new QCheckBox(QStringLiteral("Descending"), global);
    auto* fine = new QHBoxLayout;
    fine->addWidget(m_fineSorting, 1);
    fine->addWidget(m_descending);
    auto* form = new QFormLayout(global);
    form->addRow(QStringLiteral("Preferred file name"), m_fileName);
    form->addRow(QStringLiteral("Preferred file extension"), m_fileExtension);
    form->addRow(QStringLiteral("Block sorting"), m_blockSorting);
    form->addRow(QStringLiteral("Fine sorting"), fine);

    m_header = makeTemplateEditor();
    m_detail = makeTemplateEditor();
    m_footer = makeTemplateEditor();
    m_tabs = new QTabWidget(this);
    m_tabs->addTab(global, QStringLiteral("Global parameters"));
    m_tabs->addTab(m_header, QStringLiteral("Header"));
    m_tabs->addTab(m_detail, QStringLiteral("Detail"));
    m_tabs->addTab(m_footer, QStringLiteral("Footer"));

    m_binaryNote = new QLabel(QStringLiteral("This is a hard coded binary configuration, edit and preview not available"), this);
    m_binaryNote->setAlignment(Qt::AlignCenter);
    m_previewLabel = new QLabel(QStringLiteral("Preview (may show partial data)"), this);
    m_preview = new QPlainTextEdit(this);
    m_preview->setReadOnly(true);
    m_preview->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_preview->setFont(chrono_disk_map::monospacedFont());

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 0, 4, 4);
    layout->addWidget(bar);
    layout->addLayout(row);
    layout->addWidget(m_tabs, 1);
    layout->addWidget(m_binaryNote, 1);
    layout->addWidget(m_previewLabel);
    layout->addWidget(m_preview, 2);

    m_previewWaiting.setSingleShot(true);
    m_previewWaiting.setInterval(150);
    connect(&m_previewWaiting, &QTimer::timeout, this, [this] {
        m_preview->clear();
        m_previewBuffer.clear();
        const ExportConfiguration configuration = currentConfiguration();
        m_previewGenerator.reset();
        if (configuration.binary)
            return;
        m_previewGenerator = std::make_unique<ExportGenerator>(m_tree, m_focus, m_filter, configuration,
                                                               QDateTime::currentSecsSinceEpoch());
        m_previewTimer.start();
    });
    m_previewTimer.setInterval(5);
    connect(&m_previewTimer, &QTimer::timeout, this, &ExportWindow::previewSome);

    connect(m_list, &QComboBox::currentIndexChanged, this, &ExportWindow::showConfiguration);
    connect(m_editButton, &QToolButton::toggled, this, &ExportWindow::updateEditing);
    for (QLineEdit* field : {m_fileName, m_fileExtension})
        connect(field, &QLineEdit::textChanged, this, &ExportWindow::schedulePreview);
    for (QComboBox* choice : {m_blockSorting, m_fineSorting})
        connect(choice, &QComboBox::currentIndexChanged, this, &ExportWindow::schedulePreview);
    connect(m_descending, &QCheckBox::toggled, this, &ExportWindow::schedulePreview);
    for (QPlainTextEdit* editor : {m_header, m_detail, m_footer})
        connect(editor, &QPlainTextEdit::textChanged, this, &ExportWindow::schedulePreview);
    connect(exportAction, &QAction::triggered, this, &ExportWindow::askExportToFile);
    connect(storeAction, &QAction::triggered, this, &ExportWindow::askStoreConfiguration);
    connect(deleteAction, &QAction::triggered, this, &ExportWindow::askDeleteConfiguration);
    connect(importAction, &QAction::triggered, this, &ExportWindow::askImportConfiguration);
    connect(exportConfigurationAction, &QAction::triggered, this, &ExportWindow::askExportConfiguration);

    fillConfigurationList(QString());
    updateEditing();
}

ExportWindow::~ExportWindow() = default;

QPlainTextEdit* ExportWindow::makeTemplateEditor()
{
    auto* editor = new QPlainTextEdit(this);
    editor->setFont(chrono_disk_map::monospacedFont());
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    editor->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(editor, &QWidget::customContextMenuRequested, this,
            [this, editor](const QPoint& position) { showTemplateMenu(editor, position); });
    return editor;
}

void ExportWindow::showTemplateMenu(QPlainTextEdit* editor, const QPoint& position)
{
    // The tags and commands first, then the editor's own Cut, Copy and Paste
    std::unique_ptr<QMenu> menu(editor->createStandardContextMenu());
    QAction* first = menu->actions().isEmpty() ? nullptr : menu->actions().first();
    QHash<QString, QMenu*> submenus;
    auto submenuAt = [&](const QString& path) {
        QMenu* parent = menu.get();
        QString sofar;
        // "\/" is a "/" inside a name ("Folder/File")
        QStringList names = QString(path).replace(QStringLiteral("\\/"), QStringLiteral("\x01")).split(QLatin1Char('/'));
        for (QString name : names) {
            name.replace(QLatin1Char('\x01'), QLatin1Char('/'));
            sofar += QLatin1Char('/') + name;
            QMenu*& found = submenus[sofar];
            if (!found) {
                found = new QMenu(name, parent);
                if (parent == menu.get())
                    menu->insertMenu(first, found);
                else
                    parent->addMenu(found);
            }
            parent = found;
        }
        return parent;
    };
    for (const InsertItem& item : insertItems) {
        const QString text = QLatin1String(item.text);
        submenuAt(QLatin1String(item.path))->addAction(text, editor, [editor, text] { editor->insertPlainText(text); });
    }
    menu->insertSeparator(first);
    menu->exec(editor->mapToGlobal(position));
}

void ExportWindow::fillConfigurationList(const QString& chosen)
{
    m_filling = true;
    m_list->clear();
    int index = 0;
    for (std::size_t position = 0; position < m_configurations.size(); ++position) {
        m_list->addItem(m_configurations[position].name);
        if (m_configurations[position].name == chosen)
            index = static_cast<int>(position);
    }
    m_filling = false;
    m_list->setCurrentIndex(index);
    showConfiguration(index);
}

void ExportWindow::showConfiguration(int index)
{
    if (m_filling || index < 0 || index >= static_cast<int>(m_configurations.size()))
        return;
    const ExportConfiguration& configuration = m_configurations[static_cast<std::size_t>(index)];
    const QSignalBlocker blockers[] = {QSignalBlocker(m_fileName), QSignalBlocker(m_fileExtension),
                                       QSignalBlocker(m_blockSorting), QSignalBlocker(m_fineSorting),
                                       QSignalBlocker(m_descending), QSignalBlocker(m_header),
                                       QSignalBlocker(m_detail), QSignalBlocker(m_footer)};
    m_fileName->setText(configuration.fileName);
    m_fileExtension->setText(configuration.fileExtension);
    m_blockSorting->setCurrentIndex(configuration.blockSorting);
    m_fineSorting->setCurrentIndex(configuration.fineSorting);
    m_descending->setChecked(configuration.descending);
    m_header->setPlainText(configuration.header);
    m_detail->setPlainText(configuration.detail);
    m_footer->setPlainText(configuration.footer);
    deleteAction->setEnabled(!configuration.builtIn);
    updateEditing();
}

void ExportWindow::updateEditing()
{
    // A binary configuration has nothing to edit or preview; the others show their tabs while editing
    const bool binary = currentConfiguration().binary;
    m_tabs->setVisible(m_editButton->isChecked() && !binary);
    m_binaryNote->setVisible(binary);
    m_previewLabel->setVisible(!binary);
    m_preview->setVisible(!binary);
    m_editButton->setEnabled(!binary);
    storeAction->setEnabled(!binary);
    exportConfigurationAction->setEnabled(!binary);
    schedulePreview();
}

ExportConfiguration ExportWindow::currentConfiguration() const
{
    const int index = m_list->currentIndex();
    if (index < 0 || index >= static_cast<int>(m_configurations.size()))
        return ExportConfiguration();
    ExportConfiguration configuration = m_configurations[static_cast<std::size_t>(index)];
    if (configuration.binary)
        return configuration;
    configuration.fileName = m_fileName->text();
    configuration.fileExtension = m_fileExtension->text();
    configuration.blockSorting = m_blockSorting->currentIndex();
    configuration.fineSorting = m_fineSorting->currentIndex();
    configuration.descending = m_descending->isChecked();
    configuration.header = m_header->toPlainText();
    configuration.detail = m_detail->toPlainText();
    configuration.footer = m_footer->toPlainText();
    return configuration;
}

void ExportWindow::chooseConfiguration(const QString& name)
{
    const int index = m_list->findText(name);
    if (index >= 0)
        m_list->setCurrentIndex(index);
}

QString ExportWindow::previewText() const
{
    return m_preview->toPlainText();
}

void ExportWindow::schedulePreview()
{
    m_previewTimer.stop();
    m_previewWaiting.start();
}

void ExportWindow::previewSome()
{
    if (!m_previewGenerator) {
        m_previewTimer.stop();
        return;
    }
    const bool done = m_previewGenerator->write(m_previewBuffer, previewBudgetMilliseconds, previewLength);
    if (done) {
        m_previewTimer.stop();
        m_preview->setPlainText(m_previewBuffer);
        m_previewGenerator.reset();
    }
}

bool ExportWindow::exportToFile(const QString& path)
{
    if (currentConfiguration().binary) {
        // The snapshot: the master scan below the focus (13.2)
        QString error;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const bool written = writeSnapshot(path, m_tree, m_focus, &error);
        QApplication::restoreOverrideCursor();
        if (written)
            return true;
        QMessageBox::warning(this, QStringLiteral("Export to file"),
                             QStringLiteral("\"%1\" could not be written.\n%2").arg(path, error));
        return false;
    }
    // The whole export, a part at a time, so the window shows how far it is and can be cancelled
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, QStringLiteral("Export to file"),
                             QStringLiteral("\"%1\" cannot be written.\n%2").arg(path, file.errorString()));
        return false;
    }
    ExportGenerator generator(m_tree, m_focus, m_filter, currentConfiguration(), QDateTime::currentSecsSinceEpoch());
    QProgressDialog progress(QStringLiteral("Exporting..."), QStringLiteral("Cancel"), 0, 1000, this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(500);
    QString part;
    bool done = false;
    while (!done) {
        done = generator.write(part, 50);
        if (file.write(part.toUtf8()) < 0)
            break;
        part.clear();
        progress.setValue(static_cast<int>(generator.progress() * 1000));
        if (progress.wasCanceled()) {
            file.cancelWriting();
            return false;
        }
    }
    if (!done || !file.commit()) {
        QMessageBox::warning(this, QStringLiteral("Export to file"),
                             QStringLiteral("\"%1\" could not be written.\n%2").arg(path, file.errorString()));
        return false;
    }
    return true;
}

void ExportWindow::askExportToFile()
{
    const ExportConfiguration configuration = currentConfiguration();
    const auto [filter, suffix] = splitExtension(configuration.fileExtension);
    QString name = configuration.fileName.isEmpty() ? QStringLiteral("export") : configuration.fileName;
    if (!suffix.isEmpty() && !name.endsWith(QLatin1Char('.') + suffix))
        name += QLatin1Char('.') + suffix;
    QFileDialog dialog(this, QStringLiteral("Export to file"), QDir::home().filePath(name), filter);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    if (!suffix.isEmpty())
        dialog.setDefaultSuffix(suffix);
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
        return;
    exportToFile(dialog.selectedFiles().first());
}

void ExportWindow::storeConfiguration(const QString& name)
{
    ExportConfiguration configuration = currentConfiguration();
    configuration.name = name;
    auto same = std::find_if(m_configurations.begin(), m_configurations.end(),
                             [&name](const ExportConfiguration& known) { return known.name == name; });
    if (same != m_configurations.end()) {
        configuration.builtIn = same->builtIn;
        *same = configuration;
    } else {
        configuration.builtIn = false;
        m_configurations.push_back(configuration);
    }
    storeExportConfigurations(m_configurations);
    fillConfigurationList(name);
}

void ExportWindow::askStoreConfiguration()
{
    bool accepted = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("Store configuration"), QStringLiteral("Name:"),
                                               QLineEdit::Normal, m_list->currentText(), &accepted)
                             .trimmed();
    if (!accepted || name.isEmpty())
        return;
    const auto same = std::find_if(m_configurations.begin(), m_configurations.end(),
                                   [&name](const ExportConfiguration& known) { return known.name == name; });
    if (same != m_configurations.end() && same->binary) {
        QMessageBox::warning(this, QStringLiteral("Store configuration"),
                             QStringLiteral("\"%1\" cannot be replaced. Please choose another name.").arg(name));
        return;
    }
    storeConfiguration(name);
}

void ExportWindow::askDeleteConfiguration()
{
    const int index = m_list->currentIndex();
    if (index < 0 || m_configurations[static_cast<std::size_t>(index)].builtIn)
        return;
    const QString name = m_list->currentText();
    QMessageBox question(QMessageBox::Question, QStringLiteral("Delete configuration"),
                         QStringLiteral("Delete the configuration \"%1\"?").arg(name),
                         QMessageBox::Yes | QMessageBox::Cancel, this);
    question.setDefaultButton(QMessageBox::Cancel);
    if (question.exec() != QMessageBox::Yes)
        return;
    m_configurations.erase(m_configurations.begin() + index);
    storeExportConfigurations(m_configurations);
    fillConfigurationList(QString());
}

bool ExportWindow::importConfiguration(const QString& path)
{
    ExportConfiguration configuration;
    QString error;
    if (!readExportConfigurationFile(path, configuration, &error)) {
        QMessageBox::warning(this, QStringLiteral("Import configuration"),
                             QStringLiteral("\"%1\" cannot be imported.\n%2").arg(path, error));
        return false;
    }
    // A name that is taken gets a number, so nothing the person has is replaced
    const QString wanted = configuration.name;
    auto taken = [this](const QString& name) {
        return std::any_of(m_configurations.begin(), m_configurations.end(),
                           [&name](const ExportConfiguration& known) { return known.name == name; });
    };
    for (int number = 2; taken(configuration.name); ++number)
        configuration.name = QStringLiteral("%1 (%2)").arg(wanted).arg(number);
    configuration.builtIn = false;
    m_configurations.push_back(configuration);
    storeExportConfigurations(m_configurations);
    fillConfigurationList(configuration.name);
    return true;
}

void ExportWindow::askImportConfiguration()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Import configuration"), QDir::homePath(),
                                                      QStringLiteral("Export configuration (*.cdmexport)"));
    if (!path.isEmpty())
        importConfiguration(path);
}

bool ExportWindow::exportConfiguration(const QString& path)
{
    QString error;
    if (!writeExportConfigurationFile(path, currentConfiguration(), &error)) {
        QMessageBox::warning(this, QStringLiteral("Export configuration"),
                             QStringLiteral("\"%1\" cannot be written.\n%2").arg(path, error));
        return false;
    }
    return true;
}

void ExportWindow::askExportConfiguration()
{
    QFileDialog dialog(this, QStringLiteral("Export configuration"),
                       QDir::home().filePath(m_list->currentText() + QStringLiteral(".cdmexport")),
                       QStringLiteral("Export configuration (*.cdmexport)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("cdmexport"));
    if (dialog.exec() == QDialog::Accepted && !dialog.selectedFiles().isEmpty())
        exportConfiguration(dialog.selectedFiles().first());
}
