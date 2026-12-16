#include "soselectronic.h"
#include "soselectronicsettingsdialog.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrlQuery>

namespace {
const QString API_BASE = QStringLiteral("https://api-customer.sos.sk");
constexpr int SEARCH_LIMIT = 25;
}

SOSElectronic* SOSElectronic::m_instance = nullptr;

SOSElectronic::SOSElectronic(QObject *parent)
    : AbstractSupplier("SOS electronic", "8d3b1f0e-5a7c-4e29-9c61-2f4a7b9e0d53", parent)
{
    loadSettings();
}

void SOSElectronic::loadSettings()
{
    AbstractSupplier::loadSettings();

    m_settings.beginGroup(QStringLiteral("Suppliers"));
    m_settings.beginGroup(QStringLiteral("SOSElectronic"));

    m_username = m_settings.value(KEY_USERNAME).toString();
    m_password = m_settings.value(KEY_PASSWORD).toString();
    m_clientId = m_settings.value(KEY_CLIENT_ID).toString();
    m_clientSecret = m_settings.value(KEY_CLIENT_SECRET).toString();
    m_language = m_settings.value(KEY_LANGUAGE, QStringLiteral("en")).toString();

    m_settings.endGroup();
    m_settings.endGroup();

    // credentials may have changed: force a new login on the next request
    m_accessToken.clear();
}

void SOSElectronic::saveSettings()
{
    AbstractSupplier::saveSettings();

    m_settings.beginGroup(QStringLiteral("Suppliers"));
    m_settings.beginGroup(QStringLiteral("SOSElectronic"));

    m_settings.setValue(KEY_USERNAME, m_username);
    m_settings.setValue(KEY_PASSWORD, m_password);
    m_settings.setValue(KEY_CLIENT_ID, m_clientId);
    m_settings.setValue(KEY_CLIENT_SECRET, m_clientSecret);
    m_settings.setValue(KEY_LANGUAGE, m_language);

    m_settings.endGroup();
    m_settings.endGroup();

    m_accessToken.clear();
}

void SOSElectronic::retrivePart(const QString &partNumber)
{
    if (m_username.isEmpty() || m_password.isEmpty() || m_clientId.isEmpty()) {
        emit error(tr("SOS electronic credentials are missing. Open settings and set them first."));
        return;
    }

    abortPending();
    m_partNumber = partNumber.trimmed();
    m_tokenRetried = false;

    if (m_accessToken.isEmpty())
        requestToken();
    else
        requestProductDetail();
}

QNetworkRequest SOSElectronic::apiRequest(const QUrl &url, bool bearer) const
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    if (!m_language.isEmpty())
        request.setRawHeader("Accept-Language", m_language.toUtf8());

    if (bearer) {
        request.setRawHeader("Authorization", "Bearer " + m_accessToken.toUtf8());
    } else {
        const QByteArray clientCredentials = (m_clientId + ':' + m_clientSecret).toUtf8();
        request.setRawHeader("Authorization", "Basic " + clientCredentials.toBase64());
    }
    return request;
}

void SOSElectronic::requestToken()
{
    QJsonObject body;
    body.insert(QStringLiteral("username"), m_username);
    body.insert(QStringLiteral("password"), m_password);

    m_stage = Stage::Token;
    m_reply = m_manager->post(apiRequest(QUrl(API_BASE + QStringLiteral("/auth/token/password")), false),
                              QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(m_reply, &QNetworkReply::finished, this, &SOSElectronic::networkReplyFinished);
}

void SOSElectronic::requestProductDetail()
{
    const QString ordernr = QString::fromUtf8(QUrl::toPercentEncoding(m_partNumber));
    m_stage = Stage::ProductDetail;
    m_reply = m_manager->get(apiRequest(QUrl(API_BASE + QStringLiteral("/products/") + ordernr), true));
    connect(m_reply, &QNetworkReply::finished, this, &SOSElectronic::networkReplyFinished);
}

void SOSElectronic::requestProductSearch()
{
    // the search endpoint requires at least 3 characters
    if (m_partNumber.length() < 3) {
        emit partNotFound();
        return;
    }

    QUrl url(API_BASE + QStringLiteral("/products"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("query"), m_partNumber);
    query.addQueryItem(QStringLiteral("limit"), QString::number(SEARCH_LIMIT));
    query.addQueryItem(QStringLiteral("offset"), QStringLiteral("0"));
    url.setQuery(query);

    m_stage = Stage::ProductSearch;
    m_reply = m_manager->get(apiRequest(url, true));
    connect(m_reply, &QNetworkReply::finished, this, &SOSElectronic::networkReplyFinished);
}

void SOSElectronic::requestImage(const QString &imageUrl)
{
    QNetworkRequest request{QUrl(imageUrl)};
    request.setRawHeader("User-Agent",
                         "Mozilla/5.0 (X11; Linux x86_64; rv:140.0) Gecko/20100101 Firefox/140.0");
    m_stage = Stage::Image;
    m_reply = m_manager->get(request);
    connect(m_reply, &QNetworkReply::finished, this, &SOSElectronic::networkReplyFinished);
}

void SOSElectronic::abortPending()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    m_stage = Stage::Idle;
}

QString SOSElectronic::apiErrorMessage(QNetworkReply *reply, const QByteArray &payload) const
{
    // error bodies look like {"error": {"code": "...", "message": "..."}} or {"code": ..., "message": ...}
    const QJsonObject root = QJsonDocument::fromJson(payload).object();
    QJsonObject errorObj = root.value(QStringLiteral("error")).toObject();
    if (errorObj.isEmpty())
        errorObj = root;

    const QString message = errorObj.value(QStringLiteral("message")).toString();
    const QString code = errorObj.value(QStringLiteral("code")).toVariant().toString();
    if (!message.isEmpty())
        return code.isEmpty() ? message : QStringLiteral("%1 (%2)").arg(message, code);
    return reply->errorString();
}

void SOSElectronic::networkReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply || reply != m_reply)
        return;

    m_reply = nullptr;
    reply->deleteLater();

    const Stage stage = m_stage;
    m_stage = Stage::Idle;

    const QByteArray payload = reply->readAll();
    const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    if (stage == Stage::Image) {
        if (reply->error() == QNetworkReply::NoError)
            m_part.parseImageResponse(payload);
        emit supplierPartRetrived(m_part);
        return;
    }

    if (stage == Stage::Token) {
        if (reply->error() != QNetworkReply::NoError) {
            emit error(tr("SOS electronic login failed: %1").arg(apiErrorMessage(reply, payload)));
            return;
        }
        m_accessToken = QJsonDocument::fromJson(payload).object()
                            .value(QStringLiteral("access_token")).toString();
        if (m_accessToken.isEmpty()) {
            emit error(tr("SOS electronic login failed: no access token in the response."));
            return;
        }
        requestProductDetail();
        return;
    }

    // product requests: an expired token is answered with 401, log in again once
    if (httpStatus == 401 && !m_tokenRetried) {
        m_tokenRetried = true;
        m_accessToken.clear();
        requestToken();
        return;
    }

    if (stage == Stage::ProductDetail) {
        if (httpStatus == 404) {
            // not an SOS order number, try it as a manufacturer part number
            requestProductSearch();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit error(apiErrorMessage(reply, payload));
            return;
        }

        QJsonObject product = QJsonDocument::fromJson(payload).object();
        if (product.contains(QStringLiteral("product")))
            product = product.value(QStringLiteral("product")).toObject();
        handleProduct(product);
        return;
    }

    if (stage == Stage::ProductSearch) {
        if (httpStatus == 404) {
            emit partNotFound();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit error(apiErrorMessage(reply, payload));
            return;
        }

        const QJsonArray products = QJsonDocument::fromJson(payload).object()
                                        .value(QStringLiteral("products")).toArray();
        if (products.isEmpty()) {
            emit partNotFound();
            return;
        }

        // prefer an exact match on the order number or the part name (MPN)
        QJsonObject best = products.first().toObject();
        for (const auto &productValue : products) {
            const QJsonObject product = productValue.toObject();
            const QString ordernr = product.value(QStringLiteral("ordernr")).toVariant().toString();
            const QString name = product.value(QStringLiteral("name")).toString();
            if (ordernr.compare(m_partNumber, Qt::CaseInsensitive) == 0
                || name.compare(m_partNumber, Qt::CaseInsensitive) == 0) {
                best = product;
                break;
            }
        }
        handleProduct(best);
    }
}

void SOSElectronic::handleProduct(const QJsonObject &product)
{
    if (product.isEmpty()) {
        emit partNotFound();
        return;
    }

    m_part.parseFromProductJson(product);
    if (m_part.imageUrl().isEmpty())
        emit supplierPartRetrived(m_part);
    else
        requestImage(m_part.imageUrl());
}

SOSElectronic *SOSElectronic::instance(QObject *parent)
{
    if (m_instance == nullptr)
        m_instance = new SOSElectronic(parent);
    return m_instance;
}

QString SOSElectronic::username() const { return m_username; }
void SOSElectronic::setUsername(const QString &newUsername) { m_username = newUsername; }
QString SOSElectronic::password() const { return m_password; }
void SOSElectronic::setPassword(const QString &newPassword) { m_password = newPassword; }
QString SOSElectronic::clientId() const { return m_clientId; }
void SOSElectronic::setClientId(const QString &newClientId) { m_clientId = newClientId; }
QString SOSElectronic::clientSecret() const { return m_clientSecret; }
void SOSElectronic::setClientSecret(const QString &newClientSecret) { m_clientSecret = newClientSecret; }
QString SOSElectronic::language() const { return m_language; }
void SOSElectronic::setLanguage(const QString &newLanguage) { m_language = newLanguage; }

SupplierSettingsDialog *SOSElectronic::createSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent)
{
    return new SOSElectronicSettingsDialog(companyApi, parent);
}

bool SOSElectronic::credentialsConfigured() const
{
    return !m_username.isEmpty() && !m_password.isEmpty() && !m_clientId.isEmpty();
}
