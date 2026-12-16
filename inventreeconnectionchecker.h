#pragma once

#include <QObject>
#include <QSettings>

class QNetworkAccessManager;
class QNetworkReply;

// Checks that the current InvenTree profile's server is reachable and that
// its API token is accepted (GET <server>/api/user/me/).
class InvenTreeConnectionChecker : public QObject
{
    Q_OBJECT
public:
    explicit InvenTreeConnectionChecker(QObject *parent = nullptr);

    void check();
    // runs the check with a local event loop; returns the result
    bool checkAndWait(QString *error = nullptr);
    bool isRunning() const { return m_reply != nullptr; }

signals:
    void finished(bool ok, const QString &error);

private:
    QNetworkAccessManager *m_manager = nullptr;
    QNetworkReply *m_reply = nullptr;
    QSettings m_settings;
};
