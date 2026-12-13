#include "app/single_instance.h"

#include <QLocalServer>
#include <QLocalSocket>

#include <unistd.h>

// --- Version ------------------------------------------------------------
// single_instance.cpp 1.0.44

// --- Version history ----------------------------------------------------
// v1.0.44: Initial release (application-requirements.md section 17)

namespace {

constexpr int answerTime = 1000;  // milliseconds a running copy takes to answer, at most
const QByteArray showMessage = QByteArrayLiteral("show\n");

} // namespace

SingleInstance::SingleInstance(const QString& name, QObject* parent)
    : QObject(parent)
    , m_name(name + QLatin1Char('-') + QString::number(geteuid()))
{
}

bool SingleInstance::askRunningToShow() const
{
    QLocalSocket socket;
    socket.connectToServer(m_name);
    if (!socket.waitForConnected(answerTime))
        return false;
    socket.write(showMessage);
    socket.waitForBytesWritten(answerTime);
    socket.disconnectFromServer();
    return true;
}

bool SingleInstance::handOverToRunning()
{
    if (askRunningToShow())
        return true;
    m_server = new QLocalServer(this);
    // Only this user reaches it
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    if (!m_server->listen(m_name)) {
        // Another copy started at the same moment and is listening now
        if (askRunningToShow())
            return true;
        // What a copy that crashed left behind: nobody answers it, so it is taken away
        QLocalServer::removeServer(m_name);
        m_server->listen(m_name);
    }
    connect(m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket* socket = m_server->nextPendingConnection()) {
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
                if (socket->readAll().contains(showMessage.trimmed()))
                    emit showRequested();
            });
        }
    });
    return false;
}
