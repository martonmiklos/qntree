#pragma once

#include "suppliersettingsdialog.h"

namespace Ui {
class ConradSettingsDialog;
}

class ConradSettingsDialog : public SupplierSettingsDialog
{
    Q_OBJECT

public:
    explicit ConradSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent = nullptr);
    ~ConradSettingsDialog();

    void loadSettings() override;

private slots:
    void saveSettings() override;

private:
    Ui::ConradSettingsDialog *ui;
};
