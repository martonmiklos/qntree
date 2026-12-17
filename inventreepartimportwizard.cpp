#include "inventreepartimportwizard.h"
#include "ui_inventreepartimportwizard.h"

#include "ui_wizardpagepartdetails.h"
#include "ui_wizardpagestockandpricing.h"
#include "ui_wizardpagesupplierdataenter.h"
#include "wizard/wizardpagesummary.h"
#include "wizard/wizardpagesupplierdataenter.h"
#include "wizard/wizardpagestockandpricing.h"
#include "wizard/wizardpagepartdetails.h"
#include "wizard/wizardpageinventreesyncstatus.h"
#include "wizard/wizardpageattachments.h"
#include "wizard/wizardpagepartparameters.h"
#include "wizard/wizardpagesupplierdataenter.h"
#include "supplier/supplierregistry.h"
#include "wizard/stocklinewidget.h"
#include "wizard/wizardpagestockandpricing.h"
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTemporaryFile>
#include <QDir>

InvenTreePartImportWizard::InvenTreePartImportWizard(InvenTree::PartApi *api,
                                                     InvenTree::StockApi *stockApi,
                                                     InvenTree::CurrencyApi *currencyApi,
                                                     InvenTree::CompanyApi *companyApi,
                                                     InvenTree::AttachmentApi *attachmentApi,
                                                     QWidget *parent)
    : QWizard(parent),
    ui(new Ui::InvenTreePartImportWizard),
    m_partApi(api),
    m_stockApi(stockApi),
    m_currencyApi(currencyApi),
    m_companyApi(companyApi),
    m_attachmentApi(attachmentApi)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    m_startPage = new WizardPageSupplierDataEnter(this);
    setPage(SupplierDataEnter, m_startPage);
    m_wizardPages.append(m_startPage);

    m_partSelectionModePage = new WizardPageSelectPartCreationMode(this);
    setPage(PartCreationMode, m_partSelectionModePage);
    m_wizardPages.append(m_partSelectionModePage);

    m_partDetailsPage = new WizardPagePartDetails(m_partApi, this);
    setPage(NewPartSupplierDataReview, m_partDetailsPage);
    m_wizardPages.append(m_partDetailsPage);

    m_partParametersPage = new WizardPagePartParameters(this);
    setPage(ParameterMapping, m_partParametersPage);
    m_wizardPages.append(m_partParametersPage);

    m_stockAndPricingPage = new WizardPageStockAndPricing(this);
    setPage(StockAndPricing, m_stockAndPricingPage);
    m_wizardPages.append(m_stockAndPricingPage);

    m_attachmentsPage = new WizardPageAttachments(this);
    setPage(Attachments, m_attachmentsPage);
    m_wizardPages.append(m_attachmentsPage);

    m_summaryPage = new WizardPageSummary(this);
    setPage(Summary, m_summaryPage);
    m_wizardPages.append(m_summaryPage);

    m_uploadPage = new WizardPageInvenTreeSyncStatus(this);
    setPage(UploadPage, m_uploadPage);
    m_wizardPages.append(m_uploadPage);

    m_settings.beginGroup("InvenTreePartImportWizard");
    restoreGeometry(m_settings.value("geometry").toByteArray());
    m_settings.endGroup();

    m_networkAccessManager = new QNetworkAccessManager(this);

    m_uploadTempFile = new QFile(this);
    connect(this, &InvenTreePartImportWizard::uploadStateChanged, m_uploadPage, &WizardPageInvenTreeSyncStatus::stateChanged);
    connect(this, &InvenTreePartImportWizard::uploadStateFailed, m_uploadPage, &WizardPageInvenTreeSyncStatus::stateError);
}

InvenTreePartImportWizard::~InvenTreePartImportWizard()
{
    for (auto page : std::as_const(m_wizardPages)) {
        page->saveSettings();
    }
    m_settings.beginGroup("InvenTreePartImportWizard");
    m_settings.setValue("geometry", saveGeometry());
    m_settings.endGroup();
    delete ui;
}

void InvenTreePartImportWizard::setSelectedPart(SupplierPart &part)
{
    m_selectedPart = part;
    m_partDetailsPage->supplierPartChanged();
}

InvenTree::PartApi *InvenTreePartImportWizard::partApi() const
{
    return m_partApi;
}

InvenTree::StockApi *InvenTreePartImportWizard::stockApi() const
{
    return m_stockApi;
}

InvenTree::CurrencyApi *InvenTreePartImportWizard::currencyApi() const
{
    return m_currencyApi;
}

InvenTree::AttachmentApi *InvenTreePartImportWizard::attachmentApi() const
{
    return m_attachmentApi;
}

void InvenTreePartImportWizard::initNewInvenTreePart(InvenTree::Part *part)
{
    /*        part = Part.create(inventree_api, {
            'name': name,
            'description': description,
            'category': category_id,
            'keywords': keywords,
            'revision': revision,
            'IPN': ipn,
            'active': True,
            'virtual': False,
            'component': True,
            'purchaseable': True,
        })*/

    part->fromJson(QString()); // reset all fields
    part->setName(m_partDetailsPage->partName());
    part->setDescription(m_partDetailsPage->partDescription());
    part->setCategory(m_partDetailsPage->invenTreeTargetCategoryPk());
    part->setKeywords(m_partDetailsPage->ui->lineEditKeyWords->text());
    part->setRevision(m_partDetailsPage->ui->lineEditRevision->text());
    part->setIpn(m_partDetailsPage->partIpn());
    part->setActive(true);
    part->setComponent(true);
    part->setPurchaseable(true);
}

void InvenTreePartImportWizard::initNewManufacturerPart(int partPk, InvenTree::ManufacturerPart *mfrPart)
{/*
    part_id=part_pk,
    manufacturer_name=manufacturer_name,
    manufacturer_mpn=manufacturer_mpn,
    datasheet=inventree_part['datasheet'],
    description=inventree_part['description'],
*/
    mfrPart->setPart(partPk);
    mfrPart->setManufacturer(m_partDetailsPage->m_invenTreeManufacturerPk);
    mfrPart->setMpn(m_selectedPart.mpn());
    mfrPart->setDescription(m_selectedPart.description());
}

void InvenTreePartImportWizard::initNewManufacturerCompany(InvenTree::Company *mfr)
{
    mfr->setActive(true);
    mfr->setIsManufacturer(true);
    mfr->setIsSupplier(false);
    mfr->setIsCustomer(false);
    mfr->setName(m_partDetailsPage->ui->labelSupplierManufacturerName->text());
}

void InvenTreePartImportWizard::initNewSupplierPart(int partPk, int mfrPart, InvenTree::SupplierPart *supplierPart)
{
    supplierPart->setManufacturerPart(mfrPart);
    supplierPart->setPart(partPk);
    supplierPart->setSku(m_partDetailsPage->ui->lineEditSupplierPn->text());
    supplierPart->setMpn(m_partDetailsPage->ui->lineEditMpn->text());
    supplierPart->setDescription(m_selectedPart.description());
    supplierPart->setLink(m_selectedPart.supplierLink());
    supplierPart->setSupplier(SupplierRegistry::instance()->getSupplierByUId(m_startPage->ui->comboBoxSupplier->currentData().toString())->invenTreeId());
}

void InvenTreePartImportWizard::initStockItems(int partPk, QList<InvenTree::StockItem> *items, int *defaultLocationId)
{
    if (m_partSelectionModePage->onlyStockAddSelected()) {
        InvenTree::StockItem siOut;
        m_partSelectionModePage->initStockItem(&siOut);
        items->append(siOut);
    } else {
        for (auto &sl : m_stockAndPricingPage->m_stockLines) {
            if (sl->create()) {
                InvenTree::StockItem siOut;
                siOut.setPart(partPk);
                siOut.setLocation(sl->selectedLocationPk());
                siOut.setQuantity(sl->quantity());
                siOut.setNotes(sl->m_notes);
                items->append(siOut);

                if (sl->isDefaultLocation() && defaultLocationId)
                    *defaultLocationId = sl->selectedLocationPk();
            }
        }
    }
}

/*void InvenTreePartImportWizard::initParameterList(int partPk, QList<InvenTree::PartParameter> *params)
{
    m_partParametersPage->m_propertyModel->initParameterList(partPk, params);
} FIXME */

void InvenTreePartImportWizard::initPriceBreaks(int partPk, QList<InvenTree::SupplierPriceBreak> *breaks)
{
    if (m_stockAndPricingPage->ui->checkBoxSavePriceBreaks->isChecked()) {
        for (const auto &pr : m_selectedPart.priceRanges()) {
            InvenTree::SupplierPriceBreak pbr;
            pbr.setPart(partPk);
            pbr.setSupplier(SupplierRegistry::instance()->getSupplierByUId(m_startPage->ui->comboBoxSupplier->currentData().toString())->invenTreeId());
            pbr.setPrice(QString::number(pr.price));
            pbr.setQuantity(pr.qtyMin);
            breaks->append(pbr);
        }
    }
}

void InvenTreePartImportWizard::initAttachments(int partPk, QList<InvenTree::Attachment> *as)
{
    for (const auto &a : m_selectedPart.attachments()) {
        if (!a.upload)
            continue;
        InvenTree::Attachment ao;
        ao.setComment(a.comment);
        ao.setLink(a.url.toString());
        ao.setFilename(a.filename());
        ao.setModelId(partPk);
        as->append(ao);
    }
}

int InvenTreePartImportWizard::currentSupplierDbId() const
{
    return m_startPage->selectedSupplier()->getId();
}

int InvenTreePartImportWizard::targetCategoryDefaultLocationPk() const
{
    return m_partDetailsPage ? m_partDetailsPage->invenTreeTargetCategoryDefaultLocationPk() : -1;
}

InvenTree::CompanyApi *InvenTreePartImportWizard::companyApi() const
{
    return m_companyApi;
}

void InvenTreePartImportWizard::on_InvenTreePartImportWizard_currentIdChanged(int newId)
{
    if (newId == SupplierDataEnter) {
        m_startPage->ui->lineEditPartNumber->selectAll();
        m_startPage->ui->lineEditPartNumber->setFocus();
    } else if (newId == NewPartSupplierDataReview) {
        m_partDetailsPage->setSupplierUuid(m_startPage->selectedSupplier()->uid());
        m_partDetailsPage->update();
    } else if (newId == ParameterMapping) {
        m_partDetailsPage->saveMapping();
        m_partParametersPage->update();
    } else if (newId == Attachments) {
        m_attachmentsPage->update();
    } else if (newId == Summary) {
        m_summaryPage->update();
    } else if (newId == UploadPage) {
        m_addOnlyStockItem = m_partSelectionModePage->onlyStockAddSelected();
        m_uploadPage->reset();
        startUpload();
    }
}

void InvenTreePartImportWizard::downloadToTempFile(const QString &sourceUrl, const QString &fileName, QObject *context, std::function<void (const QString &, const QString &)> onSuccess, std::function<void (const QString &)> onError)
{
    auto *manager = new QNetworkAccessManager(context);

    QNetworkRequest request(sourceUrl);
    auto *reply = manager->get(request);

    auto tempFilePath = m_uploadTmpDir.path() + QDir::separator() + fileName;

    if (m_uploadTempFile->isOpen())
        m_uploadTempFile->close();

    m_uploadTempFile->setFileName(tempFilePath);
    if (!m_uploadTempFile->open(QFile::WriteOnly | QFile::Truncate)) {
        onError(QStringLiteral("Failed to open temporary file"));
        reply->deleteLater();
        manager->deleteLater();
        return;
    }

    QObject::connect(reply, &QNetworkReply::readyRead, context, [reply, this]() {
        m_uploadTempFile->write(reply->readAll());
    });

    QObject::connect(reply, &QNetworkReply::finished, context, [=]() {
        reply->deleteLater();
        manager->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            m_uploadTempFile->deleteLater();
            onError(reply->errorString());
            return;
        }

        m_uploadTempFile->flush();
        onSuccess(tempFilePath, reply->header(QNetworkRequest::ContentTypeHeader).toString());
    });
}

void InvenTreePartImportWizard::startUpload()
{
    m_uploadState = Idle;
    m_uploadedStockItemPk = -1;
    if (m_addOnlyStockItem) {
        m_uploadPart.setPk(m_partSelectionModePage->selectedTargetPart());
        createStockItems();
    } else {
        initNewInvenTreePart(&m_uploadPart);
        advanceUploadState(CreatePart);
        connect(partApi(), &InvenTree::PartApi::partCreateSignal, this, &InvenTreePartImportWizard::partCreated);
        connect(partApi(), &InvenTree::PartApi::partCreateSignalError, this, &InvenTreePartImportWizard::partCreateError);

        partApi()->partCreate(m_uploadPart);
    }
}

QSet<InvenTreePartImportWizard::UploadState> InvenTreePartImportWizard::plannedUploadStates()
{
    QSet<UploadState> states;

    QList<InvenTree::StockItem> stockItems;
    initStockItems(0, &stockItems);
    if (!stockItems.isEmpty())
        states << AddStockItems;

    if (m_partSelectionModePage->onlyStockAddSelected())
        return states;

    states << CreatePart << CreateManufacturerPart << CreateSupplierPart
           << SetDefaultSupplierPart;

    if (!m_selectedPart.image().isNull())
        states << UploadPartImage;

    // CreateParameters is not implemented yet, so it is never executed

    QList<InvenTree::SupplierPriceBreak> priceBreaks;
    initPriceBreaks(0, &priceBreaks);
    if (!priceBreaks.isEmpty())
        states << SetupSuppliersAndPricing;

    QList<InvenTree::Attachment> attachments;
    initAttachments(0, &attachments);
    if (!attachments.isEmpty())
        states << UploadFiles;

    return states;
}

void InvenTreePartImportWizard::advanceUploadState(UploadState newState)
{
    const auto oldState = m_uploadState;
    m_uploadState = newState;
    emit uploadStateChanged(oldState, newState);
}

quint32 InvenTreePartImportWizard::uploadedPartPk() const
{
    return m_uploadPart.getPk();
}

int InvenTreePartImportWizard::uploadedStockItemPk() const
{
    return m_uploadedStockItemPk;
}

void InvenTreePartImportWizard::partCreateError(InvenTree::Part , QNetworkReply::NetworkError, const QString &error_str)
{
    disconnect(partApi(), nullptr, this, nullptr);
    emit uploadStateFailed(CreatePart, error_str);
}

void InvenTreePartImportWizard::createManufacturerPart()
{
    connect(companyApi(), &InvenTree::CompanyApi::companyPartManufacturerCreateSignal, this, &InvenTreePartImportWizard::mfrPartCreated);
    connect(companyApi(), &InvenTree::CompanyApi::companyPartManufacturerCreateSignalError, this, &InvenTreePartImportWizard::mfrPartCreateError);

    companyApi()->companyPartManufacturerCreate(m_uploadMfrPart);
}

void InvenTreePartImportWizard::partCreated(InvenTree::Part summary)
{
    disconnect(partApi(), &InvenTree::PartApi::partCreateSignal, this, &InvenTreePartImportWizard::partCreated);
    advanceUploadState(CreateManufacturerPart);

    m_uploadPart = summary;
    initNewManufacturerPart(summary.getPk(), &m_uploadMfrPart);

    if (m_uploadMfrPart.getManufacturer() == -1) {
        // Manufacturer needs to be created first
        connect(companyApi(), &InvenTree::CompanyApi::companyCreateSignal, this, &InvenTreePartImportWizard::mfrCompanyCreated);
        connect(companyApi(), &InvenTree::CompanyApi::companyCreateSignalError, this, &InvenTreePartImportWizard::mfrCompanyCreateError);

        InvenTree::Company manufacturer;
        initNewManufacturerCompany(&manufacturer);
        companyApi()->companyCreate(manufacturer);
    } else {
        createManufacturerPart();
    }
}


void InvenTreePartImportWizard::mfrCompanyCreateError(InvenTree::Company summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(companyApi(), &InvenTree::CompanyApi::companyPartManufacturerCreateSignalError, this, &InvenTreePartImportWizard::mfrPartCreateError);
    emit uploadStateFailed(CreateManufacturerPart, error_str);
}

void InvenTreePartImportWizard::mfrCompanyCreated(InvenTree::Company summary)
{
    disconnect(companyApi(), nullptr, this, nullptr);
    m_uploadMfrPart.setManufacturer(summary.getPk());
    createManufacturerPart();
}

void InvenTreePartImportWizard::mfrPartCreateError(InvenTree::ManufacturerPart summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(companyApi(), &InvenTree::CompanyApi::companyPartManufacturerCreateSignalError, this, &InvenTreePartImportWizard::mfrPartCreateError);
    emit uploadStateFailed(CreateManufacturerPart, error_str);
}

void InvenTreePartImportWizard::mfrPartCreated(InvenTree::ManufacturerPart summary)
{
    disconnect(companyApi(), nullptr, this, nullptr);
    advanceUploadState(CreateSupplierPart);

    initNewSupplierPart(m_uploadPart.getPk(), summary.getPk(), &m_uploadSupplierPart);

    connect(companyApi(), &InvenTree::CompanyApi::companyPartCreateSignal, this, &InvenTreePartImportWizard::supplierPartCreated);
    connect(companyApi(), &InvenTree::CompanyApi::companyPartCreateSignalError, this, &InvenTreePartImportWizard::supplierPartCreateError);

    companyApi()->companyPartCreate(m_uploadSupplierPart);
}

void InvenTreePartImportWizard::supplierPartCreateError(InvenTree::SupplierPart summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(companyApi(), nullptr, this, nullptr);
    emit uploadStateFailed(CreateSupplierPart, error_str);
}

void InvenTreePartImportWizard::supplierPartCreated(InvenTree::SupplierPart summary)
{
    disconnect(companyApi(), nullptr, this, nullptr);
    advanceUploadState(SetDefaultSupplierPart);

    m_uploadPart.setDefaultSupplier(summary.getPk());

    connect(partApi(), &InvenTree::PartApi::partUpdateSignal, this, &InvenTreePartImportWizard::partUpdated);
    connect(partApi(), &InvenTree::PartApi::partUpdateSignalError, this, &InvenTreePartImportWizard::partUpdateError);

    partApi()->partUpdate(m_uploadPart.getPk(), m_uploadPart);
}

void InvenTreePartImportWizard::partUpdateError(InvenTree::Part summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(partApi(), nullptr, this, nullptr);
    emit uploadStateFailed(SetDefaultSupplierPart, error_str);
}

void InvenTreePartImportWizard::partUpdated(InvenTree::Part summary)
{
    Q_UNUSED(summary)
    disconnect(partApi(), nullptr, this, nullptr);

    if (m_selectedPart.image().isNull()) {
        // the supplier did not provide an image -> nothing to upload
        createStockItems();
        return;
    }

    advanceUploadState(UploadPartImage);

    InvenTree::HttpFileElement image;
    QTemporaryFile localFile(m_uploadTmpDir.path() + "/XXXXXX.png");
    if (!localFile.open()
        || !m_selectedPart.image().save(&localFile, "PNG")
        || !localFile.flush()
        || localFile.size() == 0) {
        emit uploadStateFailed(UploadPartImage, tr("Failed to save the part image to a temporary file"));
        return;
    }
    image.loadFromFile("image", localFile.fileName(), m_selectedPart.name() + ".png", "image/png");

    connect(partApi(), &InvenTree::PartApi::partPartialUpdateSignal, this, &InvenTreePartImportWizard::imageUploaded);
    connect(partApi(), &InvenTree::PartApi::partPartialUpdateSignalError, this, &InvenTreePartImportWizard::imageUploadError);
    InvenTree::PatchedPart patchedPart;
    patchedPart.setImage(image);
    partApi()->partPartialUpdate(m_uploadPart.getPk(), patchedPart);
}

void InvenTreePartImportWizard::imageUploadError(InvenTree::Part summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(partApi(), nullptr, this, nullptr);
    emit uploadStateFailed(UploadPartImage, error_str);
}

void InvenTreePartImportWizard::createStockItems()
{
    QList<InvenTree::StockItem> items;
    m_defaultLocationId = -1;
    initStockItems(m_uploadPart.getPk(), &items, &m_defaultLocationId);
    if (items.count() == 0) {
        // no stock items to upload
        createParameters();
    } else {
        m_stockItemCreationLeft = items.count();
        connect(stockApi(), &InvenTree::StockApi::stockCreateSignal, this, &InvenTreePartImportWizard::stockItemCreated);
        connect(stockApi(), &InvenTree::StockApi::stockCreateSignalError, this, &InvenTreePartImportWizard::stockItemCreateError);
        advanceUploadState(AddStockItems);
        for (const auto &i : std::as_const(items)) {
            stockApi()->stockCreate(i);
        }
    }
}

void InvenTreePartImportWizard::imageUploaded(InvenTree::Part summary)
{
    Q_UNUSED(summary)
    disconnect(partApi(), nullptr, this, nullptr);

    createStockItems();
}

void InvenTreePartImportWizard::stockItemCreateError(QList<InvenTree::StockItem> summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(stockApi(), nullptr, this, nullptr);
    emit uploadStateFailed(AddStockItems, error_str);
}

void InvenTreePartImportWizard::stockItemCreated(QList<InvenTree::StockItem> summary)
{
    if (!summary.isEmpty())
        m_uploadedStockItemPk = summary.first().getPk();

    m_stockItemCreationLeft--;
    if (m_stockItemCreationLeft == 0) {
        disconnect(stockApi(), nullptr, this, nullptr);
        if (m_addOnlyStockItem) {
            advanceUploadState(Finished);
        } else {
            if (m_defaultLocationId != -1) {
                connect(partApi(), &InvenTree::PartApi::partPartialUpdateSignal, this, &InvenTreePartImportWizard::defaultStockLocationSet);
                connect(partApi(), &InvenTree::PartApi::partPartialUpdateSignalError, this, &InvenTreePartImportWizard::defaultStockLocationSetError);
                InvenTree::PatchedPart p;
                p.setDefaultLocation(m_defaultLocationId);
                partApi()->partPartialUpdate(m_uploadPart.getPk(), InvenTree::OptionalParam<InvenTree::PatchedPart>(p));
            } else {
                createParameters();
            }
        }
    }
}

void InvenTreePartImportWizard::defaultStockLocationSetError(InvenTree::Part summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(partApi(), nullptr, this, nullptr);
    emit uploadStateFailed(AddStockItems, error_str);
}

void InvenTreePartImportWizard::defaultStockLocationSet(InvenTree::Part summary)
{
    Q_UNUSED(summary)
    disconnect(partApi(), nullptr, this, nullptr);
    createParameters();
}

void InvenTreePartImportWizard::createParameters()
{
    /*QList<InvenTree::PartParameter> params;
    initParameterList(m_uploadPart.getPk(), &params);
    if (params.count() && false) {
        advanceUploadState(CreateParameters);
        m_paramsCreationLeft = params.count();
        for (const auto &p : params) {
            // FIXME partApi()->parameter(p);
        }
    } else {*/
    setupPricing();
    //}
}
/*
void InvenTreePartImportWizard::partParameterCreateError(InvenTree::PartParameter summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(partApi(), nullptr, this, nullptr);
    emit uploadStateFailed(CreateParameters, error_str);
}

void InvenTreePartImportWizard::partParameterCreated(InvenTree::PartParameter summary)
{
    m_paramsCreationLeft--;
    if (m_paramsCreationLeft == 0) {
        Q_UNUSED(summary)
        disconnect(partApi(), nullptr, this, nullptr);
        setupPricing();
    }
}*/

void InvenTreePartImportWizard::setupPricing()
{
    advanceUploadState(SetupSuppliersAndPricing);
    QList<InvenTree::SupplierPriceBreak> priceBreaks;
    initPriceBreaks(m_uploadPart.getDefaultSupplier(), &priceBreaks);
    if (priceBreaks.count() > 0) {
        connect(companyApi(), &InvenTree::CompanyApi::companyPriceBreakCreateSignal, this, &InvenTreePartImportWizard::priceBreakCreated);
        connect(companyApi(), &InvenTree::CompanyApi::companyPriceBreakCreateSignalError, this, &InvenTreePartImportWizard::priceBreakCreateError);

        m_priceBreakLeft = priceBreaks.count();
        for (const auto &pb : priceBreaks) {
            companyApi()->companyPriceBreakCreate(pb);
        }
    } else {
        uploadAttachments();
    }
}

void InvenTreePartImportWizard::priceBreakCreateError(InvenTree::SupplierPriceBreak summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(companyApi(), nullptr, this, nullptr);
    emit uploadStateFailed(SetupSuppliersAndPricing, error_str);
}

void InvenTreePartImportWizard::priceBreakCreated(InvenTree::SupplierPriceBreak summary)
{
    m_priceBreakLeft--;
    if (m_priceBreakLeft == 0) {
        Q_UNUSED(summary)
        disconnect(companyApi(), nullptr, this, nullptr);
        uploadAttachments();
    }
}

void InvenTreePartImportWizard::uploadAttachments()
{
    m_uploadAttachments.clear();
    initAttachments(m_uploadPart.getPk(), &m_uploadAttachments);
    if (m_uploadAttachments.size() == 0) {
        advanceUploadState(Finished);
    } else {
        connect(attachmentApi(), &InvenTree::AttachmentApi::attachmentCreateSignal, this, &InvenTreePartImportWizard::attachmentCreated);
        connect(attachmentApi(), &InvenTree::AttachmentApi::attachmentCreateSignalError, this, &InvenTreePartImportWizard::attachmentCreateError);
        m_attachmentsLeft = m_uploadAttachments.size();
        advanceUploadState(UploadFiles);
        for (auto &a : m_uploadAttachments) {
            downloadToTempFile(a.getLink(), a.getFilename(), this,
                               [=] (const QString &localPath, const QString &mime) {
                                   QList<InvenTree::HttpFileElement> files;
                                   InvenTree::HttpFileElement file;
                                   file.loadFromFile("attachment", localPath, a.getFilename(), mime);
                                   files.append(file);
                                   // we need to copy over the attachment as the filename must not be filled
                                   InvenTree::Attachment ac;
                                   ac.setModelId(a.getModelId());
                                   InvenTree::AttachmentModelTypeEnum t;
                                   t.setValue(InvenTree::AttachmentModelTypeEnum::eAttachmentModelTypeEnum::PART);
                                   ac.setModelType(t);
                                   ac.setAttachment(file);
                                   attachmentApi()->attachmentCreate(ac);
                               },
                               [=] (const QString & errorString) {
                                   emit uploadStateFailed(UploadFiles, errorString);
                               });
        }
    }
}

void InvenTreePartImportWizard::attachmentCreateError(InvenTree::Attachment summary, QNetworkReply::NetworkError error_type, const QString &error_str)
{
    Q_UNUSED(summary)
    Q_UNUSED(error_type)
    disconnect(attachmentApi(), nullptr, this, nullptr);
    emit uploadStateFailed(UploadFiles, error_str);
}

void InvenTreePartImportWizard::attachmentCreated(InvenTree::Attachment summary)
{
    m_attachmentsLeft--;
    if (m_attachmentsLeft == 0) {
        Q_UNUSED(summary)
        disconnect(attachmentApi(), nullptr, this, nullptr);
        advanceUploadState(Finished);
    }
}
