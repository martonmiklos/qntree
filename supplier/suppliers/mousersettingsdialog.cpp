#include "mousersettingsdialog.h"
#include "ui_mousersettingsdialog.h"

#include "mouser.h"

MouserSettingsDialog::MouserSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent)
    : SupplierSettingsDialog(companyApi, parent)
    , ui(new Ui::MouserSettingsDialog)
{
    ui->setupUi(this);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &MouserSettingsDialog::saveSettings);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &MouserSettingsDialog::reject);
}

MouserSettingsDialog::~MouserSettingsDialog()
{
    delete ui;
}

void MouserSettingsDialog::loadSettings()
{
    Mouser::instance()->loadSettings();
    ui->lineEditApiKey->setText(Mouser::instance()->apiKey());
    loadInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, Mouser::instance());
}

void MouserSettingsDialog::saveSettings()
{
    Mouser::instance()->setApiKey(ui->lineEditApiKey->text());
    saveInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, Mouser::instance());
    Mouser::instance()->saveSettings();
    accept();
}
