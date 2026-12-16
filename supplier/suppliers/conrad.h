#pragma once

#include "../abstractsupplier.h"
#include "conradpart.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>

// Conrad Electronic API (https://developer.conrad.com), authenticated with an
// API key passed as the "apikey" query parameter. A part is retrieved in up to
// four steps: product search (only when the input is not a Conrad article
// number), product information, price & availability, image.
class Conrad : public AbstractSupplier
{
    Q_OBJECT
public:
    explicit Conrad(QObject *parent = nullptr);

    void loadSettings() override;
    void saveSettings() override;

    void retrivePart(const QString &partNumber) override;
    SupplierSettingsDialog *createSettingsDialog(InvenTree::CompanyApi *companyApi,
                                                 QWidget *parent) override;
    bool credentialsConfigured() const override;

    QString apiKey() const;
    void setApiKey(const QString &newApiKey);
    QString country() const;
    void setCountry(const QString &newCountry);
    QString language() const;
    void setLanguage(const QString &newLanguage);
    QString customerType() const;
    void setCustomerType(const QString &newCustomerType);

    static Conrad *instance(QObject *parent = nullptr);

private slots:
    void networkReplyFinished();

private:
    enum class Stage {
        Idle,
        Search,
        ProductInfo,
        PriceAvailability,
        Image
    };

    static bool looksLikeArticleNumber(const QString &partNumber);
    void requestSearch();
    void requestProductInfo(const QString &productId);
    void requestPriceAvailability();
    void requestImage();
    QUrl apiUrl(const QString &path, const QUrlQuery &extraQuery = QUrlQuery()) const;
    void abortPending();
    void start(QNetworkReply *reply, Stage stage);

    static constexpr const char *KEY_COUNTRY = "country";
    static constexpr const char *KEY_LANGUAGE = "language";
    static constexpr const char *KEY_CUSTOMER_TYPE = "customer_type";

    QNetworkReply *m_reply = nullptr;
    Stage m_stage = Stage::Idle;
    QString m_partNumber;
    ConradPart m_part;
    QString m_apiKey, m_country, m_language, m_customerType;
    static Conrad *m_instance;
};
