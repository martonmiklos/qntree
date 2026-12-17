#pragma once

#include "gen_src/client/StockItem.h"
#include "wizard/inventreepartimportwizardpage.h"
#include <QWizardPage>

namespace Ui {
class WizardPageSelectPartCreationMode;
}

class WizardPageSelectPartCreationMode : public InvenTreePartImportWizardPage
{
    Q_OBJECT
public:
    explicit WizardPageSelectPartCreationMode(InvenTreePartImportWizard *parent = nullptr);
    ~WizardPageSelectPartCreationMode();
    int nextId() const override;

    void setAddOnlyStockVisible(bool visible = true);
    void setTargetLocation(int locationPk, const QString &locationName, const QString &locationPath);
    void setQuantityUnit(const QString &qtyUnit);
    void setQuantity(double qty);
    void setTargetPart(int pk);

    int selectedTargetPart() const;
    int selectedTargetStockLocation() const;
    QString summary() const override;
    bool onlyStockAddSelected() const;

    bool validatePage() override;

    void initStockItem(InvenTree::StockItem *stockItem);

private slots:
    void on_toolButtonSelectPartForSupplierPartSelection_clicked();
    void on_toolButtonSelectTargetLocation_clicked();

private:
    Ui::WizardPageSelectPartCreationMode *ui;
    int m_selectedTargetStockLocation = -1;
    int m_selectedTargetPart = -1;
};
