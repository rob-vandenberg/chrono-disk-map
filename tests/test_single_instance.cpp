#include "app/single_instance.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTest>
#include <QUuid>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>

// --- Version ------------------------------------------------------------
// test_single_instance.cpp 1.0.44

// --- Version history ----------------------------------------------------
// v1.0.44: Initial release (application-requirements.md section 17)

class TestSingleInstance : public QObject
{
    Q_OBJECT

private slots:
    void a_second_start_brings_the_first_to_the_front()
    {
        // A name of its own, so a copy of the program that runs on this machine is never reached
        const QString name = QStringLiteral("test-single-instance-") + QUuid::createUuid().toString(QUuid::Id128);
        SingleInstance first(name);
        QVERIFY(!first.handOverToRunning());
        QSignalSpy asked(&first, &SingleInstance::showRequested);
        SingleInstance second(name);
        QVERIFY(second.handOverToRunning());
        QVERIFY(asked.wait(2000));
    }

    void what_a_crashed_copy_left_behind_does_not_stop_the_next_start()
    {
        const QString name = QStringLiteral("test-single-instance-") + QUuid::createUuid().toString(QUuid::Id128);
        // A socket file that nobody answers, as a copy that crashed leaves it in the temporary folder
        const QByteArray path =
            QFile::encodeName(QDir::tempPath() + QLatin1Char('/') + name + QLatin1Char('-') + QString::number(geteuid()));
        const int left = ::socket(AF_UNIX, SOCK_STREAM, 0);
        sockaddr_un address{};
        address.sun_family = AF_UNIX;
        std::memcpy(address.sun_path, path.constData(), std::min<size_t>(path.size(), sizeof(address.sun_path) - 1));
        QCOMPARE(::bind(left, reinterpret_cast<sockaddr*>(&address), sizeof(address)), 0);
        ::close(left);
        QVERIFY(QFile::exists(QFile::decodeName(path)));
        SingleInstance next(name);
        QVERIFY(!next.handOverToRunning());
        QSignalSpy asked(&next, &SingleInstance::showRequested);
        SingleInstance later(name);
        QVERIFY(later.handOverToRunning());
        QVERIFY(asked.wait(2000));
    }
};

QTEST_GUILESS_MAIN(TestSingleInstance)
#include "test_single_instance.moc"
