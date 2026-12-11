#pragma once

#include "core/file_tree.h"

#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <vector>

// --- Version ------------------------------------------------------------
// filter.h 0.1.14

// --- Version history ----------------------------------------------------
// v0.1.14: Whether the filter looks at tags
// v0.1.13: Initial release

// A file class as the filter knows it (":class:Audio/Music", SPECIFICATION.md 8.6.6).
struct FilterClass
{
    QString name;
    QStringList extensions;     // lower case, without the dot
    bool executables = false;   // also every file with the executable permission
};

// What the filter knows of the folders above a file while it walks the tree.
struct FilterContext
{
    int tags = 0;               // the tags of the file and of every folder above it, one bit each (1 << tag)
    quint32 folderMatches = 0;  // bit n: a folder above the file matches the n-th folder condition
};

// A filter (SPECIFICATION.md chapter 8): a list of conditions separated by ";", each met for a file to be shown,
// "|" in front of a condition negates it. Case-insensitive.
class Filter
{
public:
    // Reads a filter; an empty text is no filter. Returns false, with the reason, when a condition cannot be read.
    bool parse(const QString& text, const std::vector<FilterClass>& classes, QString* error = nullptr);
    bool isEmpty() const { return m_conditions.empty(); }

    // Whether a file is shown; now is the time to measure ages against (seconds since 1970)
    bool matches(const FileTree& tree, NodeIndex file, const FilterContext& context, qint64 now) const;
    // The folder conditions ("\temp") a folder's own name meets, one bit each
    quint32 folderBits(const QString& folderName) const;
    // Whether the filter has folder conditions that are not negated (their folders get a bold header, 8.6.7)
    bool hasFolderConditions() const { return !m_folderMasks.empty(); }
    quint32 showingFolderBits() const { return m_showingFolderBits; }
    // The filter has a tag condition: a change of tags changes what it shows
    bool usesTags() const;

private:
    enum class Kind { name, size, age, tag, attribute, fileClass, folder };
    struct Condition
    {
        Kind kind = Kind::name;
        bool negated = false;
        QRegularExpression mask;            // name
        bool onDiskSize = true;             // size
        int timeField = 0;                  // age: 0 modify, 1 create, 2 access
        bool greater = true;                // size, age: ">" or "<"
        qint64 amount = 0;                  // size in bytes, age in seconds
        int wanted = 0;                     // tag: bits that must be set; attribute: flags that must be set
        int unwanted = 0;                   // tag: bits that must not be set; attribute: flags that must not be set
        bool anyTag = false;                // ":all"
        int classIndex = -1;                // fileClass
        int folderIndex = -1;               // folder: the bit of folderMatches
    };

    bool parseCondition(QString text, Condition& condition, const std::vector<FilterClass>& classes,
                        QString& error);
    bool meets(const Condition& condition, const FileTree& tree, NodeIndex file, const FilterContext& context,
               qint64 now) const;

    std::vector<Condition> m_conditions;
    std::vector<QRegularExpression> m_folderMasks;
    std::vector<FilterClass> m_classes;
    quint32 m_showingFolderBits = 0;
};

// The attributes of the filter (8.6.5), as bits of Condition::wanted
namespace FilterAttribute {
constexpr int hidden = 1;
constexpr int readOnly = 2;
constexpr int executable = 4;
constexpr int symbolicLink = 8;
constexpr int sparse = 16;
}
