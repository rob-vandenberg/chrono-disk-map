#include "app/qt_arguments.h"

// --- Version ------------------------------------------------------------
// qt_arguments.cpp 0.0.1

// --- Version history ----------------------------------------------------
// v0.0.1: Initial release

QtArguments::QtArguments(int originalCount, char** originalValues)
{
    for (int index = 0; index < originalCount; ++index) {
        m_texts.emplace_back(originalValues[index]);
        if (index == 0)
            m_texts.emplace_back(noGrabSwitch);
    }
    if (m_texts.empty())
        m_texts.emplace_back(noGrabSwitch);
    for (QByteArray& text : m_texts)
        m_pointers.push_back(text.data());
    m_pointers.push_back(nullptr);  // argv ends with a null pointer
    m_count = static_cast<int>(m_texts.size());
}

int& QtArguments::count()
{
    return m_count;
}

char** QtArguments::values()
{
    return m_pointers.data();
}
