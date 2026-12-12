#include "ui/settings_dialog.h"
#include "ui/settings/theme.h"
#include "ui/settings/program_scale.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSlider>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// settings_dialog.cpp 1.0.30

// --- Version history ----------------------------------------------------
// v1.0.30: Every size at 100%, scaled with the UI scaling (application-requirements.md 10)
// v1.0.29: Every text through tr() (a modal window: built in the language in use)
// v1.0.28: The theme's colours: no fixed colours, no style sheets (application-requirements.md 9.2)
// v0.3.25: Every icon is drawn by us, none taken from the desktop's theme
// v0.3.23: "Popup log console on event" is gone: the log never opens by itself
// v0.2.20: Initial release

namespace {
QIcon colourIcon(const QColor& colour)
{
    // 14 px at 100%, in the scale in use (application-requirements.md 10)
    const int side = chrono_disk_map::scaledSize(14);
    QPixmap square(side, side);
    square.fill(colour);
    QPainter painter(&square);
    painter.setPen(chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::FieldBorder));
    painter.drawRect(0, 0, side - 1, side - 1);
    return QIcon(square);
}

void paintSwatch(QPushButton* swatch, const QColor& colour)
{
    swatch->setProperty("colour", colour);
    swatch->setIcon(colourIcon(colour));
    swatch->setText(colour.name());
}

QColor swatchColour(const QPushButton* swatch)
{
    return swatch->property("colour").value<QColor>();
}

QStringList splitExtensions(const QString& text)
{
    QStringList extensions;
    for (QString extension : text.split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        extension = extension.trimmed().toLower();
        while (extension.startsWith(QLatin1Char('.')) || extension.startsWith(QLatin1Char('*')))
            extension.remove(0, 1);
        if (!extension.isEmpty() && !extensions.contains(extension))
            extensions << extension;
    }
    return extensions;
}
}  // namespace

SettingsDialog::SettingsDialog(const AppSettings& settings, QWidget* parent)
    : QDialog(parent), m_settings(settings), m_fileClasses(settings.fileClasses)
{
    setWindowTitle(tr("Chrono Disk Map Configuration"));
    m_tabs = new QTabWidget(this);
    m_tabs->addTab(createGeometryTab(), QIcon(QStringLiteral(":/icon-settings-geometry.svg")), tr("Geometry"));
    m_tabs->addTab(createAnimationTab(), QIcon(QStringLiteral(":/icon-settings-animation.svg")), tr("Animation"));
    m_tabs->addTab(createBehaviorTab(), QIcon(QStringLiteral(":/icon-settings-behavior.svg")), tr("Behavior"));
    m_tabs->addTab(createLookTab(), QIcon(QStringLiteral(":/icon-settings-look.svg")), tr("Look"));
    m_tabs->addTab(createStylesTab(), QIcon(QStringLiteral(":/icon-settings-styles.svg")), tr("Styles"));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_tabs, 1);
    layout->addWidget(buttons);
}

QSlider* SettingsDialog::addSlider(QGridLayout* grid, const QString& name, const char* objectName, const QString& low,
                                   const QString& high, int value, int minimum, int maximum)
{
    const int row = grid->rowCount();
    auto* slider = new QSlider(Qt::Horizontal, this);
    slider->setObjectName(QLatin1String(objectName));
    slider->setRange(minimum, maximum);
    slider->setValue(value);
    grid->addWidget(new QLabel(name, this), row, 0, 1, 3);
    grid->addWidget(new QLabel(low, this), row + 1, 0);
    grid->addWidget(slider, row + 1, 1);
    grid->addWidget(new QLabel(high, this), row + 1, 2);
    return slider;
}

QCheckBox* SettingsDialog::makeCheck(const QString& text, const char* objectName, bool on)
{
    auto* check = new QCheckBox(text, this);
    check->setObjectName(QLatin1String(objectName));
    check->setChecked(on);
    return check;
}

QPushButton* SettingsDialog::makeSwatch(const char* objectName, const QColor& colour)
{
    auto* swatch = new QPushButton(this);
    swatch->setObjectName(QLatin1String(objectName));
    paintSwatch(swatch, colour);
    connect(swatch, &QPushButton::clicked, this, [this, swatch] { chooseColour(swatch); });
    return swatch;
}

void SettingsDialog::chooseColour(QPushButton* swatch)
{
    const QColor chosen = QColorDialog::getColor(swatchColour(swatch), this);
    if (!chosen.isValid())
        return;
    paintSwatch(swatch, chosen);
    if (swatch == m_classColour)
        changeSelectedClass();
}

QWidget* SettingsDialog::createGeometryTab()
{
    auto* page = new QWidget(this);
    auto* grid = new QGridLayout(page);
    addSlider(grid, tr("Element font size"), "elementFontSize", tr("Small"), tr("Big"),
              m_settings.elementFontSize);
    addSlider(grid, tr("Minimum element size (pixel)"), "minimumElementSize", tr("Small"),
              tr("Big"), m_settings.minimumElementSize);
    addSlider(grid, tr("Element proportions"), "elementProportions", tr("Tall"),
              tr("Wide"), m_settings.elementProportions);
    addSlider(grid, tr("Initial detail level"), "initialDetailLevel", QStringLiteral("1"), QStringLiteral("15"),
              m_settings.initialDetailLevel, 1, 15);
    const int row = grid->rowCount();
    grid->addWidget(makeCheck(tr("Show free space on new views"), "showFreeSpaceOnNewViews",
                              m_settings.showFreeSpaceOnNewViews), row, 0, 1, 3);
    grid->addWidget(makeCheck(tr("Show unknown space on new views"), "showUnknownSpaceOnNewViews",
                              m_settings.showUnknownSpaceOnNewViews), row + 1, 0, 1, 3);
    grid->addWidget(makeCheck(tr("Sort items"), "sortItems", m_settings.sortItems), row + 2, 0, 1, 3);
    grid->setRowStretch(row + 3, 1);
    return page;
}

QWidget* SettingsDialog::createAnimationTab()
{
    auto* page = new QWidget(this);
    auto* grid = new QGridLayout(page);
    addSlider(grid, tr("Zoom animation duration"), "zoomAnimationDuration", tr("Fast"),
              tr("Slow"), m_settings.zoomAnimationDuration);
    int row = grid->rowCount();
    grid->addWidget(makeCheck(tr("DynaZoom (elements do arrange during zoom)"), "dynaZoom",
                              m_settings.dynaZoom), row, 0, 1, 3);
    addSlider(grid, tr("Animation smoothness (framerate)"), "animationSmoothness", tr("Smooth"),
              tr("Jerky"), m_settings.animationSmoothness);
    row = grid->rowCount();
    grid->addWidget(makeCheck(tr("DynaSmooth (framerate depends on user interaction)"), "dynaSmooth",
                              m_settings.dynaSmooth), row, 0, 1, 3);
    grid->setRowStretch(row + 1, 1);
    return page;
}

QWidget* SettingsDialog::createBehaviorTab()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    auto group = [this, layout](const QString& title, std::initializer_list<QCheckBox*> checks) {
        auto* box = new QGroupBox(title, this);
        auto* inner = new QVBoxLayout(box);
        for (QCheckBox* check : checks)
            inner->addWidget(check);
        layout->addWidget(box);
    };
    group(tr("File System"),
          {makeCheck(tr("File system changes detection"), "changesDetection", m_settings.changesDetection)});
    group(tr("Main window"), {makeCheck(tr("Flash window after scan if hidden"),
                                                    "flashWindowAfterScan", m_settings.flashWindowAfterScan)});
    group(tr("Element tooltip"),
          {makeCheck(tr("Keep open on change"), "tooltipKeepOpen", m_settings.tooltipKeepOpen),
           makeCheck(tr("Show file date and time"), "tooltipDateAndTime", m_settings.tooltipDateAndTime),
           makeCheck(tr("Show file age"), "tooltipAge", m_settings.tooltipAge)});
    group(tr("Log"),
          {makeCheck(tr("Log scan warnings"), "logScanWarnings", m_settings.logScanWarnings)});
    layout->addStretch(1);
    return page;
}

QWidget* SettingsDialog::createLookTab()
{
    auto* page = new QWidget(this);
    auto* grid = new QGridLayout(page);
    addSlider(grid, tr("Level contrast"), "levelContrast", tr("Flat"), tr("Deep"),
              m_settings.levelContrast);
    addSlider(grid, tr("Border contrast"), "borderContrast", tr("Smooth"), tr("Hard"),
              m_settings.borderContrast);
    addSlider(grid, tr("Hilight halo levels"), "haloLevels", tr("Quiet"),
              tr("Psychedelic"), m_settings.haloLevels);
    const int row = grid->rowCount();
    auto* checks = new QHBoxLayout;
    checks->addWidget(makeCheck(tr("Mouse hover"), "mouseHover", m_settings.mouseHover));
    checks->addWidget(makeCheck(tr("Drop shadow"), "dropShadow", m_settings.dropShadow));
    checks->addStretch(1);
    grid->addLayout(checks, row, 0, 1, 3);
    grid->setRowStretch(row + 1, 1);
    return page;
}

QWidget* SettingsDialog::createStylesTab()
{
    auto* page = new QWidget(this);
    m_defaultStyle = new QComboBox(page);
    m_defaultStyle->setObjectName(QStringLiteral("defaultViewStyle"));
    m_defaultStyle->addItems({tr("Flat Colors"), tr("File Classes")});
    m_defaultStyle->setCurrentIndex(std::clamp(m_settings.defaultViewStyle, 0, 1));
    auto* top = new QHBoxLayout;
    top->addStretch(1);
    top->addWidget(new QLabel(tr("Default view style"), page));
    top->addWidget(m_defaultStyle);

    // Flat Colors: five swatches
    auto* flat = new QWidget(page);
    auto* flatGrid = new QGridLayout(flat);
    const std::tuple<const char*, const char*, QColor> swatches[] = {
        {QT_TR_NOOP("Drive"), "driveColour", m_settings.driveColour},
        {QT_TR_NOOP("Folder"), "folderColour", m_settings.folderColour},
        {QT_TR_NOOP("File (default)"), "fileColour", m_settings.fileColour},
        {QT_TR_NOOP("Free space"), "freeSpaceColour", m_settings.freeSpaceColour},
        {QT_TR_NOOP("Unknown space"), "unknownSpaceColour", m_settings.unknownSpaceColour}};
    int row = 0;
    for (const auto& [label, name, colour] : swatches) {
        flatGrid->addWidget(new QLabel(tr(label), flat), row, 0);
        flatGrid->addWidget(makeSwatch(name, colour), row, 1);
        ++row;
    }
    flatGrid->setRowStretch(row, 1);

    // File Classes: the list, add and delete, and the fields of the selected class
    auto* classes = new QWidget(page);
    m_classes = new QListWidget(classes);
    m_classes->setObjectName(QStringLiteral("fileClasses"));
    auto* add = new QToolButton(classes);
    add->setObjectName(QStringLiteral("addClass"));
    add->setText(QStringLiteral("+"));
    add->setToolTip(tr("Add a class"));
    // The sign in the theme's text colour, bold; no colours or fonts in style sheets (application-requirements.md 9.2)
    QFont bold = add->font();
    bold.setBold(true);
    add->setFont(bold);
    auto* remove = new QToolButton(classes);
    remove->setObjectName(QStringLiteral("deleteClass"));
    remove->setText(QStringLiteral("x"));
    remove->setToolTip(tr("Delete the selected class"));
    remove->setFont(bold);
    QPalette danger = remove->palette();
    danger.setColor(QPalette::ButtonText, chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Danger));
    remove->setPalette(danger);
    m_classDescription = new QLineEdit(classes);
    m_classDescription->setObjectName(QStringLiteral("classDescription"));
    m_classExtensions = new QLineEdit(classes);
    m_classExtensions->setObjectName(QStringLiteral("classExtensions"));
    m_classExtensions->setPlaceholderText(QStringLiteral("jpg;png;gif"));
    m_classColour = makeSwatch("classColour", chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Base));
    auto* listButtons = new QVBoxLayout;
    listButtons->addWidget(add);
    listButtons->addWidget(remove);
    listButtons->addStretch(1);
    auto* listRow = new QHBoxLayout;
    listRow->addWidget(m_classes, 1);
    listRow->addLayout(listButtons);
    auto* fields = new QGridLayout;
    fields->addWidget(new QLabel(tr("Description"), classes), 0, 0);
    fields->addWidget(m_classDescription, 0, 1);
    fields->addWidget(new QLabel(tr("Extensions"), classes), 1, 0);
    fields->addWidget(m_classExtensions, 1, 1);
    fields->addWidget(new QLabel(tr("Class color"), classes), 2, 0);
    fields->addWidget(m_classColour, 2, 1, Qt::AlignLeft);
    auto* classLayout = new QVBoxLayout(classes);
    classLayout->addLayout(listRow, 1);
    classLayout->addLayout(fields);
    connect(m_classes, &QListWidget::currentRowChanged, this, &SettingsDialog::showSelectedClass);
    connect(m_classDescription, &QLineEdit::textEdited, this, &SettingsDialog::changeSelectedClass);
    connect(m_classExtensions, &QLineEdit::textEdited, this, &SettingsDialog::changeSelectedClass);
    connect(add, &QToolButton::clicked, this, [this] {
        m_fileClasses.append({tr("New class"), QColor(0xcc, 0xcc, 0xcc), {}, false});
        showClasses(static_cast<int>(m_fileClasses.size()) - 1);
        m_classDescription->setFocus();
        m_classDescription->selectAll();
    });
    connect(remove, &QToolButton::clicked, this, [this] {
        const int row = m_classes->currentRow();
        if (row < 0 || row >= m_fileClasses.size())
            return;
        m_fileClasses.removeAt(row);
        showClasses(std::min(row, static_cast<int>(m_fileClasses.size()) - 1));
    });
    showClasses(m_fileClasses.isEmpty() ? -1 : 0);

    auto* inner = new QTabWidget(page);
    inner->addTab(flat, tr("Flat Colors"));
    inner->addTab(classes, tr("File Classes"));
    auto* layout = new QVBoxLayout(page);
    layout->addLayout(top);
    layout->addWidget(inner, 1);
    return page;
}

void SettingsDialog::showClasses(int select)
{
    m_showingClass = true;
    m_classes->clear();
    for (const FileClass& fileClass : std::as_const(m_fileClasses))
        m_classes->addItem(new QListWidgetItem(colourIcon(fileClass.colour), fileClass.description));
    m_showingClass = false;
    m_classes->setCurrentRow(select);
    showSelectedClass();
}

void SettingsDialog::showSelectedClass()
{
    if (m_showingClass)
        return;
    const int row = m_classes->currentRow();
    const bool any = row >= 0 && row < m_fileClasses.size();
    m_classDescription->setEnabled(any);
    m_classExtensions->setEnabled(any);
    m_classColour->setEnabled(any);
    m_classDescription->setText(any ? m_fileClasses[row].description : QString());
    m_classExtensions->setText(any ? m_fileClasses[row].extensions.join(QLatin1Char(';')) : QString());
    paintSwatch(m_classColour, any ? m_fileClasses[row].colour : chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Base));
}

void SettingsDialog::changeSelectedClass()
{
    // The fields change the selected class at once, and its line in the list follows (14.5.2)
    const int row = m_classes->currentRow();
    if (row < 0 || row >= m_fileClasses.size())
        return;
    FileClass& fileClass = m_fileClasses[row];
    fileClass.description = m_classDescription->text();
    fileClass.extensions = splitExtensions(m_classExtensions->text());
    fileClass.colour = swatchColour(m_classColour);
    QListWidgetItem* item = m_classes->item(row);
    item->setText(fileClass.description);
    item->setIcon(colourIcon(fileClass.colour));
}

AppSettings SettingsDialog::settings() const
{
    AppSettings result = m_settings;
    auto slider = [this](const char* name) { return findChild<QSlider*>(QLatin1String(name))->value(); };
    auto check = [this](const char* name) { return findChild<QCheckBox*>(QLatin1String(name))->isChecked(); };
    auto colour = [this](const char* name) { return swatchColour(findChild<QPushButton*>(QLatin1String(name))); };
    result.elementFontSize = slider("elementFontSize");
    result.minimumElementSize = slider("minimumElementSize");
    result.elementProportions = slider("elementProportions");
    result.initialDetailLevel = slider("initialDetailLevel");
    result.showFreeSpaceOnNewViews = check("showFreeSpaceOnNewViews");
    result.showUnknownSpaceOnNewViews = check("showUnknownSpaceOnNewViews");
    result.sortItems = check("sortItems");
    result.zoomAnimationDuration = slider("zoomAnimationDuration");
    result.dynaZoom = check("dynaZoom");
    result.animationSmoothness = slider("animationSmoothness");
    result.dynaSmooth = check("dynaSmooth");
    result.changesDetection = check("changesDetection");
    result.flashWindowAfterScan = check("flashWindowAfterScan");
    result.tooltipKeepOpen = check("tooltipKeepOpen");
    result.tooltipDateAndTime = check("tooltipDateAndTime");
    result.tooltipAge = check("tooltipAge");
    result.logScanWarnings = check("logScanWarnings");
    result.levelContrast = slider("levelContrast");
    result.borderContrast = slider("borderContrast");
    result.haloLevels = slider("haloLevels");
    result.mouseHover = check("mouseHover");
    result.dropShadow = check("dropShadow");
    result.defaultViewStyle = m_defaultStyle->currentIndex();
    result.driveColour = colour("driveColour");
    result.folderColour = colour("folderColour");
    result.fileColour = colour("fileColour");
    result.freeSpaceColour = colour("freeSpaceColour");
    result.unknownSpaceColour = colour("unknownSpaceColour");
    result.fileClasses = m_fileClasses;
    return result;
}
