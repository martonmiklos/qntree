#include "soselectronicsettingsdialog.h"
#include "ui_soselectronicsettingsdialog.h"

#include "soselectronic.h"

SOSElectronicSettingsDialog::SOSElectronicSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent)
    : SupplierSettingsDialog(companyApi, parent)
    , ui(new Ui::SOSElectronicSettingsDialog)
{
    ui->setupUi(this);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &SOSElectronicSettingsDialog::saveSettings);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &SOSElectronicSettingsDialog::reject);
}

SOSElectronicSettingsDialog::~SOSElectronicSettingsDialog()
{
    delete ui;
}

void SOSElectronicSettingsDialog::loadSettings()
{
    auto *sos = SOSElectronic::instance();
    sos->loadSettings();
    ui->lineEditUsername->setText(sos->username());
    ui->lineEditPassword->setText(sos->password());
    ui->lineEditClientId->setText(sos->clientId());
    ui->lineEditClientSecret->setText(sos->clientSecret());
    ui->lineEditLanguage->setText(sos->language());
    loadInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, sos);
}

void SOSElectronicSettingsDialog::saveSettings()
{
    auto *sos = SOSElectronic::instance();
    sos->setUsername(ui->lineEditUsername->text().trimmed());
    sos->setPassword(ui->lineEditPassword->text());
    sos->setClientId(ui->lineEditClientId->text().trimmed());
    sos->setClientSecret(ui->lineEditClientSecret->text().trimmed());
    sos->setLanguage(ui->lineEditLanguage->text().trimmed());
    saveInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, sos);
    sos->saveSettings();
    accept();
}
