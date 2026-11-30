#pragma once

#include <QAbstractItemModel>
#include <QHash>
#include <QList>

/**
 * @brief Node of an InvenTreeTreeModel
 * Holds the tree structure and the fetch state, the InvenTree specific data is stored in InvenTreeDataTreeItem.
 */
class InvenTreeTreeItem
{
public:
    /**
     * @param pk primary key of the node (0 for the invisible root)
     * @param parentPk primary key of the parent node (0 for top level nodes)
     * @param childCountHint number of children reported by the server, -1 if unknown
     */
    InvenTreeTreeItem(int pk, int parentPk, int childCountHint = -1);
    virtual ~InvenTreeTreeItem();

    int pk() const {return m_pk;}
    int parentPk() const {return m_parentPk;}

    void appendChild(InvenTreeTreeItem *child);
    InvenTreeTreeItem *child(int row) const {return m_childItems.value(row);}
    InvenTreeTreeItem *childByPk(int pk) const;
    InvenTreeTreeItem *findItemByPk(int pk);
    int childCount() const {return m_childItems.count();}
    int row() const;
    InvenTreeTreeItem *parentItem() const {return m_parentItem;}

    /// true if the item is known to have no children without fetching them
    bool isKnownLeaf() const;

    bool childsFetched = false;
    bool fetchInProgress = false;

private:
    int m_pk = 0;
    int m_parentPk = 0;
    int m_childCountHint = -1;
    QList<InvenTreeTreeItem *> m_childItems;
    InvenTreeTreeItem *m_parentItem = nullptr;
};

template <typename T>
class InvenTreeDataTreeItem : public InvenTreeTreeItem
{
public:
    InvenTreeDataTreeItem(const T &data, int pk, int parentPk, int childCountHint = -1) :
        InvenTreeTreeItem(pk, parentPk, childCountHint),
        data(data)
    {}

    T data;
};

/// Parent pk of an InvenTree tree object (category, stock location, ...), 0 for top level objects
template <typename T>
int invenTreeParentPk(const T &object)
{
    if (!object.is_parent_Set() || object.getParent() <= 0)
        return 0;
    return object.getParent();
}

/**
 * @brief The InvenTreeTreeModel class
 * Abstract model to populate QTreeViews dynamically from an InvenTree tree structure (categories, stock locations).
 * It is capable to expand the tree down to a specific item and select it (setSelectedPk()).
 *
 * The API objects are usually shared with other users, so the subclasses forward every response
 * to the base class, which validates it before attributing it to a pending request of this model.
 *
 * Subclasses must:
 *  - implement requestChildren(), requestItem() and data() (at least for IsStructuralRole, PkRole and Qt::DisplayRole)
 *  - forward the API responses to childrenReceived(), childrenRequestFailed(), itemReceived() and itemRequestFailed()
 *  - call fetchTopLevel() from their constructor
 */
class InvenTreeTreeModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum Roles {
        IsStructuralRole = Qt::UserRole + 1,
        PkRole,
        FirstCustomRole ///< subclasses define their own roles from here
    };
    explicit InvenTreeTreeModel(QObject *parent = nullptr);
    ~InvenTreeTreeModel();

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;

    bool hasChildren(const QModelIndex &parent) const override;

    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;

    /// Expands the tree down to the given item and selects it (asynchronously)
    void setSelectedPk(int pk);
    void setVisiblePk(int pk) {setSelectedPk(pk);}

protected:
    /// Request the children of the given item from the server (parentPk == 0: top level items)
    virtual void requestChildren(int parentPk) = 0;
    /// Request a single item from the server (used to find the path of an item not yet in the tree)
    virtual void requestItem(int pk) = 0;

    void fetchTopLevel();

    /// A child list arrived from the server, the model takes the ownership of the items
    void childrenReceived(const QList<InvenTreeTreeItem *> &items);
    void childrenRequestFailed(const QString &error);
    /// A single item arrived from the server
    void itemReceived(int pk, int parentPk);
    void itemRequestFailed();

    InvenTreeTreeItem *itemFromIndex(const QModelIndex &index) const;
    QModelIndex indexForItem(InvenTreeTreeItem *item) const;

private:
    InvenTreeTreeItem *m_rootItem = nullptr;

    // child list requests in flight, keyed by the parent pk (0 = top level)
    QHash<int, InvenTreeTreeItem *> m_pendingFetches;

    // pks from the top level down to the item to be selected
    QList<int> m_selectionPath;
    // pk of the item being retrieved to build m_selectionPath, -1 if none
    int m_pendingRetrievePk = -1;

    void fetchChildren(InvenTreeTreeItem *item);
    void prependTreePathOf(InvenTreeTreeItem *item);
    void continueSelection();

signals:
    void dataFetched();
    void fetchFailed(const QString &error);
    void requestExpand(const QModelIndex & index);
    void requestSelection(const QModelIndex & index);
};
