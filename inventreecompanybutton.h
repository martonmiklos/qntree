#pragma once

#include <QPushButton>

namespace InvenTree {
class CompanyApi;
class Company;
}

// Push button showing an InvenTree company ("InvenTree supplier #12 Name").
// Clicking it opens the company selection dialog; the dialog's filter is
// pre-filled with the default filter text while no company is selected.
class InvenTreeCompanyButton : public QPushButton
{
    Q_OBJECT
public:
    explicit InvenTreeCompanyButton(QWidget *parent = nullptr);

    void setCompanyApi(InvenTree::CompanyApi *api);

    // text put into the dialog's filter when no company is selected yet
    void setDefaultFilter(const QString &filter);

    // pk <= 0 means no company; an empty name is resolved through the API
    void setCompany(int pk, const QString &name);
    int companyPk() const { return m_pk; }
    QString companyName() const { return m_name; }

signals:
    void companyChanged(int pk, const QString &name);

private slots:
    void selectCompany();
    void companyRetrieved(const InvenTree::Company &company);

private:
    void updateText();

    InvenTree::CompanyApi *m_api = nullptr;
    QString m_defaultFilter;
    int m_pk = 0;
    QString m_name;
};
