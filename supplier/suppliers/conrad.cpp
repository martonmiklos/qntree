#include "conrad.h"
#include "conradsettingsdialog.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>

namespace {
const QString API_BASE = QStringLiteral("https://api.conrad.com");
}

Conrad* Conrad::m_instance = nullptr;

Conrad::Conrad(QObject *parent)
    : AbstractSupplier("Conrad", "3f6c2a94-7d1e-4b85-a0c3-9e5b8d2f1a76", parent)
{
    loadSettings();
}

void Conrad::loadSettings()
{
    AbstractSupplier::loadSettings();

    m_settings.beginGroup(QStringLiteral("Suppliers"));
    m_settings.beginGroup(QStringLiteral("Conrad"));

    m_apiKey = m_settings.value(KEY_API_KEY).toString().trimmed();
    m_country = m_settings.value(KEY_COUNTRY, QStringLiteral("DE")).toString().trimmed();
    m_language = m_settings.value(KEY_LANGUAGE, QStringLiteral("en")).toString().trimmed();
    m_customerType = m_settings.value(KEY_CUSTOMER_TYPE, QStringLiteral("b2b")).toString().trimmed();

    m_settings.endGroup();
    m_settings.endGroup();
}

void Conrad::saveSettings()
{
    AbstractSupplier::saveSettings();

    m_settings.beginGroup(QStringLiteral("Suppliers"));
    m_settings.beginGroup(QStringLiteral("Conrad"));

    m_settings.setValue(KEY_API_KEY, m_apiKey);
    m_settings.setValue(KEY_COUNTRY, m_country);
    m_settings.setValue(KEY_LANGUAGE, m_language);
    m_settings.setValue(KEY_CUSTOMER_TYPE, m_customerType);

    m_settings.endGroup();
    m_settings.endGroup();
}

bool Conrad::looksLikeArticleNumber(const QString &partNumber)
{
    // Conrad article numbers are 6-7 digits, optionally with a variant suffix ("1234567 - 62")
    static const QRegularExpression re(QStringLiteral("^\\d{6,7}(\\s*-\\s*\\d{1,3})?$"));
    return re.match(partNumber).hasMatch();
}

void Conrad::retrivePart(const QString &partNumber)
{
    if (m_apiKey.isEmpty()) {
        emit error(tr("Conrad API key is missing. Open settings and set it first."));
        return;
    }

    abortPending();
    m_partNumber = partNumber.trimmed();
    m_part.setSupplierLinkBase(QStringLiteral("https://www.conrad.%1/p/").arg(m_country.toLower()));

    if (looksLikeArticleNumber(m_partNumber))
        requestProductInfo(m_partNumber);
    else
        requestSearch();
}

QUrl Conrad::apiUrl(const QString &path, const QUrlQuery &extraQuery) const
{
    QUrl url(API_BASE + path);
    QUrlQuery query(extraQuery);
    query.addQueryItem(QStringLiteral("apikey"), m_apiKey);
    url.setQuery(query);
    return url;
}

void Conrad::start(QNetworkReply *reply, Stage stage)
{
    m_reply = reply;
    m_stage = stage;
    connect(m_reply, &QNetworkReply::finished, this, &Conrad::networkReplyFinished);
}

void Conrad::requestSearch()
{
    const QString path = QStringLiteral("/search/1/v3/facetSearch/%1/%2/%3")
                             .arg(m_country.toLower(), m_language.toLower(), m_customerType.toLower());

    QJsonObject body;
    body.insert(QStringLiteral("query"), m_partNumber);
    body.insert(QStringLiteral("from"), 0);
    body.insert(QStringLiteral("size"), 25);
    body.insert(QStringLiteral("enabledFeatures"), QJsonArray{QStringLiteral("and_filters")});

    QNetworkRequest request(apiUrl(path));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    start(m_manager->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact)), Stage::Search);
}

void Conrad::requestProductInfo(const QString &productId)
{
    QString id = productId;
    id.remove(QRegularExpression(QStringLiteral("\\s")));
    m_part.m_sku = id;

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("productIDs"), id);
    query.addQueryItem(QStringLiteral("language"), m_language.toLower());

    QNetworkRequest request(apiUrl(QStringLiteral("/product/1/service/%1/product").arg(m_country.toUpper()),
                                   query));
    request.setRawHeader("Accept", "application/json");
    start(m_manager->get(request), Stage::ProductInfo);
}

void Conrad::requestPriceAvailability()
{
    QJsonObject article;
    article.insert(QStringLiteral("articleID"), m_part.sku());
    article.insert(QStringLiteral("calculatePrice"), true);
    article.insert(QStringLiteral("checkAvailability"), true);

    QJsonObject articleList;
    articleList.insert(QStringLiteral("#namespaces"), QJsonObject{
        {QStringLiteral("ns"),
         QStringLiteral("http://www.conrad.de/ccp/basit/service/article/priceandavailabilityservice/api")}});
    articleList.insert(QStringLiteral("articles"), QJsonArray{article});

    QJsonObject body;
    body.insert(QStringLiteral("ns:inputArticleItemList"), articleList);

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("forceStorePrice"), QStringLiteral("false"));
    query.addQueryItem(QStringLiteral("overrideCalculationSchema"),
                       m_customerType.compare(QStringLiteral("b2c"), Qt::CaseInsensitive) == 0
                           ? QStringLiteral("GROSS") : QStringLiteral("NET"));

    QNetworkRequest request(apiUrl(QStringLiteral("/price-availability/4/%1/facade").arg(m_country.toUpper()),
                                   query));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    start(m_manager->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact)),
          Stage::PriceAvailability);
}

void Conrad::requestImage()
{
    if (m_part.imageUrl().isEmpty()) {
        emit supplierPartRetrived(m_part);
        return;
    }

    QNetworkRequest request{QUrl(m_part.imageUrl())};
    request.setRawHeader("User-Agent",
                         "Mozilla/5.0 (X11; Linux x86_64; rv:140.0) Gecko/20100101 Firefox/140.0");
    start(m_manager->get(request), Stage::Image);
}

void Conrad::abortPending()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    m_stage = Stage::Idle;
}

void Conrad::networkReplyFinished()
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
    const QJsonObject root = QJsonDocument::fromJson(payload).object();

    switch (stage) {
    case Stage::Search: {
        if (reply->error() != QNetworkReply::NoError) {
            emit error(tr("Conrad product search failed: %1").arg(reply->errorString()));
            return;
        }
        const QString productId = ConradPart::productIdFromSearch(root, m_partNumber);
        if (productId.isEmpty())
            emit partNotFound();
        else
            requestProductInfo(productId);
        break;
    }
    case Stage::ProductInfo: {
        if (httpStatus == 404) {
            emit partNotFound();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit error(tr("Conrad product information request failed: %1").arg(reply->errorString()));
            return;
        }
        const QString sku = m_part.sku();
        if (!m_part.parseProductInfo(root, sku)) {
            emit partNotFound();
            return;
        }
        requestPriceAvailability();
        break;
    }
    case Stage::PriceAvailability:
        // pricing is optional: the part is still usable without it
        if (reply->error() == QNetworkReply::NoError)
            m_part.parsePriceAvailability(root);
        else
            qWarning() << "Conrad price & availability request failed:" << reply->errorString();
        requestImage();
        break;
    case Stage::Image:
        if (reply->error() == QNetworkReply::NoError)
            m_part.parseImageResponse(payload);
        emit supplierPartRetrived(m_part);
        break;
    case Stage::Idle:
        break;
    }
}

Conrad *Conrad::instance(QObject *parent)
{
    if (m_instance == nullptr)
        m_instance = new Conrad(parent);
    return m_instance;
}

QString Conrad::apiKey() const { return m_apiKey; }
void Conrad::setApiKey(const QString &newApiKey) { m_apiKey = newApiKey.trimmed(); }
QString Conrad::country() const { return m_country; }
void Conrad::setCountry(const QString &newCountry) { m_country = newCountry.trimmed(); }
QString Conrad::language() const { return m_language; }
void Conrad::setLanguage(const QString &newLanguage) { m_language = newLanguage.trimmed(); }
QString Conrad::customerType() const { return m_customerType; }
void Conrad::setCustomerType(const QString &newCustomerType) { m_customerType = newCustomerType.trimmed(); }

SupplierSettingsDialog *Conrad::createSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent)
{
    return new ConradSettingsDialog(companyApi, parent);
}

bool Conrad::credentialsConfigured() const
{
    return !m_apiKey.isEmpty();
}
