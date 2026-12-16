#pragma once

#include "../abstractsupplier.h"
#include "soselectronicpart.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>

// SOS electronic customer REST API (https://api-customer.sos.sk/docs)
// Authentication: POST /auth/token/password with HTTP Basic client credentials
// and the customer login (username/password) in a JSON body; data endpoints
// expect "Authorization: Bearer <access_token>".
class SOSElectronic : public AbstractSupplier
{
    Q_OBJECT
public:
    explicit SOSElectronic(QObject *parent = nullptr);

    void loadSettings() override;
    void saveSettings() override;

    void retrivePart(const QString &partNumber) override;
    SupplierSettingsDialog *createSettingsDialog(InvenTree::CompanyApi *companyApi,
                                                 QWidget *parent) override;
    bool credentialsConfigured() const override;

    QString username() const;
    void setUsername(const QString &newUsername);
    QString password() const;
    void setPassword(const QString &newPassword);
    QString clientId() const;
    void setClientId(const QString &newClientId);
    QString clientSecret() const;
    void setClientSecret(const QString &newClientSecret);
    QString language() const;
    void setLanguage(const QString &newLanguage);

    static SOSElectronic *instance(QObject *parent = nullptr);

private slots:
    void networkReplyFinished();

private:
    enum class Stage {
        Idle,
        Token,
        ProductDetail,
        ProductSearch,
        Image
    };

    void requestToken();
    void requestProductDetail();
    void requestProductSearch();
    void requestImage(const QString &imageUrl);
    QNetworkRequest apiRequest(const QUrl &url, bool bearer) const;
    void handleProduct(const QJsonObject &product);
    void abortPending();
    QString apiErrorMessage(QNetworkReply *reply, const QByteArray &payload) const;

    static constexpr const char *KEY_USERNAME = "username";
    static constexpr const char *KEY_PASSWORD = "password";
    static constexpr const char *KEY_CLIENT_ID = "client_id";
    static constexpr const char *KEY_CLIENT_SECRET = "client_secret";
    static constexpr const char *KEY_LANGUAGE = "language";

    QNetworkReply *m_reply = nullptr;
    Stage m_stage = Stage::Idle;
    bool m_tokenRetried = false;
    QString m_partNumber;
    QString m_accessToken;
    SOSElectronicPart m_part;
    QString m_username, m_password, m_clientId, m_clientSecret, m_language;
    static SOSElectronic *m_instance;
};
