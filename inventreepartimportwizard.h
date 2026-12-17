#pragma once

#include "gen_src/client/CompanyApi.h"
#include "gen_src/client/PartApi.h"
#include "gen_src/client/StockApi.h"
#include "gen_src/client/AttachmentApi.h"
#include "gen_src/client/CurrencyApi.h"
#include "gen_src/client/Attachment.h"

#include "supplier/supplierpart.h"

#include "wizard/inventreepartimportwizardpage.h"
#include "wizard/models/supplierattachmentsmodel.h"
#include "wizard/wizardpageselectpartcreationmode.h"

#include <QWizard>
#include <QSettings>
#include <QSet>
#include <QTemporaryDir>
#include <QFile>
#include <QNetworkReply>
#include <functional>

namespace Ui {
class InvenTreePartImportWizard;
}

class InvenTreePartImportWizard;
class WizardPageSupplierDataEnter;
class WizardPageStockAndPricing;
class QNetworkAccessManager;
class WizardPagePartDetails;
class WizardPageInvenTreeSyncStatus;
class WizardPagePartParameters;
class WizardPageAttachments;
class WizardPageSummary;
class WizardPageInvenTreeSyncStatus;

class InvenTreePartImportWizard : public QWizard
{
    Q_OBJECT
    friend class InvenTreePartImportWizardPage;
    friend class WizardPagePartParameters;
    friend class WizardPagePartDetails;
    friend class WizardPageSummary;
    friend class WizardPageInvenTreeSyncStatus;
    friend class WizardPageSupplierDataEnter;
    friend class WizardPageAttachments;
    friend class WizardPageStockAndPricing;
public:
    enum PageIndexes {
        SupplierDataEnter,
        PartCreationMode,

        NewPartSupplierDataReview,
        ParameterMapping,
        StockAndPricing,
        Attachments,

        Summary,
        UploadPage
    };
    enum UploadState {
        Idle,
        CreatePart,
        CreateManufacturerPart,
        CreateSupplierPart,
        SetDefaultSupplierPart,
        UploadPartImage,
        AddStockItems,
        CreateParameters,
        SetupSuppliersAndPricing,
        UploadFiles,
        Finished
    };
    explicit InvenTreePartImportWizard(InvenTree::PartApi *api,
                                       InvenTree::StockApi *stockApi,
                                       InvenTree::CurrencyApi *currencyApi,
                                       InvenTree::CompanyApi *companyApi, InvenTree::AttachmentApi *attachmentApi,
                                       QWidget *parent = nullptr);
    ~InvenTreePartImportWizard();
    void setSelectedPart(::SupplierPart & part);

    InvenTree::PartApi *partApi() const;
    InvenTree::StockApi *stockApi() const;
    InvenTree::CurrencyApi *currencyApi() const;
    InvenTree::AttachmentApi *attachmentApi() const;

    void initNewInvenTreePart(InvenTree::Part *part);
    void initNewManufacturerPart(int partPk, InvenTree::ManufacturerPart *mfrPart);
    void initNewManufacturerCompany(InvenTree::Company *mfr);
    void initNewSupplierPart(int partPk, int mfrPart, InvenTree::SupplierPart *part);
    void initStockItems(int partPk, QList<InvenTree::StockItem> *items, int *defaultLocationId = nullptr);
    //void initParameterList(int partPk, QList<InvenTree::PartParameter> *params);
    void initPriceBreaks(int partPk, QList<InvenTree::SupplierPriceBreak> *breaks);
    void initAttachments(int partPk, QList<InvenTree::Attachment> *as);
    int currentSupplierDbId() const;
    int targetCategoryDefaultLocationPk() const;

    InvenTree::CompanyApi *companyApi() const;

    void startUpload();
    quint32 uploadedPartPk() const;
    int uploadedStockItemPk() const;
    QSet<UploadState> plannedUploadStates();

signals:
    void invenTreeSettingsChanged();
    void uploadStateChanged(InvenTreePartImportWizard::UploadState oldState, InvenTreePartImportWizard::UploadState newState);
    void uploadStateFailed(InvenTreePartImportWizard::UploadState state, const QString &error);

protected:
    Ui::InvenTreePartImportWizard *ui;
    ::SupplierPart m_selectedPart;

    WizardPageSupplierDataEnter *m_startPage = nullptr;
    WizardPageSelectPartCreationMode *m_partSelectionModePage = nullptr;
    WizardPagePartDetails *m_partDetailsPage = nullptr;
    WizardPagePartParameters *m_partParametersPage  = nullptr;
    WizardPageStockAndPricing *m_stockAndPricingPage = nullptr;
    WizardPageAttachments *m_attachmentsPage = nullptr;
    WizardPageSummary *m_summaryPage = nullptr;
    WizardPageInvenTreeSyncStatus *m_uploadPage = nullptr;

    QList<InvenTreePartImportWizardPage*> m_wizardPages;

    InvenTree::PartApi *m_partApi = nullptr;
    InvenTree::StockApi *m_stockApi = nullptr;
    InvenTree::CurrencyApi *m_currencyApi = nullptr;
    InvenTree::CompanyApi *m_companyApi = nullptr;
    InvenTree::AttachmentApi *m_attachmentApi = nullptr;

    QSettings m_settings;
    QNetworkAccessManager *m_networkAccessManager = nullptr;

    // Upload state
    QTemporaryDir m_uploadTmpDir;
    QFile *m_uploadTempFile = nullptr;
    InvenTree::Part m_uploadPart;
    InvenTree::SupplierPart m_uploadSupplierPart;
    InvenTree::ManufacturerPart m_uploadMfrPart;
    UploadState m_uploadState = Idle;
    QList<InvenTree::Attachment> m_uploadAttachments;
    int m_stockItemCreationLeft = 0;
    int m_uploadedStockItemPk = -1;
    int m_defaultLocationId = -1;
    int m_paramsCreationLeft = 0;
    int m_priceBreakLeft = 0;
    int m_attachmentsLeft = 0;
    bool m_addOnlyStockItem = false;

private:
    void advanceUploadState(UploadState newState);
    void createParameters();
    void setupPricing();
    void uploadAttachments();

    void downloadToTempFile(const QString &sourceUrl,
                            const QString &fileName,
                            QObject *context,
                            std::function<void(const QString &localFileUrl, const QString &mime)> onSuccess,
                            std::function<void(const QString &error)> onError);
    
    void createManufacturerPart();
    
    void createStockItems();

private slots:
    void on_InvenTreePartImportWizard_currentIdChanged(int newPageId);

    void partCreated(InvenTree::Part summary);
    void partCreateError(InvenTree::Part summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void mfrCompanyCreated(InvenTree::Company summary);
    void mfrCompanyCreateError(InvenTree::Company summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void mfrPartCreated(InvenTree::ManufacturerPart summary);
    void mfrPartCreateError(InvenTree::ManufacturerPart summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void supplierPartCreated(InvenTree::SupplierPart summary);
    void supplierPartCreateError(InvenTree::SupplierPart summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void partUpdated(InvenTree::Part summary);
    void partUpdateError(InvenTree::Part summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void imageUploaded(InvenTree::Part summary);
    void imageUploadError(InvenTree::Part summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void stockItemCreated(QList<InvenTree::StockItem> summary);
    void stockItemCreateError(QList<InvenTree::StockItem> summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void defaultStockLocationSet(InvenTree::Part summary);
    void defaultStockLocationSetError(InvenTree::Part summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    /*void partParameterCreated(InvenTree::PartParameter summary);
    void partParameterCreateError(InvenTree::PartParameter summary, QNetworkReply::NetworkError error_type, const QString &error_str);*/

    void priceBreakCreated(InvenTree::SupplierPriceBreak summary);
    void priceBreakCreateError(InvenTree::SupplierPriceBreak summary, QNetworkReply::NetworkError error_type, const QString &error_str);

    void attachmentCreated(InvenTree::Attachment summary);
    void attachmentCreateError(InvenTree::Attachment summary, QNetworkReply::NetworkError error_type, const QString &error_str);
};
