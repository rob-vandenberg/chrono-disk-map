#include "ui/file_clipboard.h"

#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QUrl>

// --- Version ------------------------------------------------------------
// file_clipboard.cpp 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

QMimeData* fileMimeData(const QString& path, bool cut)
{
    auto* data = new QMimeData;
    const QUrl address = QUrl::fromLocalFile(path);
    data->setUrls({address});
    data->setText(path);
    data->setData(QStringLiteral("application/x-kde-cutselection"), cut ? "1" : "0");
    data->setData(QStringLiteral("x-special/gnome-copied-files"),
                  (cut ? QByteArray("cut\n") : QByteArray("copy\n")) + address.toEncoded());
    return data;
}

void copyFileToClipboard(const QString& path, bool cut)
{
    QApplication::clipboard()->setMimeData(fileMimeData(path, cut));
}
