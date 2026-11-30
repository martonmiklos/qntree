#include "dialogselectinventreestocklocation.h"

#include "inventreestocklocationpathlineedit.h"

DialogSelectInvenTreeStockLocation::DialogSelectInvenTreeStockLocation(InvenTree::StockApi *api, QWidget *parent,
                                                                       int selectedPk)
    : DialogSelectInvenTreeTreeItem(new InvenTreeStockLocationModel(api),
                                    new InventreeStockLocationPathLineEdit,
                                    QStringLiteral("DialogSelectInvenTreeStockLocation"),
                                    selectedPk,
                                    parent)
{
    setWindowTitle(tr("Select stock location"));
    lineEditFilterSelector()->setPlaceholderText(tr("Start typing the stock location name and select it from the dropdown"));
}

void DialogSelectInvenTreeStockLocation::itemChosen(const QModelIndex &index)
{
    emit stockLocationSelected(treeModel()->data(index, InvenTreeStockLocationModel::PkRole).toInt(),
                               treeModel()->data(index, Qt::DisplayRole).toString(),
                               treeModel()->data(index, InvenTreeStockLocationModel::LocationPathRole).toString());
}

QString DialogSelectInvenTreeStockLocation::structuralItemWarning(const QString &itemName) const
{
    return tr("The %1 location is structural and cannot be selected.\n"
              "Please select an another non-structural location").arg(itemName);
}
