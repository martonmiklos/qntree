#pragma once

#include "InvenTree_dialogs/dialogselectinventreetreeitem.h"
#include "InvenTree_dialogs/inventreestocklocationmodel.h"

class DialogSelectInvenTreeStockLocation : public DialogSelectInvenTreeTreeItem
{
    Q_OBJECT

public:
    explicit DialogSelectInvenTreeStockLocation(InvenTree::StockApi *api, QWidget *parent = nullptr,
                                                int selectedPk = 0);

protected:
    void itemChosen(const QModelIndex &index) override;
    QString structuralItemWarning(const QString &itemName) const override;

signals:
    void stockLocationSelected(int pk, const QString &locationName, const QString &locationPath);
};
