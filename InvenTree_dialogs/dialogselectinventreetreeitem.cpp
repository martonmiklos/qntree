#include "dialogselectinventreetreeitem.h"

#include "InvenTree_dialogs/inventreetreemodel.h"
#include "inventreepathlineedit.h"

#include <QGridLayout>
#include <QLabel>
#include <QMessageBox>
#include <QTreeView>

DialogSelectInvenTreeTreeItem::DialogSelectInvenTreeTreeItem(InvenTreeTreeModel *model,
                                                             InventreePathLineEdit *lineEdit,
                                                             const QString &settingsGroup,
                                                             int selectedPk,
                                                             QWidget *parent)
    : QDialog(parent),
    m_model(model),
    m_lineEdit(lineEdit),
    m_settingsGroup(settingsGroup)
{
    setAttribute(Qt::WA_DeleteOnClose);
    resize(800, 600);

    m_model->setParent(this);

    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_model);

    m_labelError = new QLabel(this);

    auto layout = new QGridLayout(this);
    layout->addWidget(m_lineEdit, 0, 0);
    layout->addWidget(m_treeView, 1, 0);
    layout->addWidget(m_labelError, 2, 0);

    connect(m_treeView, &QTreeView::doubleClicked, this, &DialogSelectInvenTreeTreeItem::chooseItem);

    connect(m_model, &InvenTreeTreeModel::requestExpand, m_treeView, [this](const QModelIndex &index) {
        m_treeView->setExpanded(index, true);
    });
    connect(m_model, &InvenTreeTreeModel::requestSelection, m_treeView, [this](const QModelIndex &index) {
        m_treeView->setCurrentIndex(index);
        m_treeView->scrollTo(index);
        if (m_pkToAcceptWhenShown != -1 && pkOfIndex(index) == m_pkToAcceptWhenShown) {
            m_pkToAcceptWhenShown = -1;
            chooseItem(index);
        }
    });
    connect(m_model, &InvenTreeTreeModel::dataFetched, m_labelError, &QLabel::clear);
    connect(m_model, &InvenTreeTreeModel::fetchFailed, m_labelError, &QLabel::setText);

    connect(m_lineEdit, &InventreePathLineEdit::itemSelected, this, [this](quint32 pk) {
        m_pkToAcceptWhenShown = -1;
        m_model->setSelectedPk(pk);
    });

    // Enter on a completion: choose the item as if it was double clicked in the tree.
    // The tree is populated asynchronously, so the choice is finished when the model selects the item.
    connect(m_lineEdit, &InventreePathLineEdit::itemAccepted, this, [this](quint32 pk) {
        m_pkToAcceptWhenShown = pk;
        const auto current = m_treeView->currentIndex();
        if (current.isValid() && pkOfIndex(current) == int(pk)) {
            m_pkToAcceptWhenShown = -1;
            chooseItem(current);
        }
    });

    m_settings.beginGroup(m_settingsGroup);
    restoreGeometry(m_settings.value("geometry").toByteArray());
    m_settings.endGroup();

    if (selectedPk != 0)
        m_model->setSelectedPk(selectedPk);
}

DialogSelectInvenTreeTreeItem::~DialogSelectInvenTreeTreeItem()
{
    m_settings.beginGroup(m_settingsGroup);
    m_settings.setValue("geometry", saveGeometry());
    m_settings.endGroup();
}

void DialogSelectInvenTreeTreeItem::setFilterForNonStructural(bool newFilterForNonStructural)
{
    m_filterForNonStructural = newFilterForNonStructural;
}

int DialogSelectInvenTreeTreeItem::pkOfIndex(const QModelIndex &index) const
{
    return m_model->data(index, InvenTreeTreeModel::PkRole).toInt();
}

void DialogSelectInvenTreeTreeItem::chooseItem(const QModelIndex &index)
{
    if (!index.isValid())
        return;

    if (m_filterForNonStructural && m_model->data(index, InvenTreeTreeModel::IsStructuralRole).toBool()) {
        QMessageBox::warning(this, tr("Unable to select"),
                             structuralItemWarning(m_model->data(index, Qt::DisplayRole).toString()));
        return;
    }
    itemChosen(index);
}
