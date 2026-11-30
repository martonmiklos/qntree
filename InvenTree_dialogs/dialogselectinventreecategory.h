#pragma once

#include "InvenTree_dialogs/dialogselectinventreetreeitem.h"
#include "InvenTree_dialogs/inventreecategorymodel.h"

class DialogSelectInvenTreeCategory : public DialogSelectInvenTreeTreeItem
{
    Q_OBJECT

public:
    explicit DialogSelectInvenTreeCategory(InvenTree::PartApi *api, int selectedPk = 0, QWidget *parent = nullptr);

protected:
    void itemChosen(const QModelIndex &index) override;
    QString structuralItemWarning(const QString &itemName) const override;

private:
    InvenTreeCategoryModel *m_model = nullptr;

signals:
    void categorySelected(const InvenTree::Category &category);
};
