#include "settings/settings_section.h"

#include "settings/drawn_column.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "settings/theme.h"

#include <QAbstractButton>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QPainter>
#include <QPen>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QScrollBar>
#include <QStyle>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// settings_section.cpp 1.0.38

// --- Version history ----------------------------------------------------
// v1.0.38: The gaps of a page run between what is drawn, not between the widgets' boxes (DrawnColumn,
//          application-requirements.md section 4 item 3)
// v1.0.31: Adapted from Chrono IP Scanner 1.5.131: the sections of Chrono Disk Map, its map settings shown at once
// v1.5.131: Each heading starts a group: the heading in the normal font, a frame with the rows under it (changelist CO)
// v1.2.96: watchFields: changed() on every change of a field
// v1.1.64: No left margin either: the window keeps 18 pixels between the sidebar and the section
// v1.0.58: No right margin of its own: the window's margin ends the section
// v1.0.51: hasChanges, for Esc
// v1.0.41: The first row on the top line of the list of sections, the last on its bottom line
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_disk_map {

namespace {

constexpr int frameRounding = 4;
constexpr int insideFrame = 12;
constexpr int betweenControls = 6;
constexpr int headingToFrame = 6;
constexpr int betweenGroups = 18;
constexpr int outline = 1;  // the frame's line, 1 pixel at every scale

// The frame of a group: a 1 pixel outline in the palette's frame colour with rounded corners, the window's own
// background inside (application-requirements.md, section 4 item 2).
class GroupFrame : public QFrame
{
public:
    GroupFrame()
    {
        // From the outline to what the controls draw, on all four sides (gap C), between controls under one another
        // (gap D)
        auto* inside = new DrawnColumn;
        setLayout(inside);
        inside->setBetweenRows(betweenControls);
        whenScaled(inside, [inside] {
            const int margin = outline + scaledSize(insideFrame);
            inside->setContentsMargins(margin, margin, margin, margin);
        });
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(themeColour(ThemeColour::Frame), 1));
        painter.setBrush(Qt::NoBrush);
        // A 1 pixel line through the middle of whole pixels, at every scale (section 10.8, trap 14).
        const qreal rounding = scaledSize(frameRounding);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), rounding, rounding);
    }
};

} // namespace

SettingsSection::SettingsSection(QWidget* parent)
    : QWidget(parent)
{
    auto* outer = new QVBoxLayout(this);
    // The first row on the top line of the list of sections, the last on its bottom line (the owner, 1 December
    // 2026): no margin of its own on any side; the window keeps the room around it (APPLICATION-REQUIREMENTS.md,
    // section 2.5).
    outer->setContentsMargins(0, 0, 0, 0);
    auto* page = new DrawnColumn;
    // The first heading stands on the top line of the list of sections, by its box
    page->setFirstByBox(true);
    m_page = page;
    m_rows = m_page;
    outer->addLayout(m_page);
    outer->addStretch(1);
}

QLabel* SettingsSection::addHeading(const QString& text)
{
    // Every group is a heading in the program's normal font, with its frame under it (application-requirements.md,
    // section 4): the rows that follow go inside the frame.
    // A page of groups has only the gaps of the spacing standard between what they draw: from the bottom of a frame
    // to the next heading (gap B), from a heading's text to the top of its frame (gap A).
    auto* page = static_cast<DrawnColumn*>(m_page);
    ++m_groups;
    auto* heading = new QLabel(text);
    m_page->addWidget(heading);
    page->setGapAbove(m_page->count() - 1, betweenGroups);
    auto* frame = new GroupFrame;
    m_page->addWidget(frame);
    page->setGapAbove(m_page->count() - 1, headingToFrame);
    m_rows = static_cast<QVBoxLayout*>(frame->layout());
    return heading;
}

void SettingsSection::measureDrawing()
{
    for (QLayout* layout : findChildren<QLayout*>())
        if (auto* column = dynamic_cast<DrawnColumn*>(layout))
            column->measureNow();
}

void SettingsSection::fillHeight()
{
    auto* outer = static_cast<QVBoxLayout*>(layout());
    outer->setStretch(0, 1);
    outer->setStretch(1, 0);
}

void SettingsSection::addSeparator()
{
    // A group ends here: the next heading starts the next one, with its own room above it.
    if (m_rows != m_page) {
        m_rows = m_page;
        return;
    }
    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    addScaledSpacing(m_rows, QFontMetrics(programFontAtFullSize()).height() / 2);
    m_rows->addWidget(line);
    addScaledSpacing(m_rows, QFontMetrics(programFontAtFullSize()).height() / 2);
}

void SettingsSection::addIndented(QWidget* widget)
{
    auto* row = new QHBoxLayout;
    addScaledSpacing(row, QFontMetrics(programFontAtFullSize()).height() * 3 / 2);
    row->addWidget(widget);
    m_rows->addLayout(row);
}

QHash<const QWidget*, QVariant> SettingsSection::fieldValues() const
{
    QHash<const QWidget*, QVariant> values;
    for (const QLineEdit* field : findChildren<QLineEdit*>()) {
        values.insert(field, field->text());
    }
    for (const QAbstractButton* button : findChildren<QAbstractButton*>()) {
        if (button->isCheckable()) {
            values.insert(button, button->isChecked());
        }
    }
    for (const QComboBox* box : findChildren<QComboBox*>()) {
        values.insert(box, box->currentIndex());
    }
    // Sliders and spin boxes; a scroll bar only shows where the view stands.
    for (const QAbstractSlider* slider : findChildren<QAbstractSlider*>()) {
        if (qobject_cast<const QScrollBar*>(slider) == nullptr) {
            values.insert(slider, slider->value());
        }
    }
    for (const QAbstractSpinBox* box : findChildren<QAbstractSpinBox*>()) {
        values.insert(box, box->text());
    }
    return values;
}

void SettingsSection::watchFields()
{
    // The same fields fieldValues() compares.
    for (QLineEdit* field : findChildren<QLineEdit*>()) {
        connect(field, &QLineEdit::textChanged, this, &SettingsSection::changed);
    }
    for (QAbstractButton* button : findChildren<QAbstractButton*>()) {
        if (button->isCheckable()) {
            connect(button, &QAbstractButton::toggled, this, &SettingsSection::changed);
        }
    }
    for (QComboBox* box : findChildren<QComboBox*>()) {
        connect(box, &QComboBox::currentIndexChanged, this, &SettingsSection::changed);
    }
    for (QAbstractSlider* slider : findChildren<QAbstractSlider*>()) {
        if (qobject_cast<QScrollBar*>(slider) == nullptr) {
            connect(slider, &QAbstractSlider::valueChanged, this, &SettingsSection::changed);
        }
    }
    // A spin box's text is a line edit of its own, watched above.
}

void SettingsSection::rememberFields()
{
    m_loaded = fieldValues();
}

bool SettingsSection::hasChanges() const
{
    return fieldValues() != m_loaded;
}

} // namespace chrono_disk_map
