#include "wizardpagepartdetails.h"
#include "InvenTree_dialogs/dialogselectinventreecategory.h"
#include "InvenTree_dialogs/dialogselectinventreecompany.h"
#include "gen_src/client/PartApi.h"
#include "supplier/supplierpart.h"
#include "ui_wizardpagepartdetails.h"
#include "wizardpagestockandpricing.h"
#include "stocklinewidget.h"
#include "db/config_db.h"
#include "inventreeprofilemanager.h"

#include <QEventLoop>
#include <QMessageBox>
#include <QMenu>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QStyle>
#include <QTimer>

WizardPagePartDetails::WizardPagePartDetails(InvenTree::PartApi *api, InvenTreePartImportWizard *parent)
    : InvenTreePartImportWizardPage(parent),
    ui(new Ui::WizardPagePartDetails),
    m_partApi(api)
{
    ui->setupUi(this);

    // theme icons where available (Linux), the button texts are shown otherwise
    const QIcon cropIcon = QIcon::fromTheme(QStringLiteral("transform-crop"));
    if (!cropIcon.isNull())
        ui->toolButtonCropImage->setIcon(cropIcon);
    ui->toolButtonCancelCrop->setIcon(QIcon::fromTheme(QStringLiteral("dialog-cancel"),
                                                       style()->standardIcon(QStyle::SP_DialogCancelButton)));
    ui->toolButtonReplaceImage->setIcon(QIcon::fromTheme(QStringLiteral("document-open"),
                                                         style()->standardIcon(QStyle::SP_DirOpenIcon)));
    ui->toolButtonCancelCrop->setVisible(false);
    ui->toolButtonCropImage->setEnabled(false);
}

WizardPagePartDetails::~WizardPagePartDetails()
{
    delete ui;
}

Nut::Row<SupplierCategoryMap> WizardPagePartDetails::findSavedCategoryBinding(int supplierId, const SupplierPart &part)
{
    const QString supplierCategoryId = part.categoryId().trimmed();
    const QString categoryName = part.categoryName().trimmed();

    // if category ID is supported by the supplier try to match by name
    if (!supplierCategoryId.isEmpty()) {
        auto categoryMap = ConfigDb::instance()->supplier_category_map()
            ->query()
            ->where(SupplierCategoryMap::supplier_idField() == supplierId
                    && SupplierCategoryMap::supplier_category_idField() == supplierCategoryId
                    && SupplierCategoryMap::inventree_instance_uuidField() == InvenTreeProfileManager::currentInstanceUuid())
            ->first();
        if (categoryMap)
            return categoryMap;
    }

    // category ID is not supported try to find match by supplier category name
    if (!categoryName.isEmpty() && supplierCategoryId.isEmpty()) {
        auto categoryMap = ConfigDb::instance()->supplier_category_map()
        ->query()
            ->where(SupplierCategoryMap::supplier_idField() == supplierId
                    && SupplierCategoryMap::supplier_category_nameField() == categoryName
                    && SupplierCategoryMap::inventree_instance_uuidField() == InvenTreeProfileManager::currentInstanceUuid())
            ->first();
        if (categoryMap)
            return categoryMap;
    }

    return Nut::Row<SupplierCategoryMap>();
}

QString WizardPagePartDetails::supplierCategoryMapKey(const SupplierPart &part)
{
    const QString categoryId = part.categoryId().trimmed();
    if (!categoryId.isEmpty())
        return categoryId;

    return part.categoryName().trimmed();
}

void WizardPagePartDetails::supplierPartChanged()
{
    m_supplierPartChanged = true;
}

void WizardPagePartDetails::update()
{
    // keep the user's edits when returning to this page with the same part
    if (!m_supplierPartChanged)
        return;
    m_supplierPartChanged = false;

    ui->lineEditName->setText(m_wizard->m_selectedPart.name());
    ui->lineEditIPN->setText(m_wizard->m_selectedPart.name());
    ui->labelSupplierCategory->setText(m_wizard->m_selectedPart.categoryName());
    ui->textEditDescription->setPlainText(m_wizard->m_selectedPart.description());
    ui->lineEditUnit->setText(m_wizard->m_selectedPart.unit());
    leaveCropMode();
    ui->widgetPartImage->setImage(m_wizard->m_selectedPart.image());
    ui->toolButtonCropImage->setEnabled(!m_wizard->m_selectedPart.image().isNull());
    ui->labelSupplierManufacturerName->setText(m_wizard->m_selectedPart.manufacturer());
    ui->lineEditSupplierPn->setText(m_wizard->m_selectedPart.name());
    ui->lineEditMpn->setText(m_wizard->m_selectedPart.mpn());

    m_invenTreeTargetCategoryPk = -1;
    m_invenTreeTargetCategoryDefaultLocationPk = -1;
    ui->labelInvenTreeSelectedCategory->clear();
    ui->labelInvenTreeSelectedCategory->setToolTip(QString());
    emit completeChanged();

    auto supplier = ConfigDb::instance()->suppliers()
                        ->query()
                        ->where(Suppliers::uuidField() == m_supplierUuid)
                        ->first();
    if (supplier) {
        auto savedCategoryBinding = findSavedCategoryBinding(supplier->id(), m_wizard->m_selectedPart);
        if (savedCategoryBinding) {
            connect(m_wizard->partApi(), &InvenTree::PartApi::partCategoryRetrieveSignal, this, &WizardPagePartDetails::categoryDetailsRetrived);
            m_wizard->partApi()->partCategoryRetrieve(savedCategoryBinding->inventree_category_id());
        }
    } else {
        // supplier not found WTF??
        Q_ASSERT(false);
    }

    auto existingManufacturerLink = ConfigDb::instance()->manufacturer_map()
                                        ->query()
                                        ->where(ManufacturerMap::manufacturer_nameField() == m_wizard->m_selectedPart.manufacturer() &&
                                                ManufacturerMap::supplier_idField() == m_wizard->currentSupplierDbId())
                                        ->first();
    if (existingManufacturerLink) {
        connect(m_wizard->companyApi(), &InvenTree::CompanyApi::companyRetrieveSignal, this, [=](InvenTree::Company summary) {
            ui->labelInvenTreeManufacturerName->setText(summary.getName());
            m_invenTreeManufacturerPk = summary.getPk();
            disconnect(m_wizard->companyApi(), nullptr, this, nullptr);
        });

        connect(m_wizard->companyApi(), &InvenTree::CompanyApi::companyRetrieveSignalError,
                this, [=](InvenTree::Company summary, QNetworkReply::NetworkError error_type, const QString &error_str) {
                    Q_UNUSED(summary)
                    Q_UNUSED(error_type)
                    ui->labelInvenTreeManufacturerName->setText(error_str);
                    m_invenTreeManufacturerPk = -1;
                    disconnect(m_wizard->companyApi(), nullptr, this, nullptr);
                });
        m_wizard->companyApi()->companyRetrieve(existingManufacturerLink->inventree_company_pk());
    } else {
        // no mapping is saved yet let's look for equal names
        ui->labelInvenTreeManufacturerName->setText(tr("%1 (creating)").arg(m_wizard->m_selectedPart.manufacturer()));
        m_invenTreeManufacturerPk = -1;

        connect(m_wizard->companyApi(), &InvenTree::CompanyApi::companyListSignal, this, [=](InvenTree::PaginatedCompanyList summary) {
            disconnect(m_wizard->companyApi(), nullptr, this, nullptr);
            if (summary.getCount() == 1) {
                // single exact name match
                ui->labelInvenTreeManufacturerName->setText(tr("%1 (by name)").arg(m_wizard->m_selectedPart.manufacturer()));
                m_invenTreeManufacturerPk = summary.getResults().first().getPk();
                ui->checkBoxSaveMfrBinding->setChecked(true);
            }
        });

        m_wizard->companyApi()->companyList(
            std::numeric_limits<qint32>().max(), // limit
            true, //active
            InvenTree::OptionalParam<bool>(), //is_customer
            true, //is_manufacturer
            InvenTree::OptionalParam<bool>(), //is_supplier
            m_wizard->m_selectedPart.manufacturer(), //name
            InvenTree::OptionalParam<qint32>(0), //offset
            InvenTree::OptionalParam<QString>(), //ordering
            InvenTree::OptionalParam<QString>() //search
            );
    }
}

void WizardPagePartDetails::checkCategorySelection(InvenTree::Category &category)
{
    if (category.getDefaultLocation() != 0) {
        if (m_wizard->m_selectedPart.quantity() > 0) {
            connect(m_wizard->stockApi(),
                    &InvenTree::StockApi::stockLocationRetrieveSignal, this,
                    [=](InvenTree::Location location) {
                        disconnect(m_wizard->stockApi(), nullptr, this, nullptr);
                        m_wizard->m_stockAndPricingPage->m_stockLines.first()
                            ->selectLocation(location);
                    });

            connect(
                m_wizard->stockApi(),
                &InvenTree::StockApi::stockLocationRetrieveSignalError, this,
                [=]() { disconnect(m_wizard->stockApi(), nullptr, this, nullptr); });
            m_wizard->stockApi()->stockLocationRetrieve(
                category.getDefaultLocation());
        }
    }
}

void WizardPagePartDetails::categoryDetailsRetrived(InvenTree::Category category)
{
    ui->labelInvenTreeSelectedCategory->setText(category.getName());
    ui->labelInvenTreeSelectedCategory->setToolTip(category.getPathstring());
    m_invenTreeTargetCategoryPk = category.getPk();
    m_invenTreeTargetCategoryDefaultLocationPk = category.getDefaultLocation();
    disconnect(m_wizard->partApi(),
               &InvenTree::PartApi::partCategoryRetrieveSignal, this,
               &WizardPagePartDetails::categoryDetailsRetrived);
    checkCategorySelection(category);
    emit completeChanged();
}

void WizardPagePartDetails::saveMapping()
{
    if (ui->checkBoxSaveCategoryBinding->isChecked() && m_invenTreeTargetCategoryPk != -1) {
        auto categoryMap = findSavedCategoryBinding(m_wizard->currentSupplierDbId(), m_wizard->m_selectedPart);
        if (categoryMap) {
            categoryMap->setInventree_category_id(m_invenTreeTargetCategoryPk);
            categoryMap->setInventree_instance_uuid(InvenTreeProfileManager::currentInstanceUuid());
            categoryMap->setSupplier_category_id(m_wizard->m_selectedPart.categoryId().trimmed());
            categoryMap->setSupplier_category_name(ui->labelSupplierCategory->text());
            categoryMap->save(ConfigDb::instance());
        } else {
            auto map = Nut::create<SupplierCategoryMap>();
            auto supplier = ConfigDb::instance()->suppliers()
                                ->query()
                                ->where(Suppliers::uuidField() == m_supplierUuid)
                                ->first();
            if (supplier)
                map->setSupplier_id(supplier->id());

            map->setSupplier_category_id(m_wizard->m_selectedPart.categoryId().trimmed());
            map->setSupplier_category_name(ui->labelSupplierCategory->text());

            map->setInventree_instance_uuid(InvenTreeProfileManager::currentInstanceUuid());
            map->setInventree_category_id(m_invenTreeTargetCategoryPk);

            if (!map->save(ConfigDb::instance())) {
                QMessageBox::warning(this, tr("Error"), tr("Unable to save InvenTree - Supplier catergory relationship"));
            }
        }
    }
}

void WizardPagePartDetails::setSupplierUuid(const QString &newSupplierUuid)
{
    m_supplierUuid = newSupplierUuid;
}

int WizardPagePartDetails::invenTreeTargetCategoryPk() const
{
    return m_invenTreeTargetCategoryPk;
}

int WizardPagePartDetails::invenTreeTargetCategoryDefaultLocationPk() const
{
    return m_invenTreeTargetCategoryDefaultLocationPk;
}

QString WizardPagePartDetails::partName() const
{
    return ui->lineEditName->text().trimmed();
}

QString WizardPagePartDetails::partIpn() const
{
    return ui->lineEditIPN->text().trimmed();
}

QString WizardPagePartDetails::partDescription() const
{
    return ui->textEditDescription->toPlainText().trimmed();
}

void WizardPagePartDetails::on_lineEditName_textChanged(const QString &text)
{
    Q_UNUSED(text)
    emit completeChanged();
}

QString WizardPagePartDetails::summary() const
{
    QString ret;
    ret.append(tr("<b>Create new part:</b>"
                  "<ul>"
                  "<li>Name: %1</li>"
                  "<li>IPN: %2</li>"
                  "<li>Description: %3</li>"
                  "<li>Category: %4</li>"
                  "<li>Keywords: %5</li>"
                  "<li>Unit: %6</li>"
                  "</ul>")
                   .arg(partName().toHtmlEscaped(),
                        partIpn().toHtmlEscaped(),
                        partDescription().toHtmlEscaped(),
                        ui->labelInvenTreeSelectedCategory->toolTip(),
                        ui->lineEditKeyWords->text(),
                        ui->lineEditUnit->text()));
    return ret;
}

void WizardPagePartDetails::on_toolButtonEditInventTreeCategory_clicked()
{
    auto dlg = new DialogSelectInvenTreeCategory(m_wizard->partApi(), m_invenTreeTargetCategoryPk, this);
    connect(dlg, &DialogSelectInvenTreeCategory::categorySelected, this, [=](InvenTree::Category category) {
        ui->labelInvenTreeSelectedCategory->setText(category.getName());
        ui->labelInvenTreeSelectedCategory->setToolTip(category.getPathstring());
        m_invenTreeTargetCategoryPk = category.getPk();
        checkCategorySelection(category);
        emit completeChanged();
        dlg->close();
    });
    dlg->show();
}

bool WizardPagePartDetails::validatePage()
{
    constexpr int maxDescriptionLength = 250; // limit of the InvenTree API
    if (partDescription().length() > maxDescriptionLength) {
        QMessageBox::warning(this, tr("Description"),
                             tr("The description is too long: %1 characters, the maximum is %2.")
                                 .arg(partDescription().length()).arg(maxDescriptionLength));
        ui->textEditDescription->setFocus();
        return false;
    }
    return isComplete() && checkIpn();
}

// Looks for existing parts with the same IPN, returns true if the import can continue
bool WizardPagePartDetails::checkIpn()
{
    constexpr int timeoutMs = 10000;

    const QString ipn = partIpn();
    if (ipn.isEmpty())
        return true;

    QString error = tr("The InvenTree server did not respond in time.");
    QStringList existingParts;
    int existingCount = 0;

    QEventLoop loop;
    const auto listConnection = connect(m_partApi, &InvenTree::PartApi::partListSignal, &loop,
                                        [&](InvenTree::PaginatedPartList summary) {
        error.clear();
        existingCount = summary.getCount();
        const auto results = summary.getResults();
        for (const auto &part : results)
            existingParts << part.getName();
        loop.quit();
    });
    const auto errorConnection = connect(m_partApi, &InvenTree::PartApi::partListSignalError, &loop,
                                         [&](InvenTree::PaginatedPartList, QNetworkReply::NetworkError, const QString &errorStr) {
        error = errorStr;
        loop.quit();
    });
    QTimer::singleShot(timeoutMs, &loop, &QEventLoop::quit);

    setCursor(Qt::WaitCursor);
    m_partApi->partList(5, InvenTree::OptionalParam<QString>(ipn));
    loop.exec(QEventLoop::ExcludeUserInputEvents);
    unsetCursor();
    disconnect(listConnection);
    disconnect(errorConnection);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("IPN check"), tr("Could not check the IPN in InvenTree:\n%1").arg(error));
        return false;
    }
    if (existingCount == 0)
        return true;

    if (existingCount > existingParts.count())
        existingParts << QStringLiteral("...");
    const auto answer = QMessageBox::question(
        this, tr("IPN check"),
        tr("The %1 IPN is already used in InvenTree by:\n%2\n\nDo you want to continue with this IPN?")
            .arg(ipn, existingParts.join('\n')),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes)
        return true;

    ui->lineEditIPN->setFocus();
    ui->lineEditIPN->selectAll();
    return false;
}

bool WizardPagePartDetails::isComplete() const
{
    if (partName().isEmpty())
        return false;

    return m_invenTreeTargetCategoryPk != -1 || m_wizard->m_selectedPart.existingPk() != 0;
}

void WizardPagePartDetails::setPartImage(const QImage &image)
{
    m_wizard->m_selectedPart.setImage(image);
    ui->widgetPartImage->setImage(image);
    ui->toolButtonCropImage->setEnabled(!image.isNull());
}

void WizardPagePartDetails::leaveCropMode()
{
    // uncheck without applying the crop
    const QSignalBlocker blocker(ui->toolButtonCropImage);
    ui->toolButtonCropImage->setChecked(false);
    ui->toolButtonCropImage->setToolTip(tr("Crop image"));
    ui->toolButtonCancelCrop->setVisible(false);
    ui->toolButtonReplaceImage->setEnabled(true);
    ui->widgetPartImage->setCropMode(false);
}

void WizardPagePartDetails::on_toolButtonCropImage_toggled(bool checked)
{
    if (checked) {
        ui->widgetPartImage->setCropMode(true);
        ui->toolButtonCropImage->setToolTip(tr("Apply crop"));
        ui->toolButtonCancelCrop->setVisible(true);
        ui->toolButtonReplaceImage->setEnabled(false);
        return;
    }

    // second press applies the crop
    const QImage cropped = ui->widgetPartImage->croppedImage();
    const bool changed = ui->widgetPartImage->cropRect() != ui->widgetPartImage->image().rect();
    leaveCropMode();
    if (changed && !cropped.isNull())
        setPartImage(cropped);
}

void WizardPagePartDetails::on_toolButtonCancelCrop_clicked()
{
    leaveCropMode();
}

void WizardPagePartDetails::on_toolButtonReplaceImage_clicked()
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("WizardPagePartDetails"));
    const QString lastDir = settings.value(QStringLiteral("lastImageDir"),
                                           QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)).toString();

    QStringList filters;
    for (const QByteArray &format : QImageReader::supportedImageFormats())
        filters << QStringLiteral("*.") + QString::fromLatin1(format);
    const QString fileName = QFileDialog::getOpenFileName(
        this, tr("Select image"), lastDir,
        tr("Images (%1)").arg(filters.join(' ')) + QStringLiteral(";;") + tr("All files (*)"));
    if (fileName.isEmpty())
        return;

    settings.setValue(QStringLiteral("lastImageDir"), QFileInfo(fileName).absolutePath());
    settings.endGroup();

    QImageReader reader(fileName);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        QMessageBox::warning(this, tr("Select image"),
                             tr("Could not load the image: %1").arg(reader.errorString()));
        return;
    }
    setPartImage(image);
}

void WizardPagePartDetails::on_toolButtonSelectInvenTreeManufacturer_clicked()
{
    auto companySelectDialog = new DialogSelectInvenTreeCompany(m_wizard->companyApi(), this);
    connect(companySelectDialog, &DialogSelectInvenTreeCompany::companySelected, this, [=](int pk, const QString &name) {
        m_invenTreeManufacturerPk = pk;
        ui->labelInvenTreeManufacturerName->setText(name);
    });

    companySelectDialog->listOnlyManufacturers(true);
    companySelectDialog->show();
    companySelectDialog->update();
}
