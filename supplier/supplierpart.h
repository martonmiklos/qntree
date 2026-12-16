#pragma once

#include "qimage.h"
#include "qlist.h"
#include "supplier/supplierpartproperty.h"
#include "supplierattachment.h"

class SupplierPartPricingRange
{
public:
    QString currency;
    bool isGross = false;

    qreal qtyMin = 0.0;
    qreal price = 0.0;
};

class SupplierPart
{
public:
    SupplierPart();
    QString name() const;
    QString categoryName() const;

    // identifier of the category in the supplier's system (blank if not supported)
    QString categoryId() const;
    QString unit() const;
    QString description() const;
    QString manufacturer() const;
    QList<SupplierAttachment> attachments() const;
    QList<SupplierPartProperty> properties() const;
    QList<SupplierPartPricingRange> priceRanges() const;

    void reset();

    void setAttachmentComment(int index, const QString &comment);

    QImage image() const;
    void setImage(const QImage &image);

    qint32 existingPk() const;
    void setExistingPk(qint32 newExistingPk);

    QString mpn() const;
    QString sku() const;

    QString supplierLink() const;
    SupplierAttachment* attachmentAt(int index);

    qreal quantity() const;
    void setQuantity(qreal quantity);

protected:
    QString m_sku;
    QString m_name;
    QString m_categoryName, m_categoryId, m_unit, m_description;
    QString m_manufacturerName, m_mpn;
    QImage m_image;
    QString m_supplierLink;
    QList<SupplierAttachment> m_attachments;
    QList<SupplierPartProperty> m_properties;
    QList<SupplierPartPricingRange> m_priceRanges;
    qint32 m_existingPk = 0;
    qreal m_quantity = 0.0;
};
