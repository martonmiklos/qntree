#include "inventreeconnectionchecker.h"

#include "inventreeprofilemanager.h"
#include "inventreesettingsdialog.h"

#include <QEventLoop>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace {
constexpr int TIMEOUT_MS = 10000;
}

InvenTreeConnectionChecker::InvenTreeConnectionChecker(QObject *parent)
    : QObject(parent),
    m_manager(new QNetworkAccessManager(this))
{
}

void InvenTreeConnectionChecker::check()
{
    if (m_reply)
        return;

    m_settings.sync();
    m_settings.beginGroup(QStringLiteral("InvenTreeProfiles"));
    m_settings.beginGroup(InvenTreeProfileManager::currentInstanceUuid());
    const QString server = m_settings.value(InventreeSettingsDialog::KEY_SERVER).toString().trimmed();
    const QString token = m_settings.value(InventreeSettingsDialog::KEY_TOKEN).toString().trimmed();
    m_settings.endGroup();
    m_settings.endGroup();

    QUrl url(server);
    if (server.isEmpty() || !url.isValid() || url.scheme().isEmpty() || url.host().isEmpty()) {
        emit finished(false, tr("The InvenTree server URL is not set or invalid."));
        return;
    }
    if (token.isEmpty()) {
        emit finished(false, tr("The InvenTree API token is not set."));
        return;
    }

    QString path = url.path();
    if (!path.endsWith('/'))
        path.append('/');
    path.append(QStringLiteral("api/user/me/"));
    url.setPath(path);
    url.setQuery(QString());
    url.setFragment(QString());

    QNetworkRequest request(url);
    request.setRawHeader("Authorization", "Token " + token.toUtf8());
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(TIMEOUT_MS);

    m_reply = m_manager->get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->deleteLater();

        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() == QNetworkReply::NoError && status >= 200 && status < 300) {
            emit finished(true, QString());
        } else if (status == 401 || status == 403) {
            emit finished(false, tr("The InvenTree server rejected the API token (HTTP %1).").arg(status));
        } else if (status) {
            emit finished(false, tr("HTTP %1: %2").arg(status).arg(reply->errorString()));
        } else {
            emit finished(false, reply->errorString());
        }
    });
}

bool InvenTreeConnectionChecker::checkAndWait(QString *error)
{
    bool result = false;
    QString errorString;
    QEventLoop loop;
    const auto connection = connect(this, &InvenTreeConnectionChecker::finished, &loop,
                                    [&](bool ok, const QString &err) {
        result = ok;
        errorString = err;
        loop.quit();
    });

    check();
    if (m_reply)
        loop.exec(QEventLoop::ExcludeUserInputEvents);
    disconnect(connection);

    if (error)
        *error = errorString;
    return result;
}
