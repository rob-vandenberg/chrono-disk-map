#pragma once

#include <QString>
#include <QStringList>
#include <vector>

// --- Version ------------------------------------------------------------
// command_line.h 0.2.21

// --- Version history ----------------------------------------------------
// v0.2.21: Initial release

// One command of the command line (SPECIFICATION.md 15.4)
struct Command
{
    enum class Kind { scan, load, filter, exportTo, autoclose };
    Kind kind = Kind::scan;
    QStringList values;  // scan and load: the paths (";" splits one argument into several); filter: the filter;
                         // export: the configuration's name and the file
};

// Reads the program's own arguments (without the program's name): commands in any number and order. False, with the
// reason naming the command, when one cannot be read; then nothing of it is run.
bool parseCommandLine(const QStringList& arguments, std::vector<Command>& commands, QString* error);
