#pragma once

#include "InvenTree_dialogs/inventreetreemodel.h"
#include "gen_src/client/StockApi.h"

using InvenTreeStockLocationItem = InvenTreeDataTreeItem<InvenTree::Location>;

class InvenTreeStockLocationModel : public InvenTreeTreeModel
{
    Q_OBJECT
public:
    enum Roles {
        LocationPathRole = FirstCustomRole,
    };
    explicit InvenTreeStockLocationModel(InvenTree::StockApi *api, QObject *parent = nullptr);

    QVariant headerData(int section,
                        Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

protected:
    void requestChildren(int parentPk) override;
    void requestItem(int pk) override;

private:
    InvenTree::StockApi *m_api = nullptr;
};
