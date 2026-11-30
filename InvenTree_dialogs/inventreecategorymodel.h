#pragma once

#include "InvenTree_dialogs/inventreetreemodel.h"
#include "gen_src/client/PartApi.h"

using InvenTreeCategoryItem = InvenTreeDataTreeItem<InvenTree::Category>;

class InvenTreeCategoryModel : public InvenTreeTreeModel
{
    Q_OBJECT
public:
    enum Roles {
        CategoryPathRole = FirstCustomRole,
        CategoryDefaultLocation,
    };
    explicit InvenTreeCategoryModel(InvenTree::PartApi *api, QObject *parent = nullptr);

    QVariant headerData(int section,
                        Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    InvenTree::Category getCategoryByIndex(const QModelIndex &index);

protected:
    void requestChildren(int parentPk) override;
    void requestItem(int pk) override;

private:
    InvenTree::PartApi *m_api = nullptr;

    InvenTreeCategoryItem *categoryItem(const QModelIndex &index) const;
};
