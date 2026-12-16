#pragma once

#include "supplier/supplierpart.h"

class QJsonObject;

class MouserPart : public SupplierPart
{
    friend class Mouser;
public:
    MouserPart() = default;
    void parseFromSearchResult(const QJsonObject &partJson);
    // returns false when the data is not a valid image
    bool parseImageResponse(const QByteArray &imageData);
};
