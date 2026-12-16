#pragma once

#include "suppliersettingsdialog.h"

namespace Ui {
class SOSElectronicSettingsDialog;
}

class SOSElectronicSettingsDialog : public SupplierSettingsDialog
{
    Q_OBJECT

public:
    explicit SOSElectronicSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent = nullptr);
    ~SOSElectronicSettingsDialog();

    void loadSettings() override;

private slots:
    void saveSettings() override;

private:
    Ui::SOSElectronicSettingsDialog *ui;
};
