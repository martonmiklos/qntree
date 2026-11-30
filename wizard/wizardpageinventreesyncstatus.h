#pragma once

#include "inventreepartimportwizard.h"
#include "inventreepartimportwizardpage.h"
#include "qlabel.h"
#include <QWizardPage>

namespace Ui {
class WizardPageInvenTreeSyncStatus;
}

class WizardPageInvenTreeSyncStatus : public InvenTreePartImportWizardPage
{
    Q_OBJECT

public:
    explicit WizardPageInvenTreeSyncStatus(InvenTreePartImportWizard *parent = nullptr);
    ~WizardPageInvenTreeSyncStatus();
    bool isComplete() const override;
    void reset();

private:
    Ui::WizardPageInvenTreeSyncStatus *ui;
    bool m_completed = false;
    QMap<InvenTreePartImportWizard::UploadState, QLabel*> m_resultLabelMap;
    void setStateRowVisible(QLabel *statusLabel, bool visible);

public slots:
    void stateChanged(InvenTreePartImportWizard::UploadState old, InvenTreePartImportWizard::UploadState newState);
    void stateError(InvenTreePartImportWizard::UploadState old, const QString &error);
};


