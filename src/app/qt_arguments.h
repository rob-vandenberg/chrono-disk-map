#pragma once

#include <QByteArray>
#include <vector>

// --- Version ------------------------------------------------------------
// qt_arguments.h 0.0.1

// --- Version history ----------------------------------------------------
// v0.0.1: Initial release

// The arguments Qt is given: the program's own, with -nograb right after the program's name (L-9), so that no
// dropdown or menu takes the keyboard of the whole desktop. The program reads its own files and options from its
// original arguments, never from these. The object must outlive the QApplication it is given to.
class QtArguments
{
public:
    static constexpr const char* noGrabSwitch = "-nograb";

    QtArguments(int originalCount, char** originalValues);

    int& count();
    char** values();

private:
    std::vector<QByteArray> m_texts;
    std::vector<char*> m_pointers;
    int m_count = 0;
};
