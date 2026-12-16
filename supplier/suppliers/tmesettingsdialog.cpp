#include "tmesettingsdialog.h"
#include "ui_tmesettingsdialog.h"

#include "tme.h"
#include "inventreeprofilemanager.h"

TMESettingsDialog::TMESettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent)
    : SupplierSettingsDialog(companyApi, parent)
    , ui(new Ui::TMESettingsDialog)
{
    ui->setupUi(this);

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &TMESettingsDialog::saveSettings);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &TMESettingsDialog::reject);
}

TMESettingsDialog::~TMESettingsDialog()
{
    delete ui;
}

void TMESettingsDialog::loadSettings()
{
    TME::instance()->loadSettings();
    ui->lineEditSecret->setText(TME::instance()->secret());
    ui->lineEditToken->setText(TME::instance()->token());
    ui->lineEditCountry->setText(TME::instance()->country());
    ui->lineEditLanguage->setText(TME::instance()->language());
    ui->lineEditCurrency->setText(TME::instance()->currency());
    loadInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, TME::instance());
}

void TMESettingsDialog::saveSettings()
{
    TME::instance()->setSecret(ui->lineEditSecret->text());
    TME::instance()->setToken(ui->lineEditToken->text());
    TME::instance()->setCountry(ui->lineEditCountry->text());
    TME::instance()->setLanguage(ui->lineEditLanguage->text());
    TME::instance()->setCurrency(ui->lineEditCurrency->text());
    saveInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, TME::instance());
    TME::instance()->saveSettings();
    accept();
}
