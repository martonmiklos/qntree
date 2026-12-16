#include "inventreecompanybutton.h"

#include "InvenTree_dialogs/dialogselectinventreecompany.h"
#include "gen_src/client/CompanyApi.h"

InvenTreeCompanyButton::InvenTreeCompanyButton(QWidget *parent)
    : QPushButton(parent)
{
    connect(this, &QPushButton::clicked, this, &InvenTreeCompanyButton::selectCompany);
    updateText();
}

void InvenTreeCompanyButton::setCompanyApi(InvenTree::CompanyApi *api)
{
    if (m_api == api)
        return;
    if (m_api)
        disconnect(m_api, nullptr, this, nullptr);
    m_api = api;
    if (m_api)
        connect(m_api, &InvenTree::CompanyApi::companyRetrieveSignal,
                this, &InvenTreeCompanyButton::companyRetrieved);
    setEnabled(m_api != nullptr);
}

void InvenTreeCompanyButton::setDefaultFilter(const QString &filter)
{
    m_defaultFilter = filter;
}

void InvenTreeCompanyButton::setCompany(int pk, const QString &name)
{
    m_pk = pk > 0 ? pk : 0;
    m_name = m_pk ? name : QString();
    updateText();

    if (m_pk && m_name.isEmpty() && m_api)
        m_api->companyRetrieve(m_pk);
}

void InvenTreeCompanyButton::companyRetrieved(const InvenTree::Company &company)
{
    // the API object is shared: only take the answer for our company
    if (m_pk == 0 || company.getPk() != m_pk || !m_name.isEmpty())
        return;
    m_name = company.getName();
    updateText();
    emit companyChanged(m_pk, m_name);
}

void InvenTreeCompanyButton::updateText()
{
    if (m_pk == 0)
        setText(tr("Select supplier"));
    else
        setText(tr("#%1 %2").arg(m_pk).arg(m_name).trimmed());
}

void InvenTreeCompanyButton::selectCompany()
{
    if (!m_api)
        return;

    auto *dialog = new DialogSelectInvenTreeCompany(m_api, this);
    connect(dialog, &DialogSelectInvenTreeCompany::companySelected, this, [this](int pk, const QString &name) {
        setCompany(pk, name);
        emit companyChanged(m_pk, m_name);
    });

    dialog->listOnlySuppliers();
    if (m_pk == 0)
        dialog->setFilterText(m_defaultFilter);
    dialog->setWindowModality(Qt::WindowModal);
    dialog->show();
    dialog->update();
}
