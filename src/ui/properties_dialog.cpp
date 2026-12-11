#include "ui/properties_dialog.h"

#include "core/size_text.h"

#include <QDateTime>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLocale>
#include <QMimeDatabase>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// properties_dialog.cpp 0.1.16

// --- Version history ----------------------------------------------------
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
    return sizeText(bytes) + QStringLiteral(" (") + QLocale().toString(bytes) + QStringLiteral(" bytes)");
}

QString timeText(quint32 seconds)
{
    return QLocale().toString(QDateTime::fromSecsSinceEpoch(seconds), QLocale::LongFormat);
}

}

PropertiesDialog::PropertiesDialog(const FileTree& tree, NodeIndex node, QWidget* parent)
    : QDialog(parent)
{
    const Node& item = tree.node(node);
    const QString path = tree.path(node);
    const QFileInfo info(path);
    const QString name = node == tree.root() ? path : tree.name(node);
    setWindowTitle(QStringLiteral("Properties - ") + name);

    auto* form = new QFormLayout;
    auto add = [this, form](const QString& label, const QString& value) {
        auto* text = new QLabel(value, this);
        text->setObjectName(label);
        text->setTextFormat(Qt::PlainText);  // a name such as "<b>x</b>" is shown as it is
        text->setTextInteractionFlags(Qt::TextSelectableByMouse);
        text->setWordWrap(true);
        form->addRow(label, text);
    };
    add(QStringLiteral("Name:"), name);
    add(QStringLiteral("Place:"), info.absolutePath());
    QString kind;
    if (item.flags & NodeFlag::symbolicLink)
        kind = QStringLiteral("Link to ") + info.symLinkTarget();
    else
        kind = QMimeDatabase().mimeTypeForFile(path).comment();
    add(QStringLiteral("Kind:"), kind);
    add(QStringLiteral("Size:"), bytesText(item.size));
    add(QStringLiteral("Size on disk:"), bytesText(item.diskSize));
    if (item.isFolder())
        add(QStringLiteral("Contains:"), QStringLiteral("%1 items").arg(QLocale().toString(item.itemCount)));
    if (info.exists() || info.isSymLink()) {
        add(QStringLiteral("Owner:"), info.owner() + QStringLiteral(" (group ") + info.group() + QLatin1Char(')'));
        add(QStringLiteral("Permissions:"), permissionText(info.permissions()));
    } else {
        add(QStringLiteral("Owner:"), QStringLiteral("(no longer on the disk)"));
    }
    add(QStringLiteral("Created:"), timeText(item.createTime));
    add(QStringLiteral("Modified:"), timeText(item.modifyTime));
    add(QStringLiteral("Accessed:"), timeText(item.accessTime));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
    setMinimumWidth(420);
}

QString PropertiesDialog::valueOf(const QString& label) const
{
    const auto* text = findChild<QLabel*>(label);
    return text ? text->text() : QString();
}
