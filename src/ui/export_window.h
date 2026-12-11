#pragma once

#include "core/export_template.h"

#include <QDialog>
#include <QTimer>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// export_window.h 0.2.18

// --- Version history ----------------------------------------------------
// v0.2.18: Initial release

class FilterRun;
class QAction;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSaveFile;
class QTabWidget;
class QToolButton;

// The window "Chrono Disk Map - Export current view focus" (SPECIFICATION.md 13.1): exports the focus of the active
// view and everything below it, as its filter shows it, with a configuration the person chooses or edits.
class ExportWindow : public QDialog
{
    Q_OBJECT

public:
    ExportWindow(const FileTree& tree, NodeIndex focus, const FilterRun* filter, QWidget* parent = nullptr);
    ~ExportWindow() override;

    QAction* exportAction = nullptr;
    QAction* storeAction = nullptr;
    QAction* deleteAction = nullptr;
    QAction* importAction = nullptr;
    QAction* exportConfigurationAction = nullptr;

    // For the tests: the configuration chosen, as the window holds it with its edits, and the preview
    ExportConfiguration currentConfiguration() const;
    void chooseConfiguration(const QString& name);
    QString previewText() const;
    bool isPreviewDone() const { return !m_previewTimer.isActive() && !m_previewWaiting.isActive(); }
    // Writes the whole export to a file; false, after telling the person why, when it cannot be written
    bool exportToFile(const QString& path);
    // Stores the edits under a name, imports and exports one configuration (without asking for the name or file)
    void storeConfiguration(const QString& name);
    bool importConfiguration(const QString& path);
    bool exportConfiguration(const QString& path);
    QTabWidget* tabs() const { return m_tabs; }

private:
    void showConfiguration(int index);
    void updateEditing();
    void schedulePreview();
    void previewSome();
    void askExportToFile();
    void askStoreConfiguration();
    void askDeleteConfiguration();
    void askImportConfiguration();
    void askExportConfiguration();
    void fillConfigurationList(const QString& chosen);
    QPlainTextEdit* makeTemplateEditor();
    void showTemplateMenu(QPlainTextEdit* editor, const QPoint& position);

    const FileTree& m_tree;
    NodeIndex m_focus;
    const FilterRun* m_filter;
    std::vector<ExportConfiguration> m_configurations;
    bool m_filling = false;

    QComboBox* m_list = nullptr;
    QToolButton* m_editButton = nullptr;
    QTabWidget* m_tabs = nullptr;
    QLineEdit* m_fileName = nullptr;
    QLineEdit* m_fileExtension = nullptr;
    QComboBox* m_blockSorting = nullptr;
    QComboBox* m_fineSorting = nullptr;
    QCheckBox* m_descending = nullptr;
    QPlainTextEdit* m_header = nullptr;
    QPlainTextEdit* m_detail = nullptr;
    QPlainTextEdit* m_footer = nullptr;
    QLabel* m_previewLabel = nullptr;
    QPlainTextEdit* m_preview = nullptr;
    QLabel* m_binaryNote = nullptr;

    QTimer m_previewWaiting;  // the preview follows the edits once they pause a moment
    QTimer m_previewTimer;    // writes the preview a little at a time
    std::unique_ptr<ExportGenerator> m_previewGenerator;
    QString m_previewBuffer;
};
