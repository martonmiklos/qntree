#include "wizardpagesupplierdataenter.h"
#include "ui_wizardpagesupplierdataenter.h"

#include <QGuiApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QMimeData>
#include <QRegularExpression>
#include <QThread>

#include "wizardpagestockandpricing.h"
#include "tmescandataextractor.h"
#include "wurthscandataextractor.h"

#include "../supplier/supplierregistry.h"
#include "../supplier/supplierpart.h"
#include "../supplier/suppliers/suppliersettingsdialog.h"
#include "../inventreeconnectionchecker.h"
#include "../inventreesettingsdialog.h"

WizardPageSupplierDataEnter::WizardPageSupplierDataEnter(InvenTreePartImportWizard *parent)
    : InvenTreePartImportWizardPage(parent)
    , ui(new Ui::WizardPageSupplierDataEnter)
{
    m_wizard = static_cast<InvenTreePartImportWizard*>(parent);
    ui->setupUi(this);
    for (const auto &supplierData : SupplierRegistry::instance()->getSuppliersDisplayInfo()) {
        ui->comboBoxSupplier->addItem(supplierData.first, supplierData.second);
    }

    /*QClipboard *clipboard = QGuiApplication::clipboard();
    if (clipboard->mimeData()->hasText()) {
        auto clipText = clipboard->text();
        if (clipText.length() < 20)
            ui->lineEditPartNumber->setText(clipText);
    }*/
}

WizardPageSupplierDataEnter::~WizardPageSupplierDataEnter()
{
    m_supplierPartRetriveFailed = true;
    delete ui;
}

void WizardPageSupplierDataEnter::on_lineEditPartNumber_textChanged(const QString &arg1)
{
    Q_UNUSED(arg1)
    emit completeChanged();
}

bool WizardPageSupplierDataEnter::isComplete() const
{
    return !ui->lineEditPartNumber->text().isEmpty() && ui->comboBoxSupplier->currentIndex() != -1;
}

bool WizardPageSupplierDataEnter::validatePage()
{
    if (!ensureInvenTreeConnection())
        return false;

    m_selectedSupplier = SupplierRegistry::instance()->getSupplierByUId(ui->comboBoxSupplier->currentData().toString());
    if (!m_selectedSupplier || !ensureSupplierConfigured(m_selectedSupplier))
        return false;

    QString scannedData = ui->lineEditPartNumber->text().trimmed();
    qreal scannedQuantity = 0;
    bool hasScannedQuantity = false;

    QString partnumber = scannedData;

    if (TMEScanDataExtractor::extractData(scannedData, scannedQuantity, partnumber) ||
        WurthScanDataExtractor::extractData(scannedData, scannedQuantity, partnumber)) {
        hasScannedQuantity = true;
    }

    const QMetaObject::Connection supplierPartQuery = connect(m_selectedSupplier, &AbstractSupplier::supplierPartRetrived, this, [=](SupplierPart &part) {
        m_partDataRetrived = true;
        m_wizard->setSelectedPart(part);
        if (hasScannedQuantity) {
            m_wizard->m_selectedPart.setQuantity(scannedQuantity);
            m_wizard->m_partSelectionModePage->setQuantity(scannedQuantity);
        }
    });

    const QMetaObject::Connection supplierPartNotFound = connect(m_selectedSupplier, &AbstractSupplier::partNotFound, this, [=]() {
        ui->labelMessage->setText(tr("The searched part not found at the supplier"));
        ui->lineEditPartNumber->setFocus();
        ui->lineEditPartNumber->selectAll();
        m_supplierPartRetriveFailed = true;
    });

    const QMetaObject::Connection supplierPartError = connect(m_selectedSupplier, &AbstractSupplier::error, this, [=](const QString &error) {
        ui->labelMessage->setText(tr("Search error: %1").arg(error));
         m_supplierPartRetriveFailed = true;
    });

    m_supplierPartRetriveFailed = false;
    m_partDataRetrived = false;
    m_selectedSupplier->retrivePart(partnumber);

    const QMetaObject::Connection currencyQuery = connect(m_wizard->currencyApi(), &InvenTree::CurrencyApi::currencyExchangeRetrieveSignal, this, [=](InvenTree::CurrencyExchange summary) {
        // TODO
        m_currenciesRetrived = true;
    });
    m_currenciesRetrived = false;
    m_wizard->currencyApi()->currencyExchangeRetrieve();

    int counter = 0, dotCounter = 0;
    ui->labelMessage->setText(tr("Keep calm retriving data"));
    while (!m_partDataRetrived && !m_supplierPartRetriveFailed) {
        if (m_partDataRetrived) {
            return true;
        }

        if (m_supplierPartRetriveFailed) {
            return false;
        }
        QThread::msleep(50);
        QCoreApplication::processEvents();
        counter++;
        if (counter == 1000 / 50) {
            counter = 0;
            dotCounter++;
            if (dotCounter == 4) {
                dotCounter = 1;
            }
            QString dotText;
            for (int i = 0; i<dotCounter; i++)
                dotText.append(".");
            ui->labelMessage->setText(tr("Keep calm retriving data") + dotText);
        }
    }
    disconnect(supplierPartQuery);
    disconnect(supplierPartNotFound);
    disconnect(supplierPartError);
    disconnect(currencyQuery);

    if (m_supplierPartRetriveFailed) {
        return false;
    }

    // Check whether this supplier SKU is already present in InvenTree.
    ui->labelMessage->setText(tr("Check if supplier part with with %1 supplier PN exists").arg(m_wizard->m_selectedPart.name()));
    bool supplierPartCheckFinished = false;
    bool supplierPartExists = false;
    int existingPartPk = -1;
    QString supplierPartCheckError;
    const QMetaObject::Connection partListConnection = connect(m_wizard->companyApi(), &InvenTree::CompanyApi::companyPartListSignal, this,
            [&](InvenTree::PaginatedSupplierPartList summary) {
        const auto results = summary.getResults();
        supplierPartExists = !results.isEmpty();
        if (supplierPartExists) {
            existingPartPk = results.first().getPart();
        }
        supplierPartCheckFinished = true;
    });

    const QMetaObject::Connection partListErrorConnection = connect(m_wizard->companyApi(), &InvenTree::CompanyApi::companyPartListSignalError, this,
            [&](InvenTree::PaginatedSupplierPartList, QNetworkReply::NetworkError, const QString &error) {
        supplierPartCheckError = error;
        supplierPartCheckFinished = true;
    });

    m_wizard->companyApi()->companyPartList(
        1, ::InvenTree::OptionalParam<QString>(), ::InvenTree::OptionalParam<QString>(m_wizard->m_selectedPart.name()),
        ::InvenTree::OptionalParam<bool>(), ::InvenTree::OptionalParam<qint32>(),
        ::InvenTree::OptionalParam<bool>(), ::InvenTree::OptionalParam<qint32>(),
        ::InvenTree::OptionalParam<bool>(), ::InvenTree::OptionalParam<qint32>(),
        ::InvenTree::OptionalParam<bool>(), ::InvenTree::OptionalParam<qint32>(),
        ::InvenTree::OptionalParam<QString>(), ::InvenTree::OptionalParam<qint32>(),
        ::InvenTree::OptionalParam<bool>(), ::InvenTree::OptionalParam<bool>(),
        ::InvenTree::OptionalParam<bool>(), ::InvenTree::OptionalParam<QString>(),
        ::InvenTree::OptionalParam<qint32>(m_wizard->m_startPage->selectedSupplier()->invenTreeId()));

    while (!supplierPartCheckFinished) {
        QThread::msleep(50);
        QCoreApplication::processEvents();
    }
    disconnect(partListConnection);
    disconnect(partListErrorConnection);

    if (!supplierPartCheckError.isEmpty()) {
        ui->labelMessage->setText(tr("Could not check existing supplier parts: %1").arg(supplierPartCheckError));
        return false;
    }
    m_wizard->m_partSelectionModePage->setAddOnlyStockVisible(supplierPartExists);

    if (supplierPartExists && existingPartPk > 0) {
        m_wizard->m_partSelectionModePage->setTargetPart(existingPartPk);
        // set the part or part category's default location as target
        bool partDetailsReceived = false;
        int defaultLocationPk = -1;
        const QMetaObject::Connection partDetailsConnection = connect(m_wizard->partApi(), &InvenTree::PartApi::partRetrieveSignal, this,
                [&](InvenTree::Part part) {
            partDetailsReceived = true;
            if (part.is_default_location_Set())
                defaultLocationPk = part.getDefaultLocation();

            if (defaultLocationPk <= 0 && part.is_category_default_location_Set())
                defaultLocationPk = part.getCategoryDefaultLocation();

            if (part.is_units_Set())
                m_wizard->m_partSelectionModePage->setQuantityUnit(part.getUnits());
            else
                m_wizard->m_partSelectionModePage->setQuantityUnit(tr("pcs."));
        });
        const QMetaObject::Connection partDetailsErrorConnection = connect(m_wizard->partApi(), &InvenTree::PartApi::partRetrieveSignalError, this,
                [&](InvenTree::Part, QNetworkReply::NetworkError, const QString &error) {
            supplierPartCheckError = error;
            partDetailsReceived = true;
        });
        m_wizard->partApi()->partRetrieve(existingPartPk);
        while (!partDetailsReceived) {
            QThread::msleep(50);
            QCoreApplication::processEvents();
        }
        disconnect(partDetailsConnection);
        disconnect(partDetailsErrorConnection);

        if (!supplierPartCheckError.isEmpty()) {
            ui->labelMessage->setText(tr("Could not load the part's default stock location: %1").arg(supplierPartCheckError));
            return false;
        }

        if (defaultLocationPk > 0) {
            bool locationReceived = false;
            const QMetaObject::Connection locationConnection = connect(m_wizard->stockApi(), &InvenTree::StockApi::stockLocationRetrieveSignal, this,
                    [&](InvenTree::Location location) {
                m_wizard->m_stockAndPricingPage->setInitialStockLocation(location);
                QString locationName = location.getName();
                if (!location.getDescription().isEmpty() && location.getDescription() != location.getName())
                    locationName = QString("%1 (%2)").arg(locationName, location.getDescription());

                m_wizard->m_partSelectionModePage->setTargetLocation(defaultLocationPk, locationName, location.getPathstring());
                locationReceived = true;
            });
            const QMetaObject::Connection locationErrorConnection = connect(m_wizard->stockApi(), &InvenTree::StockApi::stockLocationRetrieveSignalError, this,
                    [&](InvenTree::Location, QNetworkReply::NetworkError, const QString &error) {
                supplierPartCheckError = error;
                locationReceived = true;
            });
            m_wizard->stockApi()->stockLocationRetrieve(defaultLocationPk, true);
            while (!locationReceived) {
                QThread::msleep(50);
                QCoreApplication::processEvents();
            }
            disconnect(locationConnection);
            disconnect(locationErrorConnection);
            if (!supplierPartCheckError.isEmpty()) {
                ui->labelMessage->setText(tr("Could not load the default stock location: %1").arg(supplierPartCheckError));
                return false;
            }
        }
    }

    if (m_partDataRetrived) {
        ui->labelMessage->clear();
        m_wizard->m_stockAndPricingPage->resetStockLines(m_wizard->m_selectedPart.quantity());
    }

    return !m_supplierPartRetriveFailed;
}

void WizardPageSupplierDataEnter::update()
{

}

void WizardPageSupplierDataEnter::on_comboBoxSupplier_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    auto selectedSupplier = SupplierRegistry::instance()->getSupplierByUId(ui->comboBoxSupplier->currentData().toString());
    ui->lineEditPartNumber->setMaxLength(selectedSupplier->pnLengthLimit());
}

bool WizardPageSupplierDataEnter::ensureInvenTreeConnection()
{
    InvenTreeConnectionChecker checker;
    forever {
        ui->labelMessage->setText(tr("Checking the InvenTree connection..."));
        QString error;
        const bool ok = checker.checkAndWait(&error);
        ui->labelMessage->clear();
        if (ok)
            return true;

        const auto answer = QMessageBox::question(
            this, tr("InvenTree connection"),
            tr("Could not connect to InvenTree:\n%1\n\nDo you want to open the InvenTree settings?").arg(error),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        if (answer != QMessageBox::Yes)
            return false;

        InventreeSettingsDialog dialog(this);
        if (dialog.exec() != QDialog::Accepted)
            return false;

        // let the API objects pick up the new server URL and token, then check again
        emit m_wizard->invenTreeSettingsChanged();
    }
}

bool WizardPageSupplierDataEnter::ensureSupplierConfigured(AbstractSupplier *supplier)
{
    if (supplier->isConfigured())
        return true;

    const auto missingSettings = [supplier]() {
        QStringList missing;
        if (!supplier->credentialsConfigured())
            missing << tr("API access data");
        if (supplier->invenTreeId() <= 0)
            missing << tr("InvenTree supplier");
        return missing.join(QStringLiteral(", "));
    };

    const auto answer = QMessageBox::question(
        this, tr("Supplier settings"),
        tr("The settings of the %1 supplier are not set yet (missing: %2). Do you want to set them now?")
            .arg(supplier->name(), missingSettings()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (answer != QMessageBox::Yes)
        return false;

    SupplierSettingsDialog *dialog = supplier->createSettingsDialog(m_wizard->companyApi(), this);
    dialog->loadSettings();
    const bool accepted = dialog->exec() == QDialog::Accepted;
    dialog->deleteLater();
    if (!accepted)
        return false;

    if (!supplier->isConfigured()) {
        ui->labelMessage->setText(tr("The settings of the %1 supplier are still incomplete (missing: %2).")
                                      .arg(supplier->name(), missingSettings()));
        return false;
    }
    ui->labelMessage->clear();
    return true;
}

AbstractSupplier *WizardPageSupplierDataEnter::selectedSupplier() const
{
    return m_selectedSupplier;
}

