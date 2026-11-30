#pragma once

#include "gen_src/client/PartApi.h"
#include <QAbstractItemModel>
#include <QHash>

class InvenTreeCategoryItem
{
public:
    explicit InvenTreeCategoryItem(const InvenTree::Category &category, InvenTreeCategoryItem *parentItem = nullptr);
    ~InvenTreeCategoryItem();

    InvenTree::Category categoryData;

    void appendChild(InvenTreeCategoryItem *child);
    InvenTreeCategoryItem *child(int row) const {return m_childItems.value(row);}
    InvenTreeCategoryItem *childByPk(int pk) const;
    InvenTreeCategoryItem *findItemByPk(int pk);
    int childCount() const {return m_childItems.count();}
    int row() const;
    InvenTreeCategoryItem *parentItem() const {return m_parentItem;}

    /// true if the item is known to have no subcategories without fetching them
    bool isKnownLeaf() const;

    bool childsFetched = false;
    bool fetchInProgress = false;

private:
    QList<InvenTreeCategoryItem *> m_childItems;
    InvenTreeCategoryItem *m_parentItem = nullptr;
};

class InvenTreeCategoryModel : public QAbstractItemModel
{
    Q_OBJECT
public:
    enum Roles {
        IsStructuralRole = Qt::UserRole + 1,
        PkRole,
        CategoryPathRole,
        CategoryDefaultLocation,
    };
    explicit InvenTreeCategoryModel(InvenTree::PartApi *api, QObject *parent = nullptr);
    ~InvenTreeCategoryModel();

    QVariant headerData(int section,
                        Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool hasChildren(const QModelIndex &parent) const override;

    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;

    /// Expands the tree down to the given category and selects it (asynchronously)
    void setSelectedPk(int pk);

    InvenTree::Category getCategoryByIndex(const QModelIndex &index);

private slots:
    void categoryListReceived(InvenTree::PaginatedCategoryList summary);
    void categoryListError();
    void categoryRetrievedForSelection(InvenTree::Category categoryData);
    void categoryRetrieveErrorForSelection();

private:
    InvenTreeCategoryItem *m_rootItem = nullptr;
    InvenTree::PartApi *m_api = nullptr;

    // child list requests in flight, keyed by the parent category pk (0 = top level)
    QHash<int, InvenTreeCategoryItem *> m_pendingFetches;

    // category pks from the top level down to the category to be selected
    QList<int> m_selectionPath;
    // pk of the category whose details are being retrieved to build m_selectionPath, -1 if none
    int m_pendingRetrievePk = -1;

    InvenTreeCategoryItem *itemFromIndex(const QModelIndex &index) const;
    QModelIndex indexForItem(InvenTreeCategoryItem *item) const;
    void fetchChildren(InvenTreeCategoryItem *item);
    void prependTreePathOf(InvenTreeCategoryItem *item);
    void continueSelection();

signals:
    void dataFetched();
    void requestExpand(const QModelIndex & index);
    void requestSelection(const QModelIndex & index);
};
