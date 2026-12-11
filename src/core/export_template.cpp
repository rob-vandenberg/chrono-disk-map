#include "core/export_template.h"

#include "core/age_text.h"
#include "core/filter_run.h"
#include "core/size_text.h"

#include <QCollator>
#include <QDateTime>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QLocale>
#include <algorithm>

// --- Version ------------------------------------------------------------
// export_template.cpp 0.2.19

// --- Version history ----------------------------------------------------
// v0.2.19: The snapshot among the configurations
// v0.2.18: Initial release

std::vector<ExportConfiguration> builtInExportConfigurations()
{
    std::vector<ExportConfiguration> list;
    ExportConfiguration snapshot;
    snapshot.name = QStringLiteral("Chrono Disk Map snapshot");
    snapshot.fileName = QStringLiteral("Snapshot");
    snapshot.fileExtension = QStringLiteral("Chrono Disk Map snapshot (*.cdmsnap)|*.cdmsnap");
    snapshot.builtIn = true;
    snapshot.binary = true;
    list.push_back(snapshot);

    ExportConfiguration first;
    first.name = QStringLiteral("First level folders");
    first.fileName = QStringLiteral("First level");
    first.fileExtension = QStringLiteral("Text file (*.txt)|*.txt");
    first.blockSorting = ExportConfiguration::foldersFirst;
    first.fineSorting = ExportConfiguration::bySize;
    first.descending = true;
    first.detail = QStringLiteral(
        "{script}{ if {<%nestinglevel%>} == {1} ? { if {<%isfolder%>} == {true} ? {{&br}<%pathfile%> "
        "[<%disksize%>]{&br}} } }");
    first.builtIn = true;
    list.push_back(first);

    ExportConfiguration grouped;
    grouped.name = QStringLiteral("Grouped by folder");
    grouped.fileName = QStringLiteral("Grouped by folder");
    grouped.fileExtension = first.fileExtension;
    grouped.blockSorting = ExportConfiguration::filesFirst;
    grouped.fineSorting = ExportConfiguration::bySize;
    grouped.descending = true;
    grouped.detail = QStringLiteral(
        "{script}{ if {<%isfile%>} == {true} ? {  [{leftpad{<%disksize%>}{ }{8}}] <%file%>{&br}} : { if "
        "{<%containsfiles%>} == {true} ? {{&br}<%pathfile%> [<%disksize%>]{&br}} } }");
    grouped.builtIn = true;
    list.push_back(grouped);

    ExportConfiguration simple;
    simple.name = QStringLiteral("Simple file list");
    simple.fileName = QStringLiteral("File list");
    simple.fileExtension = first.fileExtension;
    simple.detail = QStringLiteral("{ if {<%isfile%>} == {true} ? {<%pathfile%>{&br}}}");
    simple.builtIn = true;
    list.push_back(simple);

    ExportConfiguration summary;
    summary.name = QStringLiteral("Summary");
    summary.fileName = QStringLiteral("Summary");
    summary.fileExtension = first.fileExtension;
    summary.footer = QStringLiteral("Total size: <%disksize%>\nFolders   : <%foldercount%>\nFiles     : <%filecount%>\n");
    summary.builtIn = true;
    list.push_back(summary);
    return list;
}

// --- The template language ---------------------------------------------------------------------------------------

struct TemplatePart
{
    enum class Kind { text, tag, group, leftPad, rightPad, nest, condition };
    Kind kind = Kind::text;
    QString text;                                       // text; tag: its name; condition: the operator
    std::vector<std::unique_ptr<TemplatePart>> parts;   // group: its content; commands: their arguments
};

namespace {

using Parts = std::vector<std::unique_ptr<TemplatePart>>;

std::unique_ptr<TemplatePart> makePart(TemplatePart::Kind kind, const QString& text = QString())
{
    auto part = std::make_unique<TemplatePart>();
    part->kind = kind;
    part->text = text;
    return part;
}

void addText(Parts& parts, const QString& text)
{
    if (!parts.empty() && parts.back()->kind == TemplatePart::Kind::text)
        parts.back()->text += text;
    else
        parts.push_back(makePart(TemplatePart::Kind::text, text));
}

// Reads a template: plain text, <%tags%> and {commands}. Whatever cannot be read as a command stays plain text.
class TemplateReader
{
public:
    explicit TemplateReader(const QString& text)
        : m_text(text), m_script(text.contains(QLatin1String("{script}")))
    {
    }

    Parts readAll()
    {
        Parts parts;
        readInto(parts, false);
        return parts;
    }

private:
    bool at(const char* word) const { return QStringView(m_text).mid(m_position).startsWith(QLatin1String(word)); }

    void skipSpaces()
    {
        while (m_position < m_text.size() && m_text.at(m_position).isSpace())
            ++m_position;
    }

    // Plain text and commands until the end, or until the "}" that closes a group (left for the caller)
    void readInto(Parts& parts, bool inGroup)
    {
        while (m_position < m_text.size()) {
            const QChar letter = m_text.at(m_position);
            if (inGroup && letter == QLatin1Char('}'))
                return;
            if (letter == QLatin1Char('<') && at("<%")) {
                const qsizetype end = m_text.indexOf(QLatin1String("%>"), m_position + 2);
                if (end > 0) {
                    parts.push_back(makePart(TemplatePart::Kind::tag, m_text.mid(m_position + 2, end - m_position - 2)));
                    m_position = end + 2;
                    continue;
                }
            }
            if (letter == QLatin1Char('{')) {
                const qsizetype start = m_position;
                if (auto part = readBrace(); part || m_position > start) {
                    if (part)
                        parts.push_back(std::move(part));
                    continue;
                }
                m_position = start + 1;  // not a command: the "{" is plain text
                addText(parts, QStringLiteral("{"));
                continue;
            }
            ++m_position;
            // In a script, plain line breaks and spaces outside the commands' braces are not written (13.1.8.8)
            if (m_script && !inGroup && letter.isSpace())
                continue;
            addText(parts, QString(letter));
        }
    }

    // At a "{": a command or a group. Returns null with the position unchanged when it is neither; a command that
    // writes nothing ({script}) returns null with the position moved past it.
    std::unique_ptr<TemplatePart> readBrace()
    {
        static const std::pair<const char*, const char*> specials[] = {
            {"{&br}", "\n"}, {"{&tab}", "\t"}, {"{&curlyop}", "{"}, {"{&curlycl}", "}"}, {"{&angleop}", "<"},
            {"{&anglecl}", ">"}};
        for (const auto& [command, written] : specials) {
            if (at(command)) {
                m_position += static_cast<qsizetype>(qstrlen(command));
                return makePart(TemplatePart::Kind::text, QLatin1String(written));
            }
        }
        if (at("{script}")) {
            m_position += 8;
            return nullptr;
        }
        const qsizetype start = m_position;
        for (const auto& [command, kind, count] :
             {std::tuple{"{leftpad{", TemplatePart::Kind::leftPad, 3}, std::tuple{"{rightpad{", TemplatePart::Kind::rightPad, 3},
              std::tuple{"{nest{", TemplatePart::Kind::nest, 1}}) {
            if (!at(command))
                continue;
            m_position += static_cast<qsizetype>(qstrlen(command)) - 1;  // at the first argument's "{"
            auto part = makePart(kind);
            for (int argument = 0; argument < count; ++argument) {
                auto value = readArgument();
                if (!value) {
                    m_position = start;
                    return nullptr;
                }
                part->parts.push_back(std::move(value));
            }
            if (m_position >= m_text.size() || m_text.at(m_position) != QLatin1Char('}')) {
                m_position = start;
                return nullptr;
            }
            ++m_position;
            return part;
        }
        // "{ if {v1} == v2 ? {result} : {else}}"
        qsizetype look = m_position + 1;
        while (look < m_text.size() && m_text.at(look).isSpace())
            ++look;
        if (QStringView(m_text).mid(look).startsWith(QLatin1String("if"))
            && (look + 2 < m_text.size() && (m_text.at(look + 2).isSpace() || m_text.at(look + 2) == QLatin1Char('{')))) {
            m_position = look + 2;
            if (auto part = readCondition())
                return part;
            m_position = start;
            return nullptr;
        }
        // A group: its content is written as it is
        ++m_position;
        auto group = makePart(TemplatePart::Kind::group);
        readInto(group->parts, true);
        if (m_position >= m_text.size()) {
            m_position = start;
            return nullptr;
        }
        ++m_position;  // the closing "}"
        return group;
    }

    std::unique_ptr<TemplatePart> readArgument()
    {
        skipSpaces();
        if (m_position >= m_text.size() || m_text.at(m_position) != QLatin1Char('{'))
            return nullptr;
        const qsizetype start = m_position;
        auto part = readBrace();
        if (!part && m_position > start)
            return makePart(TemplatePart::Kind::group);  // {script} as an argument writes nothing
        return part;
    }

    std::unique_ptr<TemplatePart> readCondition()
    {
        auto condition = makePart(TemplatePart::Kind::condition);
        auto first = readArgument();
        if (!first)
            return nullptr;
        skipSpaces();
        static const char* operators[] = {"==", "!=", "<=", ">=", "<", ">"};
        for (const char* name : operators) {
            if (at(name)) {
                condition->text = QLatin1String(name);
                m_position += static_cast<qsizetype>(qstrlen(name));
                break;
            }
        }
        if (condition->text.isEmpty())
            return nullptr;
        skipSpaces();
        std::unique_ptr<TemplatePart> second;
        if (m_position < m_text.size() && m_text.at(m_position) == QLatin1Char('{')) {
            second = readArgument();
        } else {
            // A plain value, up to the "?"
            const qsizetype question = m_text.indexOf(QLatin1Char('?'), m_position);
            if (question < 0)
                return nullptr;
            second = makePart(TemplatePart::Kind::text, m_text.mid(m_position, question - m_position).trimmed());
            m_position = question;
        }
        if (!second)
            return nullptr;
        skipSpaces();
        if (m_position >= m_text.size() || m_text.at(m_position) != QLatin1Char('?'))
            return nullptr;
        ++m_position;
        auto result = readArgument();
        if (!result)
            return nullptr;
        std::unique_ptr<TemplatePart> otherwise = makePart(TemplatePart::Kind::group);
        skipSpaces();
        if (m_position < m_text.size() && m_text.at(m_position) == QLatin1Char(':')) {
            ++m_position;
            otherwise = readArgument();
            if (!otherwise)
                return nullptr;
            skipSpaces();
        }
        if (m_position >= m_text.size() || m_text.at(m_position) != QLatin1Char('}'))
            return nullptr;
        ++m_position;
        condition->parts.push_back(std::move(first));
        condition->parts.push_back(std::move(second));
        condition->parts.push_back(std::move(result));
        condition->parts.push_back(std::move(otherwise));
        return condition;
    }

    const QString& m_text;
    bool m_script;
    qsizetype m_position = 0;
};

QString boolText(bool value)
{
    return value ? QStringLiteral("true") : QStringLiteral("false");
}

QString tagValue(const QString& tag, const FileTree& tree, const ExportTemplate::Element& element, qint64 now)
{
    const Node& node = tree.node(element.node);
    const bool folder = node.isFolder();
    if (tag == QLatin1String("pathfile"))
        return tree.path(element.node);
    const QString name = element.node == tree.root() ? QFileInfo(tree.path(element.node)).fileName() : tree.name(element.node);
    if (tag == QLatin1String("path")) {
        const QString full = tree.path(element.node);
        const qsizetype slash = full.lastIndexOf(QLatin1Char('/'));
        return slash <= 0 ? QStringLiteral("/") : full.left(slash);
    }
    if (tag == QLatin1String("file"))
        return name;
    // A name's extension is what follows its last dot; a name that starts with its only dot has none
    const qsizetype dot = folder ? -1 : name.lastIndexOf(QLatin1Char('.'));
    if (tag == QLatin1String("filename"))
        return dot > 0 ? name.left(dot) : name;
    if (tag == QLatin1String("fileext"))
        return dot > 0 ? name.mid(dot + 1) : QString();
    if (tag == QLatin1String("size"))
        return sizeText(element.size);
    if (tag == QLatin1String("sizebytes"))
        return QString::number(element.size);
    if (tag == QLatin1String("disksize"))
        return sizeText(element.diskSize);
    if (tag == QLatin1String("disksizebytes"))
        return QString::number(element.diskSize);
    for (const auto& [prefix, seconds] : {std::pair{"filecreate", node.createTime}, std::pair{"filemodify", node.modifyTime},
                                          std::pair{"fileaccess", node.accessTime}}) {
        if (!tag.startsWith(QLatin1String(prefix)))
            continue;
        const QDateTime time = QDateTime::fromSecsSinceEpoch(seconds);
        const QString part = tag.mid(static_cast<qsizetype>(qstrlen(prefix)));
        if (part == QLatin1String("date"))
            return time.toString(QStringLiteral("yyyy-MM-dd"));
        if (part == QLatin1String("time"))
            return time.toString(QStringLiteral("HH:mm:ss"));
        if (part == QLatin1String("age"))
            return ageText(now - static_cast<qint64>(seconds));
    }
    if (tag == QLatin1String("isfile"))
        return boolText(!folder);
    if (tag == QLatin1String("isfolder") || tag == QLatin1String("iscontainer"))
        return boolText(folder);
    if (tag == QLatin1String("containsfiles"))
        return boolText(element.localFiles > 0);
    if (tag == QLatin1String("containsfolders") || tag == QLatin1String("containscontainers"))
        return boolText(element.localFolders > 0);
    if (tag == QLatin1String("nestinglevel"))
        return QString::number(element.nestingLevel);
    if (tag == QLatin1String("count"))
        return QString::number(element.files + element.folders);
    if (tag == QLatin1String("filecount"))
        return QString::number(element.files);
    if (tag == QLatin1String("foldercount") || tag == QLatin1String("containercount"))
        return QString::number(element.folders);
    if (tag == QLatin1String("localcount"))
        return QString::number(element.localFiles + element.localFolders);
    if (tag == QLatin1String("localfilecount"))
        return QString::number(element.localFiles);
    if (tag == QLatin1String("localfoldercount") || tag == QLatin1String("localcontainercount"))
        return QString::number(element.localFolders);
    return QStringLiteral("<%") + tag + QStringLiteral("%>");  // not a tag: written as it is
}

bool compare(const QString& first, const QString& op, const QString& second)
{
    // Numbers compare as numbers, everything else as text (13.1.8.8)
    bool firstNumber = false;
    bool secondNumber = false;
    const double a = first.trimmed().toDouble(&firstNumber);
    const double b = second.trimmed().toDouble(&secondNumber);
    int order = 0;
    if (firstNumber && secondNumber)
        order = a < b ? -1 : (a > b ? 1 : 0);
    else
        order = QString::compare(first, second);
    if (op == QLatin1String("=="))
        return order == 0;
    if (op == QLatin1String("!="))
        return order != 0;
    if (op == QLatin1String("<"))
        return order < 0;
    if (op == QLatin1String("<="))
        return order <= 0;
    if (op == QLatin1String(">"))
        return order > 0;
    return order >= 0;
}

void writeParts(const Parts& parts, const FileTree& tree, const ExportTemplate::Element& element, qint64 now, QString& out);

QString writePart(const TemplatePart& part, const FileTree& tree, const ExportTemplate::Element& element, qint64 now)
{
    QString out;
    switch (part.kind) {
    case TemplatePart::Kind::text:
        return part.text;
    case TemplatePart::Kind::tag:
        return tagValue(part.text, tree, element, now);
    case TemplatePart::Kind::group:
        writeParts(part.parts, tree, element, now, out);
        return out;
    case TemplatePart::Kind::leftPad:
    case TemplatePart::Kind::rightPad: {
        const QString text = writePart(*part.parts[0], tree, element, now);
        const QString pad = writePart(*part.parts[1], tree, element, now);
        const qsizetype length = std::clamp<qsizetype>(writePart(*part.parts[2], tree, element, now).trimmed().toLongLong(), 0, 10000);
        QString padding;
        while (!pad.isEmpty() && text.size() + padding.size() < length)
            padding += pad;
        padding.truncate(std::max<qsizetype>(0, length - text.size()));
        return part.kind == TemplatePart::Kind::leftPad ? padding + text : text + padding;
    }
    case TemplatePart::Kind::nest: {
        const QString text = writePart(*part.parts[0], tree, element, now);
        return text.repeated(element.nestingLevel);
    }
    case TemplatePart::Kind::condition: {
        const QString first = writePart(*part.parts[0], tree, element, now);
        const QString second = writePart(*part.parts[1], tree, element, now);
        return writePart(*part.parts[compare(first, part.text, second) ? 2 : 3], tree, element, now);
    }
    }
    return out;
}

void writeParts(const Parts& parts, const FileTree& tree, const ExportTemplate::Element& element, qint64 now, QString& out)
{
    for (const auto& part : parts)
        out += writePart(*part, tree, element, now);
}

}  // namespace

ExportTemplate::ExportTemplate(const QString& text)
    : m_parts(TemplateReader(text).readAll())
{
}

ExportTemplate::~ExportTemplate() = default;
ExportTemplate::ExportTemplate(ExportTemplate&&) noexcept = default;
ExportTemplate& ExportTemplate::operator=(ExportTemplate&&) noexcept = default;

bool ExportTemplate::isEmpty() const
{
    return m_parts.empty();
}

QString ExportTemplate::write(const FileTree& tree, const Element& element, qint64 now) const
{
    QString out;
    writeParts(m_parts, tree, element, now, out);
    return out;
}

// --- The export --------------------------------------------------------------------------------------------------

ExportGenerator::ExportGenerator(const FileTree& tree, NodeIndex focus, const FilterRun* filter,
                                 const ExportConfiguration& configuration, qint64 now)
    : m_tree(tree), m_focus(focus), m_filter(filter && filter->isActive() ? filter : nullptr),
      m_configuration(configuration), m_now(now), m_header(configuration.header), m_detail(configuration.detail),
      m_footer(configuration.footer)
{
    m_pending.push_back({focus, 0, 0});
}

bool ExportGenerator::isShownFile(NodeIndex node) const
{
    return !m_filter || m_filter->isShownFile(node);
}

std::vector<NodeIndex> ExportGenerator::sortedChildren(NodeIndex folder) const
{
    std::vector<NodeIndex> children;
    for (NodeIndex child = m_tree.node(folder).firstChild; child != noNode; child = m_tree.node(child).nextSibling)
        if (!(m_tree.node(child).flags & NodeFlag::removed))
            children.push_back(child);
    const int block = m_configuration.blockSorting;
    const int fine = m_configuration.fineSorting;
    if (block == ExportConfiguration::anyBlockOrder && fine == ExportConfiguration::anyFineOrder)
        return children;
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    const bool descending = m_configuration.descending;
    auto shownSize = [this](NodeIndex node) { return m_filter ? m_filter->shownSize(node) : m_tree.node(node).diskSize; };
    std::stable_sort(children.begin(), children.end(), [&](NodeIndex a, NodeIndex b) {
        const bool aFolder = m_tree.node(a).isFolder();
        const bool bFolder = m_tree.node(b).isFolder();
        if (block != ExportConfiguration::anyBlockOrder && aFolder != bFolder)
            return block == ExportConfiguration::foldersFirst ? aFolder : bFolder;
        if (fine == ExportConfiguration::bySize) {
            const qint64 sizeA = shownSize(a);
            const qint64 sizeB = shownSize(b);
            return descending ? sizeA > sizeB : sizeA < sizeB;
        }
        if (fine == ExportConfiguration::byName) {
            const int order = collator.compare(m_tree.name(a), m_tree.name(b));
            return descending ? order > 0 : order < 0;
        }
        return false;
    });
    return children;
}

ExportTemplate::Element ExportGenerator::elementOf(std::size_t position) const
{
    const Counts& counts = m_counts[position];
    ExportTemplate::Element element;
    element.node = m_order[position];
    element.nestingLevel = m_levels[position];
    element.files = counts.files;
    element.folders = counts.folders;
    element.localFiles = counts.localFiles;
    element.localFolders = counts.localFolders;
    element.size = counts.size;
    element.diskSize = counts.diskSize;
    return element;
}

bool ExportGenerator::write(QString& out, int budgetMs, qint64 maximumLength)
{
    QElapsedTimer clock;
    clock.start();
    auto timeUp = [&clock, budgetMs](std::size_t step) { return (step & 0xff) == 0 && clock.elapsed() >= budgetMs; };
    std::size_t step = 0;
    // 1. Every element in the order it is written, depth first
    while (m_phase == Phase::order) {
        if (m_pending.empty()) {
            m_phase = Phase::count;
            m_counts.assign(m_order.size(), Counts{});
            m_cursor = m_order.size();
            break;
        }
        const Pending pending = m_pending.back();
        m_pending.pop_back();
        const std::size_t position = m_order.size();
        m_order.push_back(pending.node);
        m_levels.push_back(pending.level);
        m_parentPosition.push_back(pending.parentPosition);
        if (m_tree.node(pending.node).isFolder()) {
            const std::vector<NodeIndex> children = sortedChildren(pending.node);
            for (auto child = children.rbegin(); child != children.rend(); ++child)
                m_pending.push_back({*child, pending.level + 1, position});
        }
        if (timeUp(++step))
            return false;
    }
    // 2. From the bottom up: what each folder holds as the filter shows it; a folder shows when something below it
    //    does (the focus always does)
    while (m_phase == Phase::count) {
        if (m_cursor == 0) {
            if (!m_counts.empty())
                m_counts[0].shown = true;
            m_phase = Phase::header;
            break;
        }
        const std::size_t position = --m_cursor;
        const NodeIndex node = m_order[position];
        const Node& item = m_tree.node(node);
        Counts& counts = m_counts[position];
        if (!item.isFolder()) {
            counts.shown = isShownFile(node);
            counts.size = counts.shown ? item.size : 0;
            counts.diskSize = counts.shown ? item.diskSize : 0;
        } else if (m_filter) {
            counts.shown = counts.files + counts.folders > 0;
            counts.size = m_filter->shownLength(node);
            counts.diskSize = m_filter->shownSize(node);
        } else {
            counts.shown = true;
            counts.size = item.size;
            counts.diskSize = item.diskSize;
        }
        // Add it to the folder that holds it
        if (position > 0 && counts.shown) {
            Counts& above = m_counts[m_parentPosition[position]];
            if (item.isFolder()) {
                above.folders += 1 + counts.folders;
                above.files += counts.files;
                ++above.localFolders;
            } else {
                ++above.files;
                ++above.localFiles;
            }
        }
        if (timeUp(++step))
            return false;
    }
    if (m_phase == Phase::header) {
        if (!m_order.empty())
            out += m_header.write(m_tree, elementOf(0), m_now);
        m_phase = Phase::detail;
        m_cursor = 0;
    }
    // 3. One detail per element shown
    while (m_phase == Phase::detail) {
        if (maximumLength >= 0 && out.size() >= maximumLength) {
            m_partial = m_cursor < m_order.size();
            m_phase = Phase::done;
            return true;
        }
        if (m_cursor >= m_order.size() || m_detail.isEmpty()) {
            m_phase = Phase::footer;
            break;
        }
        if (m_counts[m_cursor].shown)
            out += m_detail.write(m_tree, elementOf(m_cursor), m_now);
        ++m_cursor;
        if (timeUp(++step))
            return false;
    }
    if (m_phase == Phase::footer) {
        if (!m_order.empty())
            out += m_footer.write(m_tree, elementOf(0), m_now);
        m_phase = Phase::done;
    }
    return true;
}

double ExportGenerator::progress() const
{
    switch (m_phase) {
    case Phase::order:
        return 0.0;
    case Phase::count:
        return m_order.empty() ? 0.5 : 0.5 * (1.0 - static_cast<double>(m_cursor) / m_order.size());
    case Phase::header:
        return 0.5;
    case Phase::detail:
        return m_order.empty() ? 1.0 : 0.5 + 0.5 * static_cast<double>(m_cursor) / m_order.size();
    case Phase::footer:
    case Phase::done:
        return 1.0;
    }
    return 1.0;
}
