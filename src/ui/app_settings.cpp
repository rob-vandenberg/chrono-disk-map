#include "ui/app_settings.h"

#include <QSettings>
#include <cmath>

// --- Version ------------------------------------------------------------
// app_settings.cpp 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: "Popup log console on event" is gone: the log never opens by itself
// v0.0.6: Initial release

QList<FileClass> AppSettings::defaultFileClasses()
{
    auto split = [](const char* list) { return QString::fromLatin1(list).split(QLatin1Char(';')); };
    return {
        {QStringLiteral("Archives/Disk images"), QColor(0x00, 0x00, 0xff),
         split("zip;7zip;rar;iso;7z;tar;gz;tgz;bz2;xz;zst;img;deb;rpm;appimage"), false},
        {QStringLiteral("Audio/Music"), QColor(0xff, 0x80, 0xc0), split("mp3;flac;ogg;opus;wav;m4a;aac;wma"), false},
        {QStringLiteral("Executables/System files"), QColor(0xff, 0xff, 0x00), split("exe;dll;sys;so;ko;bin;run;sh"),
         true},
        {QStringLiteral("Pictures/Images"), QColor(0x00, 0xff, 0x00),
         split("jpg;jpeg;png;gif;bmp;webp;tif;tiff;svg;heic;raw"), false},
        {QStringLiteral("Video/Movies"), QColor(0xff, 0x00, 0x00), split("mp4;mkv;avi;mov;webm;wmv;mpg;mpeg;m4v"),
         false},
    };
}

int AppSettings::framesPerSecond() const
{
    // "Smooth" (0 %) is 60 frames a second, each 50 % halves it: 50 % = 30, "Jerky" (100 %) = 15
    return static_cast<int>(std::lround(60.0 * std::pow(2.0, -animationSmoothness / 50.0)));
}

AppSettings AppSettings::load()
{
    AppSettings settings;
    QSettings store;
    store.beginGroup(QStringLiteral("Geometry"));
    settings.elementFontSize = store.value(QStringLiteral("elementFontSize"), settings.elementFontSize).toInt();
    settings.minimumElementSize = store.value(QStringLiteral("minimumElementSize"), settings.minimumElementSize).toInt();
    settings.elementProportions = store.value(QStringLiteral("elementProportions"), settings.elementProportions).toInt();
    settings.initialDetailLevel = store.value(QStringLiteral("initialDetailLevel"), settings.initialDetailLevel).toInt();
    settings.showFreeSpaceOnNewViews = store.value(QStringLiteral("showFreeSpaceOnNewViews"), false).toBool();
    settings.showUnknownSpaceOnNewViews = store.value(QStringLiteral("showUnknownSpaceOnNewViews"), false).toBool();
    settings.sortItems = store.value(QStringLiteral("sortItems"), true).toBool();
    store.endGroup();
    store.beginGroup(QStringLiteral("Animation"));
    settings.zoomAnimationDuration = store.value(QStringLiteral("zoomAnimationDuration"), 55).toInt();
    settings.dynaZoom = store.value(QStringLiteral("dynaZoom"), false).toBool();
    settings.animationSmoothness = store.value(QStringLiteral("animationSmoothness"), 50).toInt();
    settings.dynaSmooth = store.value(QStringLiteral("dynaSmooth"), true).toBool();
    store.endGroup();
    store.beginGroup(QStringLiteral("Behavior"));
    settings.changesDetection = store.value(QStringLiteral("changesDetection"), true).toBool();
    settings.flashWindowAfterScan = store.value(QStringLiteral("flashWindowAfterScan"), true).toBool();
    settings.tooltipKeepOpen = store.value(QStringLiteral("tooltipKeepOpen"), true).toBool();
    settings.tooltipDateAndTime = store.value(QStringLiteral("tooltipDateAndTime"), false).toBool();
    settings.tooltipAge = store.value(QStringLiteral("tooltipAge"), true).toBool();
    settings.logScanWarnings = store.value(QStringLiteral("logScanWarnings"), true).toBool();
    store.endGroup();
    store.beginGroup(QStringLiteral("Look"));
    settings.levelContrast = store.value(QStringLiteral("levelContrast"), 20).toInt();
    settings.borderContrast = store.value(QStringLiteral("borderContrast"), 55).toInt();
    settings.haloLevels = store.value(QStringLiteral("haloLevels"), 30).toInt();
    settings.mouseHover = store.value(QStringLiteral("mouseHover"), true).toBool();
    settings.dropShadow = store.value(QStringLiteral("dropShadow"), true).toBool();
    store.endGroup();
    store.beginGroup(QStringLiteral("Styles"));
    settings.defaultViewStyle = store.value(QStringLiteral("defaultViewStyle"), 0).toInt();
    settings.driveColour = store.value(QStringLiteral("driveColour"), settings.driveColour).value<QColor>();
    settings.folderColour = store.value(QStringLiteral("folderColour"), settings.folderColour).value<QColor>();
    settings.fileColour = store.value(QStringLiteral("fileColour"), settings.fileColour).value<QColor>();
    settings.freeSpaceColour = store.value(QStringLiteral("freeSpaceColour"), settings.freeSpaceColour).value<QColor>();
    settings.unknownSpaceColour =
        store.value(QStringLiteral("unknownSpaceColour"), settings.unknownSpaceColour).value<QColor>();
    // Once the classes were saved, they are what was saved, also when the user deleted every class
    const bool classesSaved = store.contains(QStringLiteral("fileClasses/size"));
    const int classCount = store.beginReadArray(QStringLiteral("fileClasses"));
    if (classesSaved) {
        settings.fileClasses.clear();
        for (int index = 0; index < classCount; ++index) {
            store.setArrayIndex(index);
            FileClass fileClass;
            fileClass.description = store.value(QStringLiteral("description")).toString();
            fileClass.colour = store.value(QStringLiteral("colour")).value<QColor>();
            fileClass.extensions = store.value(QStringLiteral("extensions")).toStringList();
            fileClass.executables = store.value(QStringLiteral("executables"), false).toBool();
            settings.fileClasses.append(fileClass);
        }
    }
    store.endArray();
    store.endGroup();
    return settings;
}

void AppSettings::save() const
{
    QSettings store;
    store.beginGroup(QStringLiteral("Geometry"));
    store.setValue(QStringLiteral("elementFontSize"), elementFontSize);
    store.setValue(QStringLiteral("minimumElementSize"), minimumElementSize);
    store.setValue(QStringLiteral("elementProportions"), elementProportions);
    store.setValue(QStringLiteral("initialDetailLevel"), initialDetailLevel);
    store.setValue(QStringLiteral("showFreeSpaceOnNewViews"), showFreeSpaceOnNewViews);
    store.setValue(QStringLiteral("showUnknownSpaceOnNewViews"), showUnknownSpaceOnNewViews);
    store.setValue(QStringLiteral("sortItems"), sortItems);
    store.endGroup();
    store.beginGroup(QStringLiteral("Animation"));
    store.setValue(QStringLiteral("zoomAnimationDuration"), zoomAnimationDuration);
    store.setValue(QStringLiteral("dynaZoom"), dynaZoom);
    store.setValue(QStringLiteral("animationSmoothness"), animationSmoothness);
    store.setValue(QStringLiteral("dynaSmooth"), dynaSmooth);
    store.endGroup();
    store.beginGroup(QStringLiteral("Behavior"));
    store.setValue(QStringLiteral("changesDetection"), changesDetection);
    store.setValue(QStringLiteral("flashWindowAfterScan"), flashWindowAfterScan);
    store.setValue(QStringLiteral("tooltipKeepOpen"), tooltipKeepOpen);
    store.setValue(QStringLiteral("tooltipDateAndTime"), tooltipDateAndTime);
    store.setValue(QStringLiteral("tooltipAge"), tooltipAge);
    store.remove(QStringLiteral("popupLogConsole"));  // a setting of earlier versions
    store.setValue(QStringLiteral("logScanWarnings"), logScanWarnings);
    store.endGroup();
    store.beginGroup(QStringLiteral("Look"));
    store.setValue(QStringLiteral("levelContrast"), levelContrast);
    store.setValue(QStringLiteral("borderContrast"), borderContrast);
    store.setValue(QStringLiteral("haloLevels"), haloLevels);
    store.setValue(QStringLiteral("mouseHover"), mouseHover);
    store.setValue(QStringLiteral("dropShadow"), dropShadow);
    store.endGroup();
    store.beginGroup(QStringLiteral("Styles"));
    store.setValue(QStringLiteral("defaultViewStyle"), defaultViewStyle);
    store.setValue(QStringLiteral("driveColour"), driveColour);
    store.setValue(QStringLiteral("folderColour"), folderColour);
    store.setValue(QStringLiteral("fileColour"), fileColour);
    store.setValue(QStringLiteral("freeSpaceColour"), freeSpaceColour);
    store.setValue(QStringLiteral("unknownSpaceColour"), unknownSpaceColour);
    store.beginWriteArray(QStringLiteral("fileClasses"), static_cast<int>(fileClasses.size()));
    for (int index = 0; index < fileClasses.size(); ++index) {
        store.setArrayIndex(index);
        store.setValue(QStringLiteral("description"), fileClasses[index].description);
        store.setValue(QStringLiteral("colour"), fileClasses[index].colour);
        store.setValue(QStringLiteral("extensions"), fileClasses[index].extensions);
        store.setValue(QStringLiteral("executables"), fileClasses[index].executables);
    }
    store.endArray();
    store.endGroup();
}
