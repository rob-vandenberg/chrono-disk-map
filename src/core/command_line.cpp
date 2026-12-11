#include "core/command_line.h"

// --- Version ------------------------------------------------------------
// command_line.cpp 0.2.21

// --- Version history ----------------------------------------------------
// v0.2.21: Initial release

bool parseCommandLine(const QStringList& arguments, std::vector<Command>& commands, QString* error)
{
    auto refuse = [error](const QString& reason) {
        if (error)
            *error = reason;
        return false;
    };
    std::vector<Command> read;
    bool openedBefore = false;  // filter and export act on the view of the scan or load just before them
    for (qsizetype position = 0; position < arguments.size(); ++position) {
        const QString word = arguments.at(position);
        const QString name = word.toLower();
        auto take = [&](int count) {
            QStringList values;
            for (int index = 0; index < count; ++index) {
                if (position + 1 >= arguments.size())
                    return QStringList();
                values << arguments.at(++position);
            }
            return values;
        };
        Command command;
        if (name == QLatin1String("scan") || name == QLatin1String("load")) {
            command.kind = name == QLatin1String("scan") ? Command::Kind::scan : Command::Kind::load;
            const QStringList value = take(1);
            if (value.isEmpty())
                return refuse(QStringLiteral("\"%1\" needs a path.").arg(word));
            for (const QString& path : value.first().split(QLatin1Char(';'), Qt::SkipEmptyParts))
                if (!path.trimmed().isEmpty())
                    command.values << path.trimmed();
            if (command.values.isEmpty())
                return refuse(QStringLiteral("\"%1\" needs a path.").arg(word));
            openedBefore = true;
        } else if (name == QLatin1String("filter")) {
            command.kind = Command::Kind::filter;
            command.values = take(1);
            if (command.values.isEmpty())
                return refuse(QStringLiteral("\"filter\" needs a filter."));
            if (!openedBefore)
                return refuse(QStringLiteral("\"filter\" needs a \"scan\" or \"load\" before it."));
        } else if (name == QLatin1String("export")) {
            command.kind = Command::Kind::exportTo;
            command.values = take(2);
            if (command.values.size() != 2)
                return refuse(QStringLiteral("\"export\" needs the name of a configuration and a file."));
            if (!openedBefore)
                return refuse(QStringLiteral("\"export\" needs a \"scan\" or \"load\" before it."));
        } else if (name == QLatin1String("autoclose")) {
            command.kind = Command::Kind::autoclose;
        } else {
            return refuse(QStringLiteral("\"%1\" is not a command. The commands are scan, load, filter, export and "
                                         "autoclose.").arg(word));
        }
        read.push_back(command);
    }
    commands = std::move(read);
    return true;
}
