#pragma once

#include <QString>

#include <functional>

// --- Version ------------------------------------------------------------
// language_switch.h 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 8.4)
// v1.3.111: Initial release: the language changes at once (changelist BW)

class QWidget;

namespace chrono_disk_map {

// Puts this language in use ("nl", "en_US"): the program's texts and Qt's own (buttons, the file and print windows,
// key names). US English, installed by setUpApplication, stays underneath. Every open window is told, and shows its
// texts again in the new language.
void showLanguage(const QString& code);

// Sets texts now, and again whenever the language changes, for as long as the owner lives. The owner is the widget
// the texts belong to, or one that lives as long as they do.
void showTranslated(QWidget* owner, std::function<void()> setTexts);

} // namespace chrono_disk_map
