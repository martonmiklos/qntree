#include "conradpart.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QRegularExpression>

// NOTE: the Conrad API responses are parsed tolerantly: several field name
// variants are accepted, as the exact schemas differ between API versions.

namespace {

// Depth-first search for the first non-null value stored under any of the keys
QJsonValue findValue(const QJsonValue &node, const QStringList &keys, int depth = 0)
{
    if (depth > 8)
        return QJsonValue();

    if (node.isObject()) {
        const QJsonObject obj = node.toObject();
        for (const QString &key : keys) {
            const QJsonValue value = obj.value(key);
            if (!value.isUndefined() && !value.isNull())
                return value;
        }
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            if (it.value().isObject() || it.value().isArray()) {
                const QJsonValue found = findValue(it.value(), keys, depth + 1);
                if (!found.isUndefined() && !found.isNull())
                    return found;
            }
        }
    } else if (node.isArray()) {
        for (const auto &item : node.toArray()) {
            const QJsonValue found = findValue(item, keys, depth + 1);
            if (!found.isUndefined() && !found.isNull())
                return found;
        }
    }
    return QJsonValue();
}

QString findString(const QJsonValue &node, const QStringList &keys)
{
    const QJsonValue value = findValue(node, keys);
    if (value.isObject()) {
        // e.g. "brand": {"name": "..."}
        return findString(value, {QStringLiteral("displayName"), QStringLiteral("name"),
                                  QStringLiteral("value"), QStringLiteral("url")});
    }
    return value.toVariant().toString().trimmed();
}

qreal toNumber(const QJsonValue &value)
{
    if (value.isDouble())
        return value.toDouble();
    QString str = value.toVariant().toString();
    str.remove(QRegularExpression(QStringLiteral("[^0-9\\.,-]")));
    str.replace(',', '.');
    return str.toDouble();
}

QString absoluteUrl(QString url)
{
    url = url.trimmed();
    if (url.startsWith(QStringLiteral("//")))
        url.prepend(QStringLiteral("https:"));
    return url;
}

// Conrad article numbers may carry a variant suffix ("1234567 - 62")
QString normalizeArticleNumber(QString id)
{
    id.remove(QRegularExpression(QStringLiteral("\\s")));
    const int dash = id.indexOf('-');
    if (dash > 0)
        id.truncate(dash);
    return id;
}

// Find the product object for productId in a product information response
QJsonObject findProductObject(const QJsonValue &node, const QString &productId, int depth = 0)
{
    if (depth > 6)
        return QJsonObject();

    if (node.isObject()) {
        const QJsonObject obj = node.toObject();
        const QString id = obj.value(QStringLiteral("productId")).toVariant().toString();
        if (!id.isEmpty() && normalizeArticleNumber(id) == normalizeArticleNumber(productId))
            return obj;
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            const QJsonObject found = findProductObject(it.value(), productId, depth + 1);
            if (!found.isEmpty())
                return found;
        }
    } else if (node.isArray()) {
        for (const auto &item : node.toArray()) {
            const QJsonObject found = findProductObject(item, productId, depth + 1);
            if (!found.isEmpty())
                return found;
        }
    }
    return QJsonObject();
}

}

void ConradPart::clear()
{
    reset();
    m_properties.clear();
    m_priceRanges.clear();
    m_image = QImage();
    m_imageUrl.clear();
    m_quantity = 0;
    m_name.clear();
    m_mpn.clear();
    m_sku.clear();
    m_description.clear();
    m_categoryName.clear();
    m_categoryId.clear();
    m_manufacturerName.clear();
    m_supplierLink.clear();
}

QString ConradPart::productIdFromSearch(const QJsonObject &root, const QString &partNumber)
{
    QJsonArray hits = root.value(QStringLiteral("hits")).toArray();
    if (hits.isEmpty())
        hits = root.value(QStringLiteral("products")).toArray();
    if (hits.isEmpty())
        return QString();

    const QString wanted = partNumber.trimmed();
    for (const auto &hitValue : hits) {
        const QJsonObject hit = hitValue.toObject();
        const QString mpn = findString(hit, {QStringLiteral("manufacturerId"),
                                             QStringLiteral("manufacturerPartNumber"),
                                             QStringLiteral("mpn")});
        const QString productId = hit.value(QStringLiteral("productId")).toVariant().toString();
        if (mpn.compare(wanted, Qt::CaseInsensitive) == 0
            || normalizeArticleNumber(productId) == normalizeArticleNumber(wanted))
            return productId;
    }
    return hits.first().toObject().value(QStringLiteral("productId")).toVariant().toString();
}

bool ConradPart::parseProductInfo(const QJsonObject &root, const QString &productId)
{
    clear();

    QJsonObject product = findProductObject(root, productId);
    if (product.isEmpty()) {
        // single product responses without a productId field
        const QJsonArray products = root.value(QStringLiteral("products")).toArray();
        product = products.isEmpty() ? root : products.first().toObject();
    }
    if (product.isEmpty())
        return false;

    m_sku = normalizeArticleNumber(product.value(QStringLiteral("productId")).toVariant().toString());
    if (m_sku.isEmpty())
        m_sku = normalizeArticleNumber(productId);

    m_mpn = findString(product, {QStringLiteral("manufacturerPartNumber"),
                                 QStringLiteral("manufacturerId"),
                                 QStringLiteral("manufacturerProductId"),
                                 QStringLiteral("mpn")});
    m_manufacturerName = findString(product, {QStringLiteral("manufacturerName"),
                                              QStringLiteral("brand"),
                                              QStringLiteral("manufacturer")});
    const QString title = findString(product, {QStringLiteral("title"),
                                               QStringLiteral("name"),
                                               QStringLiteral("productName")});
    m_name = m_mpn.isEmpty() ? title : m_mpn;
    if (m_mpn.isEmpty())
        m_mpn = m_name;

    m_description = findString(product, {QStringLiteral("shortDescription"),
                                         QStringLiteral("description")});
    if (m_description.isEmpty() || m_description.length() > 250)
        m_description = title;
    m_description.remove(QRegularExpression(QStringLiteral("<[^>]*>")));

    // category: the last (most specific) element of the category path
    const QJsonValue categories = findValue(product, {QStringLiteral("categories"),
                                                      QStringLiteral("categoryPath"),
                                                      QStringLiteral("categorization")});
    QJsonValue category = categories;
    while (category.isArray() && !category.toArray().isEmpty())
        category = category.toArray().last();
    if (category.isObject()) {
        m_categoryName = findString(category, {QStringLiteral("name"), QStringLiteral("displayName"),
                                               QStringLiteral("title")});
        m_categoryId = findString(category, {QStringLiteral("id"), QStringLiteral("categoryId"),
                                             QStringLiteral("code")});
    } else {
        m_categoryName = category.toVariant().toString();
    }
    if (m_categoryId.isEmpty())
        m_categoryId = m_categoryName;

    m_supplierLink = absoluteUrl(findString(product, {QStringLiteral("productUrl"),
                                                      QStringLiteral("url"),
                                                      QStringLiteral("link")}));
    if (m_supplierLink.isEmpty() || !m_supplierLink.startsWith(QStringLiteral("http")))
        m_supplierLink = m_linkBase + m_sku;

    // image
    const QJsonValue imageNode = findValue(product, {QStringLiteral("mainImage"),
                                                     QStringLiteral("image"),
                                                     QStringLiteral("images")});
    QJsonValue image = imageNode;
    while (image.isArray() && !image.toArray().isEmpty())
        image = image.toArray().first();
    if (image.isObject())
        m_imageUrl = absoluteUrl(findString(image, {QStringLiteral("imageUrl"), QStringLiteral("url"),
                                                    QStringLiteral("large"), QStringLiteral("src")}));
    else
        m_imageUrl = absoluteUrl(image.toString());

    // technical attributes
    QJsonValue attributes = findValue(product, {QStringLiteral("technicalAttributes"),
                                                QStringLiteral("attributes"),
                                                QStringLiteral("technicalDetails")});
    for (const auto &attributeValue : attributes.toArray()) {
        const QJsonObject attribute = attributeValue.toObject();
        const QString name = attribute.value(QStringLiteral("displayAttributeName")).toString().trimmed().isEmpty()
                                 ? findString(attribute, {QStringLiteral("attributeName"), QStringLiteral("name")})
                                 : attribute.value(QStringLiteral("displayAttributeName")).toString().trimmed();

        QString value, unit;
        const QJsonValue values = attribute.value(QStringLiteral("values"));
        if (values.isArray()) {
            QStringList valueList;
            for (const auto &v : values.toArray()) {
                if (v.isObject()) {
                    valueList << findString(v, {QStringLiteral("value")});
                    if (unit.isEmpty())
                        unit = findString(v, {QStringLiteral("unit"), QStringLiteral("unitSymbol")});
                } else {
                    valueList << v.toVariant().toString();
                }
            }
            valueList.removeAll(QString());
            value = valueList.join(QStringLiteral(", "));
        } else {
            value = findString(attribute, {QStringLiteral("value")});
            unit = findString(attribute, {QStringLiteral("unit")});
        }

        if (!name.isEmpty() && !value.isEmpty())
            m_properties.append(SupplierPartProperty(name, value, unit));
    }

    // documents: upload datasheets by default, offer the others
    const QJsonValue files = findValue(product, {QStringLiteral("files"), QStringLiteral("documents"),
                                                 QStringLiteral("downloads")});
    for (const auto &fileValue : files.toArray()) {
        const QJsonObject file = fileValue.toObject();
        const QString url = absoluteUrl(findString(file, {QStringLiteral("url"), QStringLiteral("link"),
                                                          QStringLiteral("href")}));
        if (url.isEmpty())
            continue;

        const QString type = findString(file, {QStringLiteral("type"), QStringLiteral("fileType")});
        const QString language = findString(file, {QStringLiteral("language"), QStringLiteral("languages")});
        const bool isDatasheet = type.contains(QStringLiteral("data"), Qt::CaseInsensitive)
                                 || type.compare(QStringLiteral("DB"), Qt::CaseInsensitive) == 0;

        SupplierAttachment attachment;
        attachment.url = QUrl(url);
        attachment.comment = isDatasheet ? QObject::tr("Datasheet")
                                         : findString(file, {QStringLiteral("title"), QStringLiteral("name")});
        if (attachment.comment.isEmpty())
            attachment.comment = type;
        attachment.language = language;
        attachment.upload = isDatasheet;
        m_attachments.append(attachment);
    }

    return true;
}

void ConradPart::parsePriceAvailability(const QJsonObject &root)
{
    m_priceRanges.clear();

    const QString currency = findString(root, {QStringLiteral("currency"), QStringLiteral("currencyCode")});

    const QJsonValue scales = findValue(root, {QStringLiteral("priceScale"), QStringLiteral("priceScales"),
                                               QStringLiteral("scalePrices"), QStringLiteral("priceBreaks")});
    for (const auto &scaleValue : scales.toArray()) {
        const QJsonObject scale = scaleValue.toObject();
        SupplierPartPricingRange range;
        range.currency = currency;
        range.qtyMin = toNumber(findValue(scale, {QStringLiteral("scaleFrom"), QStringLiteral("quantity"),
                                                  QStringLiteral("minQuantity"), QStringLiteral("from")}));
        range.price = toNumber(findValue(scale, {QStringLiteral("pricePerUnit"), QStringLiteral("price"),
                                                 QStringLiteral("netPrice"), QStringLiteral("unitPrice")}));
        if (range.qtyMin <= 0)
            range.qtyMin = 1;
        if (range.price > 0)
            m_priceRanges.append(range);
    }

    if (m_priceRanges.isEmpty()) {
        const QJsonValue price = findValue(root, {QStringLiteral("price"), QStringLiteral("unitPrice")});
        SupplierPartPricingRange range;
        range.currency = currency;
        range.qtyMin = 1;
        range.price = price.isObject() ? toNumber(findValue(price, {QStringLiteral("price"),
                                                                    QStringLiteral("amount"),
                                                                    QStringLiteral("value")}))
                                       : toNumber(price);
        if (range.price > 0)
            m_priceRanges.append(range);
    }

    const QJsonValue stock = findValue(root, {QStringLiteral("stockQuantity"), QStringLiteral("stock"),
                                              QStringLiteral("availableQuantity")});
    m_quantity = stock.isObject() ? toNumber(findValue(stock, {QStringLiteral("quantity"),
                                                               QStringLiteral("value")}))
                                  : toNumber(stock);
}

void ConradPart::parseImageResponse(const QByteArray &imageData)
{
    m_image.loadFromData(imageData);
}
