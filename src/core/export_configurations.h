#pragma once

#include "core/export_template.h"

#include <QString>
#include <vector>

// --- Version ------------------------------------------------------------
// export_configurations.h 0.2.18

// --- Version history ----------------------------------------------------
// v0.2.18: Initial release

// The export configurations kept between runs (SPECIFICATION.md 13.1.9, 13.1.11): the ones the program comes with,
// as the user last stored them, then the user's own.
std::vector<ExportConfiguration> loadExportConfigurations();
void storeExportConfigurations(const std::vector<ExportConfiguration>& configurations);

// One configuration as a file of our own format (.cdmexport, XML). False, with the reason, when it cannot be written
// or read.
bool writeExportConfigurationFile(const QString& path, const ExportConfiguration& configuration, QString* error);
bool readExportConfigurationFile(const QString& path, ExportConfiguration& configuration, QString* error);
