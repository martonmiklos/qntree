#include "dialogselectinventreecategory.h"

#include "inventreecategorypathlineedit.h"

DialogSelectInvenTreeCategory::DialogSelectInvenTreeCategory(InvenTree::PartApi *api, int selectedPk, QWidget *parent)
    : DialogSelectInvenTreeTreeItem(new InvenTreeCategoryModel(api),
                                    new InventreeCategoryPathLineEdit,
                                    QStringLiteral("DialogSelectInvenTreeCategory"),
                                    selectedPk,
                                    parent)
{
    m_model = static_cast<InvenTreeCategoryModel *>(treeModel());
    setWindowTitle(tr("Select category"));
    setMinimumSize(800, 600);
    lineEditFilterSelector()->setPlaceholderText(tr("Start typing the category name and select if from the dropdown"));
}

void DialogSelectInvenTreeCategory::itemChosen(const QModelIndex &index)
{
    emit categorySelected(m_model->getCategoryByIndex(index));
}

QString DialogSelectInvenTreeCategory::structuralItemWarning(const QString &itemName) const
{
    return tr("The %1 category is structural and cannot be selected.\n"
              "Please select an another non-structural category").arg(itemName);
}
