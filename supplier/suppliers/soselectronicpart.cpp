#include "soselectronicpart.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>

namespace {

QString absoluteUrl(QString url)
{
    url = url.trimmed();
    if (url.startsWith(QStringLiteral("//")))
        url.prepend(QStringLiteral("https:"));
    else if (url.startsWith('/'))
        url.prepend(QStringLiteral("https://www.soselectronic.com"));
    return url;
}

// The API returns numbers, but be tolerant of numeric strings ("1,23")
qreal toNumber(const QJsonValue &value)
{
    if (value.isDouble())
        return value.toDouble();
    QString str = value.toVariant().toString().trimmed();
    str.replace(',', '.');
    return str.toDouble();
}

}

void SOSElectronicPart::parseFromProductJson(const QJsonObject &productJson)
{
    reset();
    m_properties.clear();
    m_priceRanges.clear();
    m_image = QImage();
    m_imageUrl.clear();

    m_sku = productJson.value(QStringLiteral("ordernr")).toVariant().toString().trimmed();
    m_name = productJson.value(QStringLiteral("name")).toString().trimmed();
    m_mpn = m_name;
    m_description = productJson.value(QStringLiteral("descr")).toString().trimmed();
    m_unit = productJson.value(QStringLiteral("unit")).toString().trimmed();
    m_manufacturerName = productJson.value(QStringLiteral("brand")).toObject()
                             .value(QStringLiteral("name")).toString().trimmed();

    const QJsonObject category = productJson.value(QStringLiteral("category")).toObject();
    m_categoryName = category.value(QStringLiteral("name")).toString().trimmed();
    m_categoryId = category.value(QStringLiteral("id")).toVariant().toString().trimmed();
    if (m_categoryId.isEmpty())
        m_categoryId = m_categoryName;

    m_supplierLink = absoluteUrl(productJson.value(QStringLiteral("url")).toString());
    m_imageUrl = absoluteUrl(productJson.value(QStringLiteral("picture")).toObject()
                                 .value(QStringLiteral("url")).toString());

    const QString datasheetUrl = absoluteUrl(productJson.value(QStringLiteral("document")).toObject()
                                                 .value(QStringLiteral("url")).toString());
    if (!datasheetUrl.isEmpty()) {
        SupplierAttachment datasheet;
        datasheet.url = QUrl(datasheetUrl);
        datasheet.comment = QObject::tr("Datasheet");
        datasheet.upload = true;
        m_attachments.append(datasheet);
    }

    const QJsonArray parameters = productJson.value(QStringLiteral("parameters")).toArray();
    for (const auto &parameterValue : parameters) {
        const QJsonObject parameter = parameterValue.toObject();
        const QString name = parameter.value(QStringLiteral("name")).toString().trimmed();
        const QString value = parameter.value(QStringLiteral("value")).toVariant().toString().trimmed();
        const QString unit = parameter.value(QStringLiteral("unit")).toString().trimmed();
        if (!name.isEmpty() && !value.isEmpty())
            m_properties.append(SupplierPartProperty(name, value, unit));
    }

    const QJsonArray pricelist = productJson.value(QStringLiteral("pricelist")).toArray();
    for (const auto &priceValue : pricelist) {
        const QJsonObject priceObj = priceValue.toObject();
        const QJsonObject unitPrice = priceObj.value(QStringLiteral("unit_price")).toObject();

        SupplierPartPricingRange range;
        range.qtyMin = toNumber(priceObj.value(QStringLiteral("quantity")));
        range.currency = unitPrice.value(QStringLiteral("currency")).toString();
        range.price = toNumber(unitPrice.value(QStringLiteral("amount")));
        range.isGross = false;
        m_priceRanges.append(range);
    }

    const QJsonObject availability = productJson.value(QStringLiteral("availability")).toObject();
    m_quantity = toNumber(availability.value(QStringLiteral("in_store")));
}

void SOSElectronicPart::parseImageResponse(const QByteArray &imageData)
{
    m_image.loadFromData(imageData);
}
