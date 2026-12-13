#include "ui/properties_dialog.h"
#include "ui/settings/program_scale.h"
#include "ui/settings/scaled_sizes.h"

#include "core/size_text.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QLocale>
#include <QMimeDatabase>
#include <QScreen>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// properties_dialog.cpp 1.0.42

// --- Version history ----------------------------------------------------
// v1.0.42: A dialog box with a fixed size (2.5): FixedDialog, 420 pixels wide at least
// v1.0.35: As high as its content: Qt's own size stopped at two thirds of the screen and squeezed it from 170% on
// v1.0.30: Every size at 100%, scaled with the UI scaling (application-requirements.md 10)
// v1.0.29: Every text through tr(); the number of items with its plural form
// v0.1.16: Initial release

namespace {

QString permissionText(QFile::Permissions permissions)
{
    const struct
    {
        QFile::Permission flag;
        char letter;
    } bits[] = {{QFile::ReadOwner, 'r'}, {QFile::WriteOwner, 'w'}, {QFile::ExeOwner, 'x'},
                {QFile::ReadGroup, 'r'}, {QFile::WriteGroup, 'w'}, {QFile::ExeGroup, 'x'},
                {QFile::ReadOther, 'r'}, {QFile::WriteOther, 'w'}, {QFile::ExeOther, 'x'}};
    QString text;
    for (const auto& bit : bits)
        text += (permissions & bit.flag) ? QLatin1Char(bit.letter) : QLatin1Char('-');
    return text;
}

QString bytesText(qint64 bytes)
{
    // "1.4MB (1,468,006 bytes)"
    return QCoreApplication::translate("PropertiesDialog", "%1 (%2 bytes)").arg(sizeText(bytes), QLocale().toString(bytes));
}

QString timeText(quint32 seconds)
{
    return QLocale().toString(QDateTime::fromSecsSinceEpoch(seconds), QLocale::LongFormat);
}

}

PropertiesDialog::PropertiesDialog(const FileTree& tree, NodeIndex node, QWidget* parent)
    : FixedDialog(parent)
{
    const Node& item = tree.node(node);
    const QString path = tree.path(node);
    const QFileInfo info(path);
    const QString name = node == tree.root() ? path : tree.name(node);
    setWindowTitle(tr("Properties - %1").arg(name));

    auto* form = new QFormLayout;
    // The label in the language in use; the field is known by the label's US English words, in every language
    auto add = [this, form](const char* label, const QString& value) {
        auto* text = new QLabel(value, this);
        text->setObjectName(QString::fromLatin1(label));
        text->setTextFormat(Qt::PlainText);  // a name such as "<b>x</b>" is shown as it is
        text->setTextInteractionFlags(Qt::TextSelectableByMouse);
        text->setWordWrap(true);
        form->addRow(tr(label), text);
    };
    add(QT_TR_NOOP("Name:"), name);
    add(QT_TR_NOOP("Place:"), info.absolutePath());
    QString kind;
    if (item.flags & NodeFlag::symbolicLink)
        kind = tr("Link to %1").arg(info.symLinkTarget());
    else
        kind = QMimeDatabase().mimeTypeForFile(path).comment();
    add(QT_TR_NOOP("Kind:"), kind);
    add(QT_TR_NOOP("Size:"), bytesText(item.size));
    add(QT_TR_NOOP("Size on disk:"), bytesText(item.diskSize));
    if (item.isFolder())
        add(QT_TR_NOOP("Contains:"), tr("%Ln item(s)", nullptr, static_cast<int>(item.itemCount)));
    if (info.exists() || info.isSymLink()) {
        add(QT_TR_NOOP("Owner:"), tr("%1 (group %2)").arg(info.owner(), info.group()));
        add(QT_TR_NOOP("Permissions:"), permissionText(info.permissions()));
    } else {
        add(QT_TR_NOOP("Owner:"), tr("(no longer on the disk)"));
    }
    add(QT_TR_NOOP("Created:"), timeText(item.createTime));
    add(QT_TR_NOOP("Modified:"), timeText(item.modifyTime));
    add(QT_TR_NOOP("Accessed:"), timeText(item.accessTime));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
    // A dialog box (application-requirements.md 2.5): its content is known in advance, so it has a fixed size, as
    // high as that content at its width, with only a close button, centred on the main window (FixedDialog)
}

QSize PropertiesDialog::sizeHint() const
{
    // At least 420 pixels wide at 100%; long paths and dates wrap at that width
    const QSize asked = FixedDialog::sizeHint();
    return {qMax(asked.width(), chrono_disk_map::scaledSize(420)), asked.height()};
}

QString PropertiesDialog::valueOf(const QString& label) const
{
    const auto* text = findChild<QLabel*>(label);
    return text ? text->text() : QString();
}
