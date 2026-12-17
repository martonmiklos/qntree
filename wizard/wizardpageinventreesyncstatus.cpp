#include "wizardpageinventreesyncstatus.h"
#include "ui_wizardpageinventreesyncstatus.h"

#include "ui_wizardpagesummary.h"
#include "wizardpagesummary.h"
#include "inventreeprofilemanager.h"

#include <QDesktopServices>

WizardPageInvenTreeSyncStatus::WizardPageInvenTreeSyncStatus(InvenTreePartImportWizard *parent)
    : InvenTreePartImportWizardPage(parent)
    , ui(new Ui::WizardPageInvenTreeSyncStatus)
{
    ui->setupUi(this);
    m_resultLabelMap = {
        {InvenTreePartImportWizard::CreatePart, ui->labelPartStatusSprite},
        {InvenTreePartImportWizard::CreateManufacturerPart, ui->labelMfrPartCreated},
        {InvenTreePartImportWizard::CreateSupplierPart, ui->labelSupplierPartCreated},
        {InvenTreePartImportWizard::SetDefaultSupplierPart, ui->labelSetSupplierAsDefault},
        {InvenTreePartImportWizard::UploadPartImage, ui->labelPartImage},
        {InvenTreePartImportWizard::CreateParameters, ui->labelAttributesStatusSprite},
        {InvenTreePartImportWizard::AddStockItems, ui->labelStockItemsStatusSprite},
        {InvenTreePartImportWizard::SetupSuppliersAndPricing, ui->labelPricingInfoStatusSprite},
        {InvenTreePartImportWizard::UploadFiles, ui->labelAttachmentsSprite},
    };
}

WizardPageInvenTreeSyncStatus::~WizardPageInvenTreeSyncStatus()
{
    delete ui;
}

bool WizardPageInvenTreeSyncStatus::isComplete() const
{
    return m_completed;
}

void WizardPageInvenTreeSyncStatus::reset()
{
    ui->labelError->clear();
    const auto planned = m_wizard->plannedUploadStates();
    for (auto it = m_resultLabelMap.cbegin(); it != m_resultLabelMap.cend(); ++it) {
        it.value()->setText("-");
        setStateRowVisible(it.value(), planned.contains(it.key()));
    }
}

void WizardPageInvenTreeSyncStatus::setStateRowVisible(QLabel *statusLabel, bool visible)
{
    int index = ui->gridLayout_2->indexOf(statusLabel);
    if (index < 0)
        return;
    int row, column, rowSpan, columnSpan;
    ui->gridLayout_2->getItemPosition(index, &row, &column, &rowSpan, &columnSpan);
    for (int c = 0; c < ui->gridLayout_2->columnCount(); ++c) {
        auto item = ui->gridLayout_2->itemAtPosition(row, c);
        if (item && item->widget())
            item->widget()->setVisible(visible);
    }
}

void WizardPageInvenTreeSyncStatus::stateChanged(InvenTreePartImportWizard::UploadState old, InvenTreePartImportWizard::UploadState newState)
{
    if (!m_resultLabelMap.contains(old))
        return;
    auto label = m_resultLabelMap[old];
    if (label)
        label->setText(tr("Done"));

    if (newState == InvenTreePartImportWizard::Finished) {
        if (m_wizard->m_summaryPage->ui->checkBoxOpenInInvenTree->isChecked()) {
            const int stockItemPk = m_wizard->uploadedStockItemPk();
            const QString path = m_wizard->m_addOnlyStockItem && stockItemPk != -1
                                     ? QString("stock/item/%1/details").arg(stockItemPk)
                                     : QString("part/%1/details").arg(m_wizard->uploadedPartPk());
            QDesktopServices::openUrl(InvenTreeProfileManager::webUrl(path));
        }
        m_completed = true;
        emit completeChanged();
    }
}

void WizardPageInvenTreeSyncStatus::stateError(InvenTreePartImportWizard::UploadState old, const QString &error)
{
    if (!m_resultLabelMap.contains(old))
        return;

    auto label = m_resultLabelMap[old];
    if (label)
        label->setText(tr("Error"));
    ui->labelError->setText(error);
}
