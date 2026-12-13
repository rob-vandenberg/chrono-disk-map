#pragma once

#include <QObject>
#include <QString>

// --- Version ------------------------------------------------------------
// single_instance.h 1.0.44

// --- Version history ----------------------------------------------------
// v1.0.44: Initial release (application-requirements.md section 17)

class QLocalServer;

// One running copy of the program per user (application-requirements.md section 17): a start finds the running copy
// by a local socket named after the user, asks it to come to the front, and closes itself. Root has a name of its own,
// so the root entry (REQUIREMENTS.md R-24) runs beside the person's own copy.
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    // `name` tells the programs apart; the user's number is added to it
    explicit SingleInstance(const QString& name, QObject* parent = nullptr);

    // True when another copy is running: it was asked to come to the front. False: this copy is the first, and from
    // now on it hears later starts (showRequested).
    bool handOverToRunning();

signals:
    // A later start asked this copy to come to the front
    void showRequested();

private:
    bool askRunningToShow() const;

    QString m_name;
    QLocalServer* m_server = nullptr;
};
