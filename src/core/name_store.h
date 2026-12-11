#pragma once

#include <QByteArray>
#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// name_store.h 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

// Holds the names of millions of files compactly: the bytes of every name, as the file system gives them, one after
// the other in large blocks. A stored name never moves, so the pointer returned by store() stays valid for the life
// of the store.
class NameStore
{
public:
    const char* store(const char* bytes, int length);
    const char* store(const QByteArray& bytes);

private:
    static constexpr int blockSize = 1 << 20;
    std::deque<std::unique_ptr<char[]>> m_blocks;
    int m_usedInLastBlock = blockSize;
};
