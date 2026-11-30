#include "inventreetreemodel.h"

InvenTreeTreeItem::InvenTreeTreeItem(int pk, int parentPk, int childCountHint) :
    m_pk(pk),
    m_parentPk(parentPk),
    m_childCountHint(childCountHint)
{
}

InvenTreeTreeItem::~InvenTreeTreeItem()
{
    qDeleteAll(m_childItems);
}

void InvenTreeTreeItem::appendChild(InvenTreeTreeItem *child)
{
    child->m_parentItem = this;
    m_childItems.append(child);
}

InvenTreeTreeItem *InvenTreeTreeItem::childByPk(int pk) const
{
    for (auto child : m_childItems) {
        if (child->pk() == pk)
            return child;
    }
    return nullptr;
}

InvenTreeTreeItem *InvenTreeTreeItem::findItemByPk(int pk)
{
    if (m_parentItem && m_pk == pk)
        return this;

    for (auto child : std::as_const(m_childItems)) {
        if (auto found = child->findItemByPk(pk))
            return found;
    }
    return nullptr;
}

int InvenTreeTreeItem::row() const
{
    if (m_parentItem)
        return m_parentItem->m_childItems.indexOf(const_cast<InvenTreeTreeItem*>(this));
    return 0;
}

bool InvenTreeTreeItem::isKnownLeaf() const
{
    return m_parentItem && m_childCountHint == 0;
}

InvenTreeTreeModel::InvenTreeTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
{
    m_rootItem = new InvenTreeTreeItem(0, 0);
}

InvenTreeTreeModel::~InvenTreeTreeModel()
{
    delete m_rootItem;
}

InvenTreeTreeItem *InvenTreeTreeModel::itemFromIndex(const QModelIndex &index) const
{
    if (!index.isValid())
        return m_rootItem;
    return static_cast<InvenTreeTreeItem*>(index.internalPointer());
}

QModelIndex InvenTreeTreeModel::indexForItem(InvenTreeTreeItem *item) const
{
    if (!item || item == m_rootItem)
        return QModelIndex();
    return createIndex(item->row(), 0, item);
}

QModelIndex InvenTreeTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    InvenTreeTreeItem *childItem = itemFromIndex(parent)->child(row);
    if (childItem)
        return createIndex(row, column, childItem);
    return QModelIndex();
}

QModelIndex InvenTreeTreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return QModelIndex();

    return indexForItem(itemFromIndex(index)->parentItem());
}

int InvenTreeTreeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0)
        return 0;

    return itemFromIndex(parent)->childCount();
}

int InvenTreeTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return 1;
}

bool InvenTreeTreeModel::hasChildren(const QModelIndex &parent) const
{
    auto item = itemFromIndex(parent);
    if (item->childsFetched)
        return item->childCount() != 0;
    return !item->isKnownLeaf();
}

bool InvenTreeTreeModel::canFetchMore(const QModelIndex &parent) const
{
    if (!parent.isValid())
        return false;

    auto item = itemFromIndex(parent);
    return !item->childsFetched && !item->fetchInProgress;
}

void InvenTreeTreeModel::fetchMore(const QModelIndex &parent)
{
    if (parent.isValid())
        fetchChildren(itemFromIndex(parent));
}

void InvenTreeTreeModel::fetchTopLevel()
{
    fetchChildren(m_rootItem);
}

void InvenTreeTreeModel::fetchChildren(InvenTreeTreeItem *item)
{
    if (item->childsFetched || item->fetchInProgress)
        return;

    if (item->isKnownLeaf()) {
        // nothing to fetch, the server already told us it has no children
        item->childsFetched = true;
        return;
    }

    item->fetchInProgress = true;
    m_pendingFetches.insert(item->pk(), item);
    requestChildren(item->pk());
}

void InvenTreeTreeModel::childrenReceived(const QList<InvenTreeTreeItem *> &items)
{
    // Find out which pending request this response belongs to
    InvenTreeTreeItem *item = nullptr;
    if (items.isEmpty()) {
        // an empty response can only be attributed if there is exactly one request in flight
        if (m_pendingFetches.size() == 1)
            item = m_pendingFetches.begin().value();
    } else {
        const int parentPk = items.first()->parentPk();
        bool sameParent = true;
        for (auto child : items) {
            if (child->parentPk() != parentPk) {
                sameParent = false; // not a child list (e.g. a search result of an other API user)
                break;
            }
        }
        if (sameParent)
            item = m_pendingFetches.value(parentPk, nullptr);
    }

    if (!item) {
        qDeleteAll(items);
        return;
    }

    m_pendingFetches.remove(item->pk());
    item->fetchInProgress = false;
    item->childsFetched = true;

    if (!items.isEmpty()) {
        beginInsertRows(indexForItem(item), item->childCount(), item->childCount() + items.count() - 1);
        for (auto child : items)
            item->appendChild(child);
        endInsertRows();
    } else if (item != m_rootItem) {
        // the item turned out to be a leaf -> let the view drop the expand indicator
        auto index = indexForItem(item);
        emit dataChanged(index, index);
    }

    emit dataFetched();
    continueSelection();
}

void InvenTreeTreeModel::childrenRequestFailed(const QString &error)
{
    emit fetchFailed(error);

    // The failed request cannot be identified -> allow all pending ones to be retried
    for (auto item : std::as_const(m_pendingFetches))
        item->fetchInProgress = false;
    m_pendingFetches.clear();
}

void InvenTreeTreeModel::setSelectedPk(int pk)
{
    m_selectionPath.clear();
    m_pendingRetrievePk = -1;
    if (pk <= 0)
        return;

    if (auto item = m_rootItem->findItemByPk(pk)) {
        // the item is already in the tree -> the path is known
        prependTreePathOf(item);
        continueSelection();
    } else {
        // walk upwards on the server until we reach an item which is already in the tree or the top level
        m_pendingRetrievePk = pk;
        requestItem(pk);
    }
}

void InvenTreeTreeModel::prependTreePathOf(InvenTreeTreeItem *item)
{
    for (; item && item != m_rootItem; item = item->parentItem())
        m_selectionPath.prepend(item->pk());
}

void InvenTreeTreeModel::itemReceived(int pk, int parentPk)
{
    if (m_pendingRetrievePk == -1 || pk != m_pendingRetrievePk)
        return; // not requested by us

    m_pendingRetrievePk = -1;
    m_selectionPath.prepend(pk);

    if (parentPk != 0) {
        if (auto parentItem = m_rootItem->findItemByPk(parentPk)) {
            prependTreePathOf(parentItem);
        } else {
            m_pendingRetrievePk = parentPk;
            requestItem(parentPk);
            return;
        }
    }

    continueSelection();
}

void InvenTreeTreeModel::itemRequestFailed()
{
    if (m_pendingRetrievePk == -1)
        return;
    m_pendingRetrievePk = -1;
    m_selectionPath.clear();
}

void InvenTreeTreeModel::continueSelection()
{
    if (m_selectionPath.isEmpty() || m_pendingRetrievePk != -1)
        return;

    // Walk down along the path as far as the fetched data allows, fetching the next level if needed
    InvenTreeTreeItem *parentItem = m_rootItem;
    for (int i = 0; i < m_selectionPath.size(); ++i) {
        if (!parentItem->childsFetched) {
            fetchChildren(parentItem); // continueSelection() is called again when the children arrive
            if (!parentItem->childsFetched)
                return;
        }

        auto item = parentItem->childByPk(m_selectionPath.at(i));
        if (!item) {
            // the item does not exist where we expected it
            m_selectionPath.clear();
            return;
        }

        if (i == m_selectionPath.size() - 1) {
            m_selectionPath.clear();
            emit requestSelection(indexForItem(item));
            return;
        }

        emit requestExpand(indexForItem(item));
        parentItem = item;
    }
}
