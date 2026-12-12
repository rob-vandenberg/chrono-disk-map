#include "settings/section_styles.h"

#include "language_switch.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/theme.h"

#include <QColorDialog>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_styles.cpp 1.0.35

// --- Version history ----------------------------------------------------
// v1.0.35: The colour squares 14 px at 100% at every scale: made at the scaled size they were scaled twice
// v1.0.31: Initial release, from the Styles tab of the former settings dialog: one page with three groups
//          (SPECIFICATION.md 14.5); the swatches follow a change of theme (P1, the owner, Q52)

namespace chrono_disk_map {

namespace {

QIcon colourIcon(const QColor& colour)
{
    // 14 px, its outline in the theme's field border colour. The style draws a button's icon as at 100% and scales
    // the drawing: a square made at the scaled size came out scaled twice (4 px at 50%, 32 px at 200%).
    constexpr int side = 14;
    QPixmap square(side, side);
    square.fill(colour);
    {
        QPainter painter(&square);
        painter.setPen(themeColour(ThemeColour::FieldBorder));
        painter.drawRect(0, 0, side - 1, side - 1);
    }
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

bool sameClasses(const QList<FileClass>& one, const QList<FileClass>& other)
{
    if (one.size() != other.size())
        return false;
    for (qsizetype index = 0; index < one.size(); ++index) {
        const FileClass& a = one.at(index);
        const FileClass& b = other.at(index);
        if (a.description != b.description || a.colour != b.colour || a.extensions != b.extensions
            || a.executables != b.executables)
            return false;
    }
    return true;
}

} // namespace

StylesSection::StylesSection(const SettingsContext& context)
    : m_context(context)
{
    // Default view style: a dropdown as wide as its longest item (application-requirements.md 4 item 4)
    QLabel* styleHeading = addHeading(QString());
    m_defaultStyle = new QComboBox;
    m_defaultStyle->setObjectName(QStringLiteral("defaultViewStyle"));
    m_defaultStyle->addItems({QString(), QString()});
    m_defaultStyle->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    auto* styleRow = new QHBoxLayout;
    styleRow->addWidget(m_defaultStyle);
    styleRow->addStretch(1);
    rows()->addLayout(styleRow);
    addSeparator();

    // Flat colors: five labelled swatches; a click opens the colour picker
    QLabel* flatHeading = addHeading(QString());
    const std::tuple<const char*, const char*, QColor AppSettings::*> swatches[] = {
        {QT_TR_NOOP("Drive"), "driveColour", &AppSettings::driveColour},
        {QT_TR_NOOP("Folder"), "folderColour", &AppSettings::folderColour},
        {QT_TR_NOOP("File (default)"), "fileColour", &AppSettings::fileColour},
        {QT_TR_NOOP("Free space"), "freeSpaceColour", &AppSettings::freeSpaceColour},
        {QT_TR_NOOP("Unknown space"), "unknownSpaceColour", &AppSettings::unknownSpaceColour}};
    auto* flatGrid = new QGridLayout;
    QList<std::pair<QLabel*, const char*>> flatLabels;
    int row = 0;
    for (const auto& [label, name, field] : swatches) {
        auto* words = new QLabel;
        flatLabels.append({words, label});
        QPushButton* swatch = makeSwatch(name);
        flatGrid->addWidget(words, row, 0);
        flatGrid->addWidget(swatch, row, 1, Qt::AlignLeft);
        m_flatSwatches.append({swatch, field});
        ++row;
    }
    flatGrid->setColumnStretch(2, 1);
    rows()->addLayout(flatGrid);
    addSeparator();

    // File classes: the list with + and x, and under it the selected class's fields
    QLabel* classesHeading = addHeading(QString());
    m_classes = new QListWidget;
    m_classes->setObjectName(QStringLiteral("fileClasses"));
    auto* add = new QToolButton;
    add->setObjectName(QStringLiteral("addClass"));
    add->setText(QStringLiteral("+"));
    QFont bold = add->font();
    bold.setBold(true);
    add->setFont(bold);
    m_remove = new QToolButton;
    m_remove->setObjectName(QStringLiteral("deleteClass"));
    m_remove->setText(QStringLiteral("x"));
    m_remove->setFont(bold);
    m_classDescription = new QLineEdit;
    m_classDescription->setObjectName(QStringLiteral("classDescription"));
    m_classExtensions = new QLineEdit;
    m_classExtensions->setObjectName(QStringLiteral("classExtensions"));
    m_classExtensions->setPlaceholderText(QStringLiteral("jpg;png;gif"));
    m_classColour = makeSwatch("classColour");
    auto* listButtons = new QVBoxLayout;
    listButtons->addWidget(add);
    listButtons->addWidget(m_remove);
    listButtons->addStretch(1);
    auto* listRow = new QHBoxLayout;
    listRow->addWidget(m_classes, 1);
    listRow->addLayout(listButtons);
    auto* fields = new QGridLayout;
    auto* descriptionLabel = new QLabel;
    auto* extensionsLabel = new QLabel;
    auto* colourLabel = new QLabel;
    fields->addWidget(descriptionLabel, 0, 0);
    fields->addWidget(m_classDescription, 0, 1);
    fields->addWidget(extensionsLabel, 1, 0);
    fields->addWidget(m_classExtensions, 1, 1);
    fields->addWidget(colourLabel, 2, 0);
    fields->addWidget(m_classColour, 2, 1, Qt::AlignLeft);
    // The class list takes the height the window leaves (fillHeight), so that more classes show in a larger window
    rows()->addLayout(listRow, 1);
    rows()->addLayout(fields);
    addSeparator();
    fillHeight();

    connect(m_classes, &QListWidget::currentRowChanged, this, &StylesSection::showSelectedClass);
    connect(m_classDescription, &QLineEdit::textEdited, this, &StylesSection::changeSelectedClass);
    connect(m_classExtensions, &QLineEdit::textEdited, this, &StylesSection::changeSelectedClass);
    connect(add, &QToolButton::clicked, this, [this] {
        m_fileClasses.append({tr("New class"), QColor(0xcc, 0xcc, 0xcc), {}, false});
        showClasses(static_cast<int>(m_fileClasses.size()) - 1);
        m_classDescription->setFocus();
        m_classDescription->selectAll();
        colourChanged();
    });
    connect(m_remove, &QToolButton::clicked, this, [this] {
        const int current = m_classes->currentRow();
        if (current < 0 || current >= m_fileClasses.size())
            return;
        m_fileClasses.removeAt(current);
        showClasses(std::min(current, static_cast<int>(m_fileClasses.size()) - 1));
        colourChanged();
    });
    connect(&m_context.appearance, &Appearance::themeChanged, this, &StylesSection::repaintSwatches);
    whenScaled(this, [this] {
        // At least four classes show, at every scale
        m_classes->setMinimumHeight(scaledSize(QFontMetrics(programFontAtFullSize()).height() * 4));
        repaintSwatches();
    });

    showTranslated(this, [=, this] {
        styleHeading->setText(tr("Default view style"));
        m_defaultStyle->setItemText(0, tr("Flat colors"));
        m_defaultStyle->setItemText(1, tr("File classes"));
        flatHeading->setText(tr("Flat colors"));
        for (const auto& [label, text] : flatLabels)
            label->setText(tr(text));
        classesHeading->setText(tr("File classes"));
        add->setToolTip(tr("Add a class"));
        m_remove->setToolTip(tr("Delete the selected class"));
        descriptionLabel->setText(tr("Description"));
        extensionsLabel->setText(tr("Extensions"));
        colourLabel->setText(tr("Class color"));
    });
}

QPushButton* StylesSection::makeSwatch(const char* objectName)
{
    auto* swatch = new QPushButton;
    swatch->setObjectName(QLatin1String(objectName));
    connect(swatch, &QPushButton::clicked, this, [this, swatch] { chooseColour(swatch); });
    return swatch;
}

void StylesSection::chooseColour(QPushButton* swatch)
{
    const QColor chosen = QColorDialog::getColor(swatchColour(swatch), this);
    if (!chosen.isValid())
        return;
    paintSwatch(swatch, chosen);
    if (swatch == m_classColour)
        changeSelectedClass();
    colourChanged();
}

void StylesSection::showValues(const AppSettings& values)
{
    m_defaultStyle->setCurrentIndex(values.defaultViewStyle);
    for (const auto& [swatch, field] : std::as_const(m_flatSwatches))
        paintSwatch(swatch, values.*field);
    m_fileClasses = values.fileClasses;
    showClasses(m_fileClasses.isEmpty() ? -1 : 0);
}

void StylesSection::load()
{
    showValues(m_context.map);
}

void StylesSection::showDefaults()
{
    showValues(AppSettings());
    colourChanged();
}

void StylesSection::store()
{
    m_context.map.defaultViewStyle = m_defaultStyle->currentIndex();
    for (const auto& [swatch, field] : std::as_const(m_flatSwatches))
        m_context.map.*field = swatchColour(swatch);
    m_context.map.fileClasses = m_fileClasses;
}

bool StylesSection::hasChanges() const
{
    const AppSettings& saved = m_context.savedMap;
    if (m_defaultStyle->currentIndex() != saved.defaultViewStyle || !sameClasses(m_fileClasses, saved.fileClasses))
        return true;
    for (const auto& [swatch, field] : std::as_const(m_flatSwatches))
        if (swatchColour(swatch) != saved.*field)
            return true;
    return false;
}

void StylesSection::colourChanged()
{
    emit changed();
}

void StylesSection::showClasses(int select)
{
    m_showingClass = true;
    m_classes->clear();
    for (const FileClass& fileClass : std::as_const(m_fileClasses))
        m_classes->addItem(new QListWidgetItem(colourIcon(fileClass.colour), fileClass.description));
    m_showingClass = false;
    m_classes->setCurrentRow(select);
    showSelectedClass();
}

void StylesSection::showSelectedClass()
{
    if (m_showingClass)
        return;
    const int current = m_classes->currentRow();
    const bool any = current >= 0 && current < m_fileClasses.size();
    m_classDescription->setEnabled(any);
    m_classExtensions->setEnabled(any);
    m_classColour->setEnabled(any);
    m_remove->setEnabled(any);
    m_classDescription->setText(any ? m_fileClasses[current].description : QString());
    m_classExtensions->setText(any ? m_fileClasses[current].extensions.join(QLatin1Char(';')) : QString());
    paintSwatch(m_classColour, any ? m_fileClasses[current].colour : themeColour(ThemeColour::Base));
}

void StylesSection::changeSelectedClass()
{
    // The fields change the selected class at once, and its line in the list follows (14.5)
    const int current = m_classes->currentRow();
    if (current < 0 || current >= m_fileClasses.size())
        return;
    FileClass& fileClass = m_fileClasses[current];
    fileClass.description = m_classDescription->text();
    fileClass.extensions = splitExtensions(m_classExtensions->text());
    fileClass.colour = swatchColour(m_classColour);
    QListWidgetItem* item = m_classes->item(current);
    item->setText(fileClass.description);
    item->setIcon(colourIcon(fileClass.colour));
    colourChanged();
}

void StylesSection::repaintSwatches()
{
    for (const auto& [swatch, field] : std::as_const(m_flatSwatches))
        paintSwatch(swatch, swatchColour(swatch));
    const int current = m_classes->currentRow();
    const bool any = current >= 0 && current < m_fileClasses.size();
    paintSwatch(m_classColour, any ? m_fileClasses[current].colour : themeColour(ThemeColour::Base));
    for (int index = 0; index < m_classes->count() && index < m_fileClasses.size(); ++index)
        m_classes->item(index)->setIcon(colourIcon(m_fileClasses.at(index).colour));
    // The sign of deleting in the theme's danger colour
    QPalette danger = m_remove->palette();
    danger.setColor(QPalette::ButtonText, themeColour(ThemeColour::Danger));
    m_remove->setPalette(danger);
}

SettingsSection* createStylesSection(const SettingsContext& context)
{
    return new StylesSection(context);
}

} // namespace chrono_disk_map
