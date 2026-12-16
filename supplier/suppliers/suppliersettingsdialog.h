#pragma once

#include "inventreecompanybutton.h"
#include "supplier/abstractsupplier.h"

#include <QDialog>
#include <QSettings>

namespace InvenTree {
class CompanyApi;
}

class SupplierSettingsDialog : public QDialog
{
    Q_OBJECT
public:
    SupplierSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent = nullptr)
        : QDialog(parent), m_companyApi(companyApi) {}
    virtual void loadSettings() = 0;

protected slots:
    virtual void saveSettings() = 0;

protected:
    // fill / read the InvenTree supplier selector button of the dialog
    void loadInvenTreeSupplier(InvenTreeCompanyButton *button, AbstractSupplier *supplier)
    {
        button->setCompanyApi(m_companyApi);
        button->setDefaultFilter(supplier->name());
        button->setCompany(supplier->invenTreeId(), supplier->invenTreeName());
    }

    void saveInvenTreeSupplier(InvenTreeCompanyButton *button, AbstractSupplier *supplier)
    {
        supplier->setInventreeId(button->companyPk());
        supplier->setInventreeName(button->companyName());
    }

    InvenTree::CompanyApi *m_companyApi = nullptr;
    QSettings m_settings;
};
