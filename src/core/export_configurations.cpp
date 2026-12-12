#include "core/export_configurations.h"
#include <QCoreApplication>

#include <QFile>
#include <QSaveFile>
#include <QSettings>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <algorithm>

// --- Version ------------------------------------------------------------
// export_configurations.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: The messages a person sees go through the translation call
// v0.2.18: Initial release

namespace {
const QString formatName = QStringLiteral("chrono-disk-map-export");

struct Field
{
    const char* key;
    QString ExportConfiguration::*text;
};
const Field textFields[] = {{"name", &ExportConfiguration::name},           {"fileName", &ExportConfiguration::fileName},
                            {"fileExtension", &ExportConfiguration::fileExtension}, {"header", &ExportConfiguration::header},
                            {"detail", &ExportConfiguration::detail},       {"footer", &ExportConfiguration::footer}};

int clampChoice(int value)
{
    return value >= 0 && value <= 2 ? value : 0;
}
}  // namespace

std::vector<ExportConfiguration> loadExportConfigurations()
{
    std::vector<ExportConfiguration> list = builtInExportConfigurations();
    QSettings store;
    const int count = store.beginReadArray(QStringLiteral("exportConfigurations"));
    for (int index = 0; index < count; ++index) {
        store.setArrayIndex(index);
        ExportConfiguration configuration;
        for (const Field& field : textFields)
            configuration.*field.text = store.value(QLatin1String(field.key)).toString();
        configuration.blockSorting = clampChoice(store.value(QStringLiteral("blockSorting")).toInt());
        configuration.fineSorting = clampChoice(store.value(QStringLiteral("fineSorting")).toInt());
        configuration.descending = store.value(QStringLiteral("descending")).toBool();
        if (configuration.name.isEmpty())
            continue;
        // A stored one the program comes with replaces it, and stays one that cannot be deleted
        auto same = std::find_if(list.begin(), list.end(),
                                 [&configuration](const ExportConfiguration& known) { return known.name == configuration.name; });
        if (same != list.end()) {
            if (same->binary)
                continue;
            configuration.builtIn = same->builtIn;
            *same = configuration;
        } else {
            list.push_back(configuration);
        }
    }
    store.endArray();
    return list;
}

void storeExportConfigurations(const std::vector<ExportConfiguration>& configurations)
{
    // What the program comes with is stored only when it was changed
    const std::vector<ExportConfiguration> original = builtInExportConfigurations();
    std::vector<const ExportConfiguration*> stored;
    for (const ExportConfiguration& configuration : configurations) {
        if (configuration.binary)
            continue;
        const auto same = std::find_if(original.begin(), original.end(),
                                       [&configuration](const ExportConfiguration& known) { return known == configuration; });
        if (same == original.end())
            stored.push_back(&configuration);
    }
    QSettings store;
    store.remove(QStringLiteral("exportConfigurations"));
    store.beginWriteArray(QStringLiteral("exportConfigurations"), static_cast<int>(stored.size()));
    for (std::size_t index = 0; index < stored.size(); ++index) {
        store.setArrayIndex(static_cast<int>(index));
        for (const Field& field : textFields)
            store.setValue(QLatin1String(field.key), stored[index]->*field.text);
        store.setValue(QStringLiteral("blockSorting"), stored[index]->blockSorting);
        store.setValue(QStringLiteral("fineSorting"), stored[index]->fineSorting);
        store.setValue(QStringLiteral("descending"), stored[index]->descending);
    }
    store.endArray();
}

bool writeExportConfigurationFile(const QString& path, const ExportConfiguration& configuration, QString* error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(formatName);
    xml.writeAttribute(QStringLiteral("version"), QStringLiteral("1"));
    for (const Field& field : textFields)
        xml.writeTextElement(QLatin1String(field.key), configuration.*field.text);
    xml.writeTextElement(QStringLiteral("blockSorting"), QString::number(configuration.blockSorting));
    xml.writeTextElement(QStringLiteral("fineSorting"), QString::number(configuration.fineSorting));
    xml.writeTextElement(QStringLiteral("descending"), configuration.descending ? QStringLiteral("true") : QStringLiteral("false"));
    xml.writeEndElement();
    xml.writeEndDocument();
    if (xml.hasError() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

bool readExportConfigurationFile(const QString& path, ExportConfiguration& configuration, QString* error)
{
    auto refuse = [error](const QString& reason) {
        if (error)
            *error = reason;
        return false;
    };
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return refuse(file.errorString());
    QXmlStreamReader xml(&file);
    if (!xml.readNextStartElement() || xml.name() != formatName)
        return refuse(QCoreApplication::translate("ExportConfigurations", "This is no export configuration of Chrono Disk Map."));
    ExportConfiguration read;
    while (xml.readNextStartElement()) {
        const QString key = xml.name().toString();
        const QString value = xml.readElementText();
        bool known = false;
        for (const Field& field : textFields) {
            if (key == QLatin1String(field.key)) {
                read.*field.text = value;
                known = true;
            }
        }
        if (known)
            continue;
        if (key == QLatin1String("blockSorting"))
            read.blockSorting = clampChoice(value.toInt());
        else if (key == QLatin1String("fineSorting"))
            read.fineSorting = clampChoice(value.toInt());
        else if (key == QLatin1String("descending"))
            read.descending = value == QLatin1String("true");
    }
    if (xml.hasError())
        return refuse(QCoreApplication::translate("ExportConfigurations", "The file is damaged: %1").arg(xml.errorString()));
    if (read.name.trimmed().isEmpty())
        return refuse(QCoreApplication::translate("ExportConfigurations", "The configuration has no name."));
    configuration = read;
    return true;
}
