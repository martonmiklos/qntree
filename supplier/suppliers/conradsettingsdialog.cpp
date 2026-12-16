#include "conradsettingsdialog.h"
#include "ui_conradsettingsdialog.h"

#include "conrad.h"

ConradSettingsDialog::ConradSettingsDialog(InvenTree::CompanyApi *companyApi, QWidget *parent)
    : SupplierSettingsDialog(companyApi, parent)
    , ui(new Ui::ConradSettingsDialog)
{
    ui->setupUi(this);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &ConradSettingsDialog::saveSettings);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &ConradSettingsDialog::reject);
}

ConradSettingsDialog::~ConradSettingsDialog()
{
    delete ui;
}

void ConradSettingsDialog::loadSettings()
{
    auto *conrad = Conrad::instance();
    conrad->loadSettings();
    ui->lineEditApiKey->setText(conrad->apiKey());
    ui->lineEditCountry->setText(conrad->country());
    ui->lineEditLanguage->setText(conrad->language());
    const int typeIndex = ui->comboBoxCustomerType->findText(conrad->customerType(), Qt::MatchFixedString);
    ui->comboBoxCustomerType->setCurrentIndex(typeIndex < 0 ? 0 : typeIndex);
    loadInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, conrad);
}

void ConradSettingsDialog::saveSettings()
{
    auto *conrad = Conrad::instance();
    conrad->setApiKey(ui->lineEditApiKey->text());
    conrad->setCountry(ui->lineEditCountry->text());
    conrad->setLanguage(ui->lineEditLanguage->text());
    conrad->setCustomerType(ui->comboBoxCustomerType->currentText());
    saveInvenTreeSupplier(ui->pushButtonInvenTreeSupplier, conrad);
    conrad->saveSettings();
    accept();
}
