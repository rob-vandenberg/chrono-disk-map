#include "core/filter.h"
#include <QCoreApplication>

#include <QHash>

// --- Version ------------------------------------------------------------
// filter.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: The messages a person sees go through the translation call
// v0.1.14: Whether the filter looks at tags
// v0.1.13: Initial release

namespace {

const QHash<QString, qint64>& sizeUnits()
{
    static const QHash<QString, qint64> units{
        {"", 1}, {"b", 1}, {"k", 1024}, {"kb", 1024}, {"m", 1024 * 1024}, {"mb", 1024 * 1024},
        {"g", qint64(1) << 30}, {"gb", qint64(1) << 30}, {"t", qint64(1) << 40}, {"tb", qint64(1) << 40}};
    return units;
}

const QHash<QString, qint64>& ageUnits()
{
    static const qint64 minute = 60, hour = 3600, day = 86400;
    static const QHash<QString, qint64> units{
        {"s", 1}, {"sec", 1}, {"secs", 1}, {"second", 1}, {"seconds", 1},
        {"min", minute}, {"mins", minute}, {"minute", minute}, {"minutes", minute},
        {"h", hour}, {"hr", hour}, {"hrs", hour}, {"hour", hour}, {"hours", hour},
        {"d", day}, {"day", day}, {"days", day},
        {"w", 7 * day}, {"wk", 7 * day}, {"wks", 7 * day}, {"week", 7 * day}, {"weeks", 7 * day},
        {"mo", 30 * day}, {"mon", 30 * day}, {"month", 30 * day}, {"months", 30 * day},
        {"y", 365 * day}, {"yr", 365 * day}, {"yrs", 365 * day}, {"year", 365 * day}, {"years", 365 * day}};
    return units;
}

const QHash<QString, bool>& sizePrefixes()  // true: size on disk
{
    static const QHash<QString, bool> prefixes{{"disksize", true}, {"clustersize", true}, {"d", true},
                                               {"filesize", false}, {"logicalsize", false}, {"size", false},
                                               {"s", false}};
    return prefixes;
}

const QHash<QString, int>& agePrefixes()  // 0 modify, 1 create, 2 access
{
    static const QHash<QString, int> prefixes{{"modify", 0}, {"m", 0}, {"create", 1}, {"c", 1},
                                              {"access", 2}, {"a", 2}};
    return prefixes;
}

int tagOf(const QString& word)
{
    static const QHash<QString, int> tags{{"red", 1}, {"r", 1}, {"yellow", 2}, {"y", 2},
                                          {"green", 3}, {"g", 3}, {"blue", 4}, {"b", 4}};
    return tags.value(word, 0);
}

int attributeOf(const QString& word)
{
    static const QHash<QString, int> attributes{
        {"hidden", FilterAttribute::hidden}, {"h", FilterAttribute::hidden},
        {"readonly", FilterAttribute::readOnly}, {"r", FilterAttribute::readOnly},
        {"executable", FilterAttribute::executable}, {"x", FilterAttribute::executable},
        {"symlink", FilterAttribute::symbolicLink}, {"l", FilterAttribute::symbolicLink},
        {"sparse", FilterAttribute::sparse}, {"sp", FilterAttribute::sparse}};
    return attributes.value(word, 0);
}

// "red+yellow-blue", "h,-x": the words with their sign; false when one is unknown
template <typename Lookup>
bool readSignedWords(const QString& text, Lookup lookup, int& wanted, int& unwanted)
{
    QString word;
    bool negative = false;
    auto finish = [&]() {
        const QString trimmed = word.trimmed();
        word.clear();
        if (trimmed.isEmpty())
            return true;
        const int bit = lookup(trimmed);
        if (bit == 0)
            return false;
        (negative ? unwanted : wanted) |= bit;
        return true;
    };
    for (const QChar c : text) {
        if (c == '+' || c == ',' || c == '-') {
            if (!finish())
                return false;
            negative = c == '-';
        } else {
            word += c;
        }
    }
    return finish() && (wanted | unwanted) != 0;
}

QRegularExpression maskOf(const QString& mask)
{
    return QRegularExpression::fromWildcard(mask, Qt::CaseInsensitive,
                                            QRegularExpression::NonPathWildcardConversion);
}

}

bool Filter::parse(const QString& text, const std::vector<FilterClass>& classes, QString* error)
{
    std::vector<Condition> conditions;
    m_folderMasks.clear();
    m_showingFolderBits = 0;
    m_classes = classes;
    for (const QString& part : text.split(';')) {
        QString piece = part.trimmed();
        if (piece.isEmpty())
            continue;
        Condition condition;
        if (piece.startsWith('|')) {
            condition.negated = true;
            piece = piece.mid(1).trimmed();
        }
        QString reason;
        if (!parseCondition(piece, condition, classes, reason)) {
            if (error)
                *error = reason;
            m_conditions.clear();
            m_folderMasks.clear();
            return false;
        }
        if (condition.kind == Kind::folder && !condition.negated)
            m_showingFolderBits |= 1u << condition.folderIndex;
        conditions.push_back(condition);
    }
    m_conditions = std::move(conditions);
    return true;
}

bool Filter::parseCondition(QString text, Condition& condition, const std::vector<FilterClass>& classes,
                            QString& error)
{
    const QString lower = text.toLower();
    if (lower.isEmpty()) {
        error = QCoreApplication::translate("Filter", "An empty condition");
        return false;
    }
    if (lower.startsWith('\\')) {
        const QString mask = text.mid(1).trimmed();
        if (mask.isEmpty() || m_folderMasks.size() >= 32) {
            error = QCoreApplication::translate("Filter", "A folder condition without a name");
            return false;
        }
        condition.kind = Kind::folder;
        condition.folderIndex = static_cast<int>(m_folderMasks.size());
        m_folderMasks.push_back(maskOf(mask));
        return true;
    }
    if (lower.startsWith(QStringLiteral(":class:"))) {
        const QString name = text.mid(7).trimmed();
        for (size_t i = 0; i < classes.size(); ++i)
            if (classes[i].name.compare(name, Qt::CaseInsensitive) == 0) {
                condition.kind = Kind::fileClass;
                condition.classIndex = static_cast<int>(i);
                return true;
            }
        error = QCoreApplication::translate("Filter", "No file class named \"%1\"").arg(name);
        return false;
    }
    if (lower.startsWith(QStringLiteral(":attr:"))) {
        condition.kind = Kind::attribute;
        if (readSignedWords(lower.mid(6), attributeOf, condition.wanted, condition.unwanted))
            return true;
        error = QCoreApplication::translate("Filter", "An unknown attribute in \"%1\"").arg(text);
        return false;
    }
    if (lower.startsWith(':')) {
        condition.kind = Kind::tag;
        const QString words = lower.startsWith(QStringLiteral(":tag:")) ? lower.mid(5) : lower.mid(1);
        if (words.trimmed() == QStringLiteral("all")) {
            condition.anyTag = true;
            return true;
        }
        auto tagBit = [](const QString& word) { const int tag = tagOf(word); return tag ? 1 << tag : 0; };
        if (readSignedWords(words, tagBit, condition.wanted, condition.unwanted))
            return true;
        error = QCoreApplication::translate("Filter", "An unknown tag in \"%1\"").arg(text);
        return false;
    }
    static const QRegularExpression comparison(
        QStringLiteral("^([a-z]*)\\s*([<>])\\s*(\\d+(?:\\.\\d+)?)\\s*([a-z]*)$"));
    const QRegularExpressionMatch match = comparison.match(lower);
    if (match.hasMatch()) {
        const QString prefix = match.captured(1);
        const QString unit = match.captured(4);
        const double number = match.captured(3).toDouble();
        condition.greater = match.captured(2) == QStringLiteral(">");
        const bool sizePrefix = sizePrefixes().contains(prefix);
        const bool agePrefix = agePrefixes().contains(prefix);
        if (!prefix.isEmpty() && !sizePrefix && !agePrefix) {
            error = QCoreApplication::translate("Filter", "An unknown prefix \"%1\"").arg(prefix);
            return false;
        }
        // The prefix chooses size or age; without one the unit does ("m" is megabytes, "min" minutes)
        const bool isSize = sizePrefix || (!agePrefix && sizeUnits().contains(unit));
        if (isSize && sizeUnits().contains(unit)) {
            condition.kind = Kind::size;
            condition.onDiskSize = prefix.isEmpty() || sizePrefixes().value(prefix);
            condition.amount = static_cast<qint64>(number * sizeUnits().value(unit));
            return true;
        }
        if (!isSize && ageUnits().contains(unit)) {
            condition.kind = Kind::age;
            condition.timeField = agePrefixes().value(prefix, 0);
            condition.amount = static_cast<qint64>(number * ageUnits().value(unit));
            return true;
        }
        error = QCoreApplication::translate("Filter", "An unknown unit \"%1\"").arg(unit);
        return false;
    }
    condition.kind = Kind::name;
    condition.mask = maskOf(text);
    return true;
}

bool Filter::matches(const FileTree& tree, NodeIndex file, const FilterContext& context, qint64 now) const
{
    for (const Condition& condition : m_conditions)
        if (meets(condition, tree, file, context, now) == condition.negated)
            return false;
    return true;
}

bool Filter::meets(const Condition& condition, const FileTree& tree, NodeIndex file,
                   const FilterContext& context, qint64 now) const
{
    const Node& node = tree.node(file);
    switch (condition.kind) {
    case Kind::name:
        return condition.mask.match(tree.name(file)).hasMatch();
    case Kind::size: {
        const qint64 size = condition.onDiskSize ? node.diskSize : node.size;
        return condition.greater ? size > condition.amount : size < condition.amount;
    }
    case Kind::age: {
        const quint32 time = condition.timeField == 1 ? node.createTime
                           : condition.timeField == 2 ? node.accessTime : node.modifyTime;
        const qint64 age = now - time;
        return condition.greater ? age > condition.amount : age < condition.amount;
    }
    case Kind::tag:
        if (condition.anyTag)
            return context.tags != 0;
        // "+" joins the tags of which any will do (8.6.4); "-" the tags that may not be there
        return (condition.wanted == 0 || (context.tags & condition.wanted))
               && !(context.tags & condition.unwanted);
    case Kind::attribute: {
        int have = 0;
        if (node.flags & NodeFlag::hidden) have |= FilterAttribute::hidden;
        if (node.flags & NodeFlag::readOnly) have |= FilterAttribute::readOnly;
        if (node.flags & NodeFlag::executable) have |= FilterAttribute::executable;
        if (node.flags & NodeFlag::symbolicLink) have |= FilterAttribute::symbolicLink;
        if (node.diskSize < node.size) have |= FilterAttribute::sparse;
        return (have & condition.wanted) == condition.wanted && !(have & condition.unwanted);
    }
    case Kind::fileClass: {
        const FilterClass& fileClass = m_classes[condition.classIndex];
        if (fileClass.executables && (node.flags & NodeFlag::executable))
            return true;
        const QString name = tree.name(file);
        const qsizetype dot = name.lastIndexOf('.');
        return dot > 0 && fileClass.extensions.contains(name.mid(dot + 1).toLower());
    }
    case Kind::folder:
        return context.folderMatches & (1u << condition.folderIndex);
    }
    return false;
}

bool Filter::usesTags() const
{
    for (const Condition& condition : m_conditions)
        if (condition.kind == Kind::tag)
            return true;
    return false;
}

quint32 Filter::folderBits(const QString& folderName) const
{
    quint32 bits = 0;
    for (size_t i = 0; i < m_folderMasks.size(); ++i)
        if (m_folderMasks[i].match(folderName).hasMatch())
            bits |= 1u << i;
    return bits;
}
