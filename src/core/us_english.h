#pragma once

// --- Version ------------------------------------------------------------
// us_english.h 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: Initial release

// Installs US English, the primary language (application-requirements.md 8.2): the code holds its words, and its
// file holds the singular and plural of every count ("1 message", "3 messages"). Another language goes on top of
// it. Called once at the start, before the first text is shown; the tests call it too.
void installUsEnglish();
