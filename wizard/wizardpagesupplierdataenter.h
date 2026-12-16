#pragma once

#include "inventreepartimportwizard.h"
#include "inventreepartimportwizardpage.h"
#include "supplier/abstractsupplier.h"

namespace Ui {
class WizardPageSupplierDataEnter;
}

class WizardPageSupplierDataEnter : public InvenTreePartImportWizardPage
{
    Q_OBJECT

public:
    friend class InvenTreePartImportWizard;
    explicit WizardPageSupplierDataEnter(InvenTreePartImportWizard *parent = nullptr);
    ~WizardPageSupplierDataEnter();
    bool isComplete() const override;
    bool validatePage() override;
    void update() override;

    AbstractSupplier *selectedSupplier() const;

private slots:
    void on_lineEditPartNumber_textChanged(const QString &arg1);
    void on_comboBoxSupplier_currentIndexChanged(int index);

private:
    // checks the InvenTree connection, offers the InvenTree settings on failure
    bool ensureInvenTreeConnection();
    // asks for and opens the supplier's settings when they are missing
    bool ensureSupplierConfigured(AbstractSupplier *supplier);

    Ui::WizardPageSupplierDataEnter *ui;
    AbstractSupplier *m_selectedSupplier = nullptr;

    bool m_partDataRetrived = false;
    bool m_supplierPartRetriveFailed = false;
    bool m_currenciesRetrived = false;
};


