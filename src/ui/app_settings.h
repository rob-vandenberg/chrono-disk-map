#pragma once

#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// app_settings.h 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: "Popup log console on event" is gone: the log never opens by itself
// v0.0.6: Initial release

// One file class of the File Classes style (SPECIFICATION.md chapter 10).
struct FileClass
{
    QString description;
    QColor colour;
    QStringList extensions;     // without the dot, lower case
    bool executables = false;   // also every file with the executable permission
};

// Every setting of Edit > Configure (SPECIFICATION.md chapter 14), with its default, kept between runs in the user's
// configuration folder. The sliders are kept as 0 to 100, as the settings window shows them; the functions below
// turn them into what the map uses.
struct AppSettings
{
    // Geometry
    int elementFontSize = 25;
    int minimumElementSize = 50;
    int elementProportions = 55;
    int initialDetailLevel = 3;
    bool showFreeSpaceOnNewViews = false;
    bool showUnknownSpaceOnNewViews = false;
    bool sortItems = true;
    // Animation
    int zoomAnimationDuration = 55;
    bool dynaZoom = false;
    int animationSmoothness = 50;
    bool dynaSmooth = true;
    // Behavior
    bool changesDetection = true;
    bool flashWindowAfterScan = true;
    bool tooltipKeepOpen = true;
    bool tooltipDateAndTime = false;
    bool tooltipAge = true;
    bool logScanWarnings = true;
    // Look
    int levelContrast = 20;
    int borderContrast = 55;
    int haloLevels = 30;
    bool mouseHover = true;
    bool dropShadow = true;
    // Styles
    int defaultViewStyle = 0;   // 0 Flat Colors, 1 File Classes
    QColor driveColour = QColor(0xff, 0x99, 0x00);
    QColor folderColour = QColor(0xff, 0xcc, 0x99);
    QColor fileColour = QColor(0x99, 0xcc, 0xff);
    QColor freeSpaceColour = QColor(0x00, 0x80, 0x00);
    QColor unknownSpaceColour = QColor(0x80, 0x80, 0x80);
    QList<FileClass> fileClasses = defaultFileClasses();

    static QList<FileClass> defaultFileClasses();
    static AppSettings load();
    void save() const;

    double fontPointSize() const { return 6.0 + elementFontSize * 8.0 / 100.0; }           // 25 % = 8 pt
    double minimumPixels() const { return 2.0 + minimumElementSize * 12.0 / 100.0; }       // 50 % = 8 px
    double proportion() const { return elementProportions / 100.0; }
    int zoomMilliseconds() const { return zoomAnimationDuration * 546 / 100; }            // 55 % = 300 ms
    int framesPerSecond() const;                                                          // 50 % = 30
    int haloLevelCount() const { return (haloLevels + 5) / 10; }                           // 30 % = 3 levels
};
