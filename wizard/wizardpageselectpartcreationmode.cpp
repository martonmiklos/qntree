#include "wizardpageselectpartcreationmode.h"
#include "ui_wizardpageselectpartcreationmode.h"

#include "inventreepartimportwizard.h"
#include "InvenTree_dialogs/dialogselectinventreestocklocation.h"

#include <QMessageBox>

WizardPageSelectPartCreationMode::WizardPageSelectPartCreationMode(InvenTreePartImportWizard *parent)
    : InvenTreePartImportWizardPage(parent)
    , ui(new Ui::WizardPageSelectPartCreationMode)
{
    ui->setupUi(this);
}

WizardPageSelectPartCreationMode::~WizardPageSelectPartCreationMode()
{
    delete ui;
}

int WizardPageSelectPartCreationMode::nextId() const
{
    if (ui->radioButtonCreateNewPart->isChecked())
        return InvenTreePartImportWizard::NewPartSupplierDataReview;
    else if (ui->radioButtonOnlyAddStock->isChecked()) {
        return InvenTreePartImportWizard::Summary;
    }
    return InvenTreePartImportWizard::Summary;
}

void WizardPageSelectPartCreationMode::setAddOnlyStockVisible(bool visible)
{
    ui->radioButtonOnlyAddStock->setVisible(visible);
    ui->toolButtonSelectTargetLocation->setVisible(visible);
    ui->labelTargetLocation->setVisible(visible);
    ui->spinBoxStockAddQty->setVisible(visible);
    if (!visible) {
        ui->radioButtonOnlyAddStock->setChecked(false);
        m_selectedTargetStockLocation = -1;
    }
}

void WizardPageSelectPartCreationMode::setTargetLocation(int locationPk, const QString &locationName, const QString &locationPath)
{
    ui->labelTargetLocation->setText(locationName);
    ui->labelTargetLocation->setToolTip(locationPath);
    m_selectedTargetStockLocation = locationPk;
}

void WizardPageSelectPartCreationMode::setQuantityUnit(const QString &qtyUnit)
{
    if (qtyUnit.isEmpty())
        ui->spinBoxStockAddQty->setSuffix(QString());
    else
        ui->spinBoxStockAddQty->setSuffix(QString(" %1").arg(qtyUnit));
}

void WizardPageSelectPartCreationMode::setQuantity(double qty)
{
    ui->spinBoxStockAddQty->setValue(qty);
}

void WizardPageSelectPartCreationMode::setTargetPart(int pk)
{
    m_selectedTargetPart = pk;
}

int WizardPageSelectPartCreationMode::selectedTargetPart() const
{
    return m_selectedTargetPart;
}

int WizardPageSelectPartCreationMode::selectedTargetStockLocation() const
{
    return m_selectedTargetStockLocation;
}

QString WizardPageSelectPartCreationMode::summary() const
{
    if (ui->radioButtonOnlyAddStock->isChecked()) {
        QString qtyString = QString("%1").arg(ui->spinBoxStockAddQty->value());
        if (!ui->spinBoxStockAddQty->suffix().isEmpty()) {
            qtyString.append(" ");
            qtyString.append(ui->spinBoxStockAddQty->suffix());
        }
        return tr("<b>Add %1 stock to %2</b><br><ul>")
            .arg(ui->spinBoxStockAddQty->value())
            .arg(ui->labelTargetLocation->text());
    }
    return QStringLiteral();
}

bool WizardPageSelectPartCreationMode::onlyStockAddSelected() const
{
    return ui->radioButtonOnlyAddStock->isChecked();
}

bool WizardPageSelectPartCreationMode::validatePage()
{
    if (ui->radioButtonOnlyAddStock->isChecked()) {
        if (m_selectedTargetStockLocation <= 0) {
            QMessageBox::warning(this, tr("Stock location"), tr("Please select a location for the stock item."));
            return false;
        }
    }
    return true;
}

void WizardPageSelectPartCreationMode::initStockItem(InvenTree::StockItem *stockItem)
{
    stockItem->setQuantity(ui->spinBoxStockAddQty->value());
    stockItem->setLocation(m_selectedTargetStockLocation);
    stockItem->setPart(m_selectedTargetPart);
}

void WizardPageSelectPartCreationMode::on_toolButtonSelectPartForSupplierPartSelection_clicked()
{

}

void WizardPageSelectPartCreationMode::on_toolButtonSelectTargetLocation_clicked()
{
    auto dlg = new DialogSelectInvenTreeStockLocation(
        m_wizard->stockApi(), this, m_wizard->targetCategoryDefaultLocationPk());
    dlg->show();
    connect(dlg, &DialogSelectInvenTreeStockLocation::stockLocationSelected,
            this, [=](int pk, const QString &locationName, const QString &locationPath) {
                ui->labelTargetLocation->setText(locationName);
                ui->labelTargetLocation->setToolTip(locationPath);
                dlg->close();
                m_selectedTargetStockLocation = pk;
            });
}

