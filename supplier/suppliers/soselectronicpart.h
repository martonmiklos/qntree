#pragma once

#include "supplier/supplierpart.h"

class QJsonObject;

class SOSElectronicPart : public SupplierPart
{
    friend class SOSElectronic;
public:
    SOSElectronicPart() = default;
    void parseFromProductJson(const QJsonObject &productJson);
    void parseImageResponse(const QByteArray &imageData);
    QString imageUrl() const { return m_imageUrl; }

private:
    QString m_imageUrl;
};
