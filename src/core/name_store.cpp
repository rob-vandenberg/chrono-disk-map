#include "core/name_store.h"

#include <cstring>

// --- Version ------------------------------------------------------------
// name_store.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

const char* NameStore::store(const char* bytes, int length)
{
    if (length <= 0)
        return "";
    if (length > blockSize) {  // a name longer than a block gets a block of its own
        m_blocks.emplace_front(new char[length]);
        std::memcpy(m_blocks.front().get(), bytes, static_cast<std::size_t>(length));
        return m_blocks.front().get();
    }
    if (m_usedInLastBlock + length > blockSize) {
        m_blocks.emplace_back(new char[blockSize]);
        m_usedInLastBlock = 0;
    }
    char* place = m_blocks.back().get() + m_usedInLastBlock;
    std::memcpy(place, bytes, static_cast<std::size_t>(length));
    m_usedInLastBlock += length;
    return place;
}

const char* NameStore::store(const QByteArray& bytes)
{
    return store(bytes.constData(), static_cast<int>(bytes.size()));
}
