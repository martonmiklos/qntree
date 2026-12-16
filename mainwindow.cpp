#include "mainwindow.h"
#include "gen_src/client/StockApi.h"
#include "ui_mainwindow.h"
#include "supplier/supplierregistry.h"

using namespace InvenTree;

#include "inventreepartimportwizard.h"
#include "inventreeprofilemanager.h"

#include "db/config_db.h"

#include "inventreesettingsdialog.h"
#include "supplier/suppliers/conradsettingsdialog.h"
#include "supplier/suppliers/element14settingsdialog.h"
#include "supplier/suppliers/mousersettingsdialog.h"
#include "supplier/suppliers/soselectronicsettingsdialog.h"
#include "supplier/suppliers/tmesettingsdialog.h"

#include <QUrl>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ConfigDb::instance()->init();

    ui->setupUi(this);

    m_partApi = new InvenTree::PartApi();

    m_stockApi = new InvenTree::StockApi();
    m_currencyApi = new InvenTree::CurrencyApi();
    m_companyApi = new InvenTree::CompanyApi();
    m_companyApi = new InvenTree::CompanyApi();
    m_attachmentApi = new InvenTree::AttachmentApi();

    InvenTreeProfileManager::instance(this);
    SupplierRegistry::instance(this);

    updateInvenTreeToken();

    on_pushButtonImportParts_clicked();

    m_settings.beginGroup("MainWindow");
    restoreGeometry(m_settings.value("geometry").toByteArray());
    m_settings.endGroup();
}

MainWindow::~MainWindow()
{
    m_settings.beginGroup("MainWindow");
    m_settings.setValue("geometry", saveGeometry());
    m_settings.endGroup();
    delete ui;
}


void MainWindow::on_pushButtonConnect_clicked()
{
    m_partApi->partCategoryParametersList(1000, 0);
}


void MainWindow::on_pushButtonImportParts_clicked()
{
    openImportWizard();
}

void MainWindow::openImportWizard()
{
    InvenTreePartImportWizard *wizard = new InvenTreePartImportWizard(m_partApi, m_stockApi, m_currencyApi, m_companyApi, m_attachmentApi, this);
    // the wizard may open the InvenTree settings when the connection fails
    connect(wizard, &InvenTreePartImportWizard::invenTreeSettingsChanged, this, &MainWindow::updateInvenTreeToken);
    wizard->show();
}

InventreeSettingsDialog *MainWindow::invenTreeSettingsDialog()
{
    if (!m_inventreeSettingsDlg) {
        m_inventreeSettingsDlg = new InventreeSettingsDialog(this);
        connect(m_inventreeSettingsDlg, &InventreeSettingsDialog::accepted, this, &MainWindow::updateInvenTreeToken);
    }
    return m_inventreeSettingsDlg;
}

void MainWindow::on_actionInvenTree_access_triggered()
{
    invenTreeSettingsDialog()->show();
}

void MainWindow::updateInvenTreeToken()
{
    m_settings.beginGroup(QStringLiteral("InvenTreeProfiles"));
    m_settings.beginGroup(InvenTreeProfileManager::currentInstanceUuid());

    auto token = m_settings.value(InventreeSettingsDialog::KEY_TOKEN).toString();
    const QUrl serverUrl(m_settings.value(InventreeSettingsDialog::KEY_SERVER).toString());

    m_settings.endGroup();
    m_settings.endGroup();

    m_partApi->addHeaders("Authorization", "Token " + token);
    m_stockApi->addHeaders("Authorization", "Token " + token);
    m_currencyApi->addHeaders("Authorization", "Token " + token);
    m_companyApi->addHeaders("Authorization", "Token " + token);
    m_companyApi->addHeaders("Authorization", "Token " + token);
    m_attachmentApi->addHeaders("Authorization", "Token " + token);

    if (serverUrl.isValid() && !serverUrl.scheme().isEmpty() && !serverUrl.host().isEmpty()) {
        m_partApi->setNewServerForAllOperations(serverUrl);
        m_stockApi->setNewServerForAllOperations(serverUrl);
        m_currencyApi->setNewServerForAllOperations(serverUrl);
        m_companyApi->setNewServerForAllOperations(serverUrl);
        m_attachmentApi->setNewServerForAllOperations(serverUrl);
    }
}

void MainWindow::on_actionMouser_triggered()
{
    if (!m_mouserSettingsDialog)
        m_mouserSettingsDialog = new MouserSettingsDialog(m_companyApi, this);
    m_mouserSettingsDialog->loadSettings();
    m_mouserSettingsDialog->show();
}

void MainWindow::on_actionTME_triggered()
{
    if (!m_tmeSettingsDialog)
        m_tmeSettingsDialog = new TMESettingsDialog(m_companyApi, this);
    m_tmeSettingsDialog->loadSettings();
    m_tmeSettingsDialog->show();
}

void MainWindow::on_actionElement14_triggered()
{
    if (!m_element14SettingsDialog)
        m_element14SettingsDialog = new Element14SettingsDialog(m_companyApi, this);
    m_element14SettingsDialog->loadSettings();
    m_element14SettingsDialog->show();
}

void MainWindow::on_actionSOSElectronic_triggered()
{
    if (!m_sosElectronicSettingsDialog)
        m_sosElectronicSettingsDialog = new SOSElectronicSettingsDialog(m_companyApi, this);
    m_sosElectronicSettingsDialog->loadSettings();
    m_sosElectronicSettingsDialog->show();
}

void MainWindow::on_actionConrad_triggered()
{
    if (!m_conradSettingsDialog)
        m_conradSettingsDialog = new ConradSettingsDialog(m_companyApi, this);
    m_conradSettingsDialog->loadSettings();
    m_conradSettingsDialog->show();
}
