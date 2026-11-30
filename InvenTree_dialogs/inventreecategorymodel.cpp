#include "inventreecategorymodel.h"
#include "gen_src/client/Category.h"

namespace {
int parentPkOf(const InvenTree::Category &category)
{
    if (!category.is_parent_Set() || category.getParent() <= 0)
        return 0; // top level category
    return category.getParent();
}
}

InvenTreeCategoryModel::InvenTreeCategoryModel(InvenTree::PartApi *api, QObject *parent)
    : QAbstractItemModel(parent), m_api(api)
{
    InvenTree::Category category;
    category.setPk(0);
    m_rootItem = new InvenTreeCategoryItem(category);

    // The API object is shared with other users, so every response is validated
    // before it is attributed to a pending request of this model.
    connect(m_api, &InvenTree::PartApi::partCategoryListSignal, this, &InvenTreeCategoryModel::categoryListReceived);
    connect(m_api, &InvenTree::PartApi::partCategoryListSignalError, this, &InvenTreeCategoryModel::categoryListError);
    connect(m_api, &InvenTree::PartApi::partCategoryRetrieveSignal, this, &InvenTreeCategoryModel::categoryRetrievedForSelection);
    connect(m_api, &InvenTree::PartApi::partCategoryRetrieveSignalError, this, &InvenTreeCategoryModel::categoryRetrieveErrorForSelection);

    fetchChildren(m_rootItem);
}

InvenTreeCategoryModel::~InvenTreeCategoryModel()
{
    delete m_rootItem;
}

QVariant InvenTreeCategoryModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    Q_UNUSED(section)
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        return tr("Category name");
    }
    return QVariant();
}

InvenTreeCategoryItem *InvenTreeCategoryModel::itemFromIndex(const QModelIndex &index) const
{
    if (!index.isValid())
        return m_rootItem;
    return static_cast<InvenTreeCategoryItem*>(index.internalPointer());
}

QModelIndex InvenTreeCategoryModel::indexForItem(InvenTreeCategoryItem *item) const
{
    if (!item || item == m_rootItem)
        return QModelIndex();
    return createIndex(item->row(), 0, item);
}

QModelIndex InvenTreeCategoryModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    InvenTreeCategoryItem *childItem = itemFromIndex(parent)->child(row);
    if (childItem)
        return createIndex(row, column, childItem);
    return QModelIndex();
}

QModelIndex InvenTreeCategoryModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return QModelIndex();

    return indexForItem(itemFromIndex(index)->parentItem());
}

int InvenTreeCategoryModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0)
        return 0;

    return itemFromIndex(parent)->childCount();
}

int InvenTreeCategoryModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return 1;
}

QVariant InvenTreeCategoryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    InvenTreeCategoryItem *item = itemFromIndex(index);
    switch (role) {
    case Qt::DisplayRole:
        return item->categoryData.getName();
    case IsStructuralRole:
        return item->categoryData.isStructural();
    case PkRole:
        return item->categoryData.getPk();
    case CategoryPathRole:
        return item->categoryData.getPathstring();
    case CategoryDefaultLocation:
        return item->categoryData.getDefaultLocation();
    }
    return QVariant();
}

bool InvenTreeCategoryModel::hasChildren(const QModelIndex &parent) const
{
    auto item = itemFromIndex(parent);
    if (item->childsFetched)
        return item->childCount() != 0;
    return !item->isKnownLeaf();
}

bool InvenTreeCategoryModel::canFetchMore(const QModelIndex &parent) const
{
    if (!parent.isValid())
        return false;

    auto item = itemFromIndex(parent);
    return !item->childsFetched && !item->fetchInProgress;
}

void InvenTreeCategoryModel::fetchMore(const QModelIndex &parent)
{
    if (parent.isValid())
        fetchChildren(itemFromIndex(parent));
}

void InvenTreeCategoryModel::fetchChildren(InvenTreeCategoryItem *item)
{
    if (item->childsFetched || item->fetchInProgress)
        return;

    if (item->isKnownLeaf()) {
        // nothing to fetch, the server already told us it has no subcategories
        item->childsFetched = true;
        return;
    }

    const int pk = item->categoryData.getPk();
    item->fetchInProgress = true;
    m_pendingFetches.insert(pk, item);

    InvenTree::OptionalParam<qint32> parent(pk, pk == 0);
    bool cascade = parent.stringValue() != "";
    m_api->partCategoryList(
        65535, // limit
        cascade, //cascade
        1, //depth
        InvenTree::OptionalParam<qint32>(), //exclude_tree
        InvenTree::OptionalParam<QString>(), //name
        0, //offset
        InvenTree::OptionalParam<QString>(), //ordering
        parent, //parent
        InvenTree::OptionalParam<bool>(), //path_detail
        InvenTree::OptionalParam<QString>(), //search
        InvenTree::OptionalParam<bool>(), //starred
        InvenTree::OptionalParam<bool>(), //structural
        InvenTree::OptionalParam<bool>() //top_level
        );
}

void InvenTreeCategoryModel::categoryListReceived(InvenTree::PaginatedCategoryList summary)
{
    const auto categories = summary.getResults();

    // Find out which pending request this response belongs to
    InvenTreeCategoryItem *item = nullptr;
    if (categories.isEmpty()) {
        // an empty response can only be attributed if there is exactly one request in flight
        if (m_pendingFetches.size() == 1)
            item = m_pendingFetches.begin().value();
    } else {
        const int parentPk = parentPkOf(categories.first());
        for (const auto &category : categories) {
            if (parentPkOf(category) != parentPk)
                return; // not a child list (e.g. a search result of an other API user)
        }
        item = m_pendingFetches.value(parentPk, nullptr);
    }

    if (!item)
        return;

    m_pendingFetches.remove(item->categoryData.getPk());
    item->fetchInProgress = false;
    item->childsFetched = true;

    if (!categories.isEmpty()) {
        beginInsertRows(indexForItem(item), item->childCount(), item->childCount() + categories.count() - 1);
        for (const auto &category : categories)
            item->appendChild(new InvenTreeCategoryItem(category, item));
        endInsertRows();
    } else if (item != m_rootItem) {
        // the item turned out to be a leaf -> let the view drop the expand indicator
        auto index = indexForItem(item);
        emit dataChanged(index, index);
    }

    emit dataFetched();
    continueSelection();
}

void InvenTreeCategoryModel::categoryListError()
{
    // The failed request cannot be identified -> allow all pending ones to be retried
    for (auto item : std::as_const(m_pendingFetches))
        item->fetchInProgress = false;
    m_pendingFetches.clear();
}

void InvenTreeCategoryModel::setSelectedPk(int pk)
{
    m_selectionPath.clear();
    m_pendingRetrievePk = -1;
    if (pk <= 0)
        return;

    if (auto item = m_rootItem->findItemByPk(pk)) {
        // the category is already in the tree -> the path is known
        prependTreePathOf(item);
        continueSelection();
    } else {
        // walk upwards on the server until we reach a category which is already in the tree or the top level
        m_pendingRetrievePk = pk;
        m_api->partCategoryRetrieve(pk);
    }
}

void InvenTreeCategoryModel::prependTreePathOf(InvenTreeCategoryItem *item)
{
    for (; item && item != m_rootItem; item = item->parentItem())
        m_selectionPath.prepend(item->categoryData.getPk());
}

void InvenTreeCategoryModel::categoryRetrievedForSelection(InvenTree::Category categoryData)
{
    if (m_pendingRetrievePk == -1 || categoryData.getPk() != m_pendingRetrievePk)
        return; // not requested by us

    m_pendingRetrievePk = -1;
    m_selectionPath.prepend(categoryData.getPk());

    const int parentPk = parentPkOf(categoryData);
    if (parentPk != 0) {
        if (auto parentItem = m_rootItem->findItemByPk(parentPk)) {
            prependTreePathOf(parentItem);
        } else {
            m_pendingRetrievePk = parentPk;
            m_api->partCategoryRetrieve(parentPk);
            return;
        }
    }

    continueSelection();
}

void InvenTreeCategoryModel::categoryRetrieveErrorForSelection()
{
    if (m_pendingRetrievePk == -1)
        return;
    m_pendingRetrievePk = -1;
    m_selectionPath.clear();
}

void InvenTreeCategoryModel::continueSelection()
{
    if (m_selectionPath.isEmpty() || m_pendingRetrievePk != -1)
        return;

    // Walk down along the path as far as the fetched data allows, fetching the next level if needed
    InvenTreeCategoryItem *parentItem = m_rootItem;
    for (int i = 0; i < m_selectionPath.size(); ++i) {
        if (!parentItem->childsFetched) {
            fetchChildren(parentItem); // continueSelection() is called again when the children arrive
            if (!parentItem->childsFetched)
                return;
        }

        auto item = parentItem->childByPk(m_selectionPath.at(i));
        if (!item) {
            // the category does not exist where we expected it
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

InvenTree::Category InvenTreeCategoryModel::getCategoryByIndex(const QModelIndex &index)
{
    return itemFromIndex(index)->categoryData;
}

InvenTreeCategoryItem::InvenTreeCategoryItem(const InvenTree::Category &category, InvenTreeCategoryItem *parentItem) :
    categoryData(category),
    m_parentItem(parentItem)
{
}

InvenTreeCategoryItem::~InvenTreeCategoryItem()
{
    qDeleteAll(m_childItems);
}

void InvenTreeCategoryItem::appendChild(InvenTreeCategoryItem *child)
{
    child->m_parentItem = this;
    m_childItems.append(child);
}

InvenTreeCategoryItem *InvenTreeCategoryItem::childByPk(int pk) const
{
    for (auto child : m_childItems) {
        if (child->categoryData.getPk() == pk)
            return child;
    }
    return nullptr;
}

InvenTreeCategoryItem *InvenTreeCategoryItem::findItemByPk(int pk)
{
    if (m_parentItem && categoryData.getPk() == pk)
        return this;

    for (auto child : std::as_const(m_childItems)) {
        if (auto found = child->findItemByPk(pk))
            return found;
    }
    return nullptr;
}

int InvenTreeCategoryItem::row() const
{
    if (m_parentItem)
        return m_parentItem->m_childItems.indexOf(const_cast<InvenTreeCategoryItem*>(this));
    return 0;
}

bool InvenTreeCategoryItem::isKnownLeaf() const
{
    return m_parentItem && categoryData.is_subcategories_Set() && categoryData.getSubcategories() == 0;
}
