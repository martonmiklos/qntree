#pragma once

#include "supplier/supplierpart.h"

class QJsonObject;
class QJsonArray;

class ConradPart : public SupplierPart
{
    friend class Conrad;
public:
    ConradPart() = default;

    // Product information service response (one product)
    bool parseProductInfo(const QJsonObject &root, const QString &productId);
    // Price & availability response
    void parsePriceAvailability(const QJsonObject &root);
    void parseImageResponse(const QByteArray &imageData);

    // picks the best matching product ID from a search response, empty if none
    static QString productIdFromSearch(const QJsonObject &root, const QString &partNumber);

    QString imageUrl() const { return m_imageUrl; }
    void setSupplierLinkBase(const QString &base) { m_linkBase = base; }

private:
    void clear();
    QString m_imageUrl;
    QString m_linkBase;
};
