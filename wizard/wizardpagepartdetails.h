#pragma once

#include "db/gen_src/supplier_category_map.h"
#include "gen_src/client/PartApi.h"
#include "inventreepartimportwizard.h"
#include "inventreepartimportwizardpage.h"
#include <QWizardPage>

namespace Ui {
class WizardPagePartDetails;
}

class WizardPagePartDetails : public InvenTreePartImportWizardPage
{
    Q_OBJECT
public:
    friend class InvenTreePartImportWizard;

    explicit WizardPagePartDetails(InvenTree::PartApi *api, InvenTreePartImportWizard *parent = nullptr);
    ~WizardPagePartDetails();

    void update() override;
    void supplierPartChanged();
    void saveMapping();

    void setSupplierUuid(const QString &newSupplierUuid);

    int invenTreeTargetCategoryPk() const;
    int invenTreeTargetCategoryDefaultLocationPk() const;

    QString partName() const;
    QString partIpn() const;
    QString partDescription() const;

    QString summary() const override;

private:
    void setPartImage(const QImage &image);
    void leaveCropMode();

    Ui::WizardPagePartDetails *ui;
    InvenTree::PartApi *m_partApi = nullptr;
    int m_invenTreeTargetCategoryPk = -1;
    int m_invenTreeTargetCategoryDefaultLocationPk = -1;
    int m_invenTreeManufacturerPk = -1;
    QString m_invenTreeManufacturerName;
    QString m_supplierUuid;
    bool m_supplierPartChanged = true;

    bool validatePage() override;
    bool checkIpn();
    bool isComplete() const override;
    Nut::Row<SupplierCategoryMap> findSavedCategoryBinding(int supplierId, const SupplierPart &part);
    QString supplierCategoryMapKey(const SupplierPart &part);

private slots:
    void on_lineEditName_textChanged(const QString &text);
    void checkCategorySelection(InvenTree::Category &category);
    void categoryDetailsRetrived(InvenTree::Category category);
    void on_toolButtonEditInventTreeCategory_clicked();
    void on_toolButtonCropImage_toggled(bool checked);
    void on_toolButtonCancelCrop_clicked();
    void on_toolButtonReplaceImage_clicked();
    void on_toolButtonSelectInvenTreeManufacturer_clicked();
};
