#pragma once

#include "core/file_tree.h"

#include <QString>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// export_template.h 0.2.19

// --- Version history ----------------------------------------------------
// v0.2.19: The snapshot among the configurations
// v0.2.18: Initial release

class FilterRun;

// One export configuration (SPECIFICATION.md 13.1): its global parameters and its three templates.
struct ExportConfiguration
{
    enum BlockSorting { anyBlockOrder = 0, filesFirst = 1, foldersFirst = 2 };
    enum FineSorting { anyFineOrder = 0, bySize = 1, byName = 2 };

    QString name;
    QString fileName;
    QString fileExtension;          // "Text file (*.txt)|*.txt": a description, "|", a pattern
    int blockSorting = anyBlockOrder;
    int fineSorting = anyFineOrder;
    bool descending = false;
    QString header;
    QString detail;
    QString footer;
    bool builtIn = false;           // comes with the program: can be edited and stored, never deleted
    bool binary = false;            // the snapshot: no templates

    bool operator==(const ExportConfiguration&) const = default;
};

// The configurations the program comes with (13.1.9): the snapshot, then the text ones
std::vector<ExportConfiguration> builtInExportConfigurations();

struct TemplatePart;

// A template read once and written for many elements (13.1.6, 13.1.8)
class ExportTemplate
{
public:
    explicit ExportTemplate(const QString& text);
    ~ExportTemplate();
    ExportTemplate(ExportTemplate&&) noexcept;
    ExportTemplate& operator=(ExportTemplate&&) noexcept;

    struct Element
    {
        NodeIndex node = noNode;
        int nestingLevel = 0;
        // Everything below the element (header and footer: the whole export), and its direct children only
        qint64 files = 0, folders = 0, localFiles = 0, localFolders = 0;
        qint64 size = 0, diskSize = 0;  // as the filter shows it
    };
    QString write(const FileTree& tree, const Element& element, qint64 now) const;
    bool isEmpty() const;

private:
    std::vector<std::unique_ptr<TemplatePart>> m_parts;
};

// Writes the export of the focus of a view and everything below it, as the filter shows it, a little at a time so
// the window never waits long (13.1.7, 13.1.10).
class ExportGenerator
{
public:
    // filter may be null: every element is shown at its full size
    ExportGenerator(const FileTree& tree, NodeIndex focus, const FilterRun* filter,
                    const ExportConfiguration& configuration, qint64 now);

    // Adds the next part of the export to out, for about budgetMs; with a maximum length, stops (as done) once the
    // text reaches it. True when done.
    bool write(QString& out, int budgetMs, qint64 maximumLength = -1);
    bool isDone() const { return m_phase == Phase::done; }
    // Stopped at the maximum length before the end
    bool isPartial() const { return m_partial; }
    double progress() const;

private:
    enum class Phase { order, count, header, detail, footer, done };
    bool isShownFile(NodeIndex node) const;
    std::vector<NodeIndex> sortedChildren(NodeIndex folder) const;
    ExportTemplate::Element elementOf(std::size_t position) const;

    const FileTree& m_tree;
    NodeIndex m_focus;
    const FilterRun* m_filter;
    ExportConfiguration m_configuration;
    qint64 m_now;
    ExportTemplate m_header, m_detail, m_footer;
    Phase m_phase = Phase::order;
    bool m_partial = false;
    // Depth first, in the chosen order: every element, its nesting level, and what is below it
    struct Pending
    {
        NodeIndex node;
        int level;
        std::size_t parentPosition;
    };
    std::vector<Pending> m_pending;
    std::vector<NodeIndex> m_order;
    std::vector<int> m_levels;
    std::vector<std::size_t> m_parentPosition;
    struct Counts
    {
        qint64 files = 0, folders = 0, localFiles = 0, localFolders = 0, size = 0, diskSize = 0;
        bool shown = false;
    };
    std::vector<Counts> m_counts;
    std::size_t m_cursor = 0;
};
