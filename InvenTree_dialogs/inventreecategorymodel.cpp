#include "inventreecategorymodel.h"
#include "gen_src/client/Category.h"

InvenTreeCategoryModel::InvenTreeCategoryModel(InvenTree::PartApi *api, QObject *parent)
    : InvenTreeTreeModel(parent), m_api(api)
{
    connect(m_api, &InvenTree::PartApi::partCategoryListSignal, this, [this](InvenTree::PaginatedCategoryList summary) {
        QList<InvenTreeTreeItem *> items;
        for (const auto &category : summary.getResults()) {
            items.append(new InvenTreeCategoryItem(category, category.getPk(), invenTreeParentPk(category),
                                                   category.is_subcategories_Set() ? category.getSubcategories() : -1));
        }
        childrenReceived(items);
    });
    connect(m_api, &InvenTree::PartApi::partCategoryListSignalError, this,
            [this](InvenTree::PaginatedCategoryList, QNetworkReply::NetworkError, const QString &error) {
        childrenRequestFailed(error);
    });
    connect(m_api, &InvenTree::PartApi::partCategoryRetrieveSignal, this, [this](InvenTree::Category category) {
        itemReceived(category.getPk(), invenTreeParentPk(category));
    });
    connect(m_api, &InvenTree::PartApi::partCategoryRetrieveSignalError, this, [this]() {
        itemRequestFailed();
    });

    fetchTopLevel();
}

QVariant InvenTreeCategoryModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    Q_UNUSED(section)
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        return tr("Category name");
    }
    return QVariant();
}

InvenTreeCategoryItem *InvenTreeCategoryModel::categoryItem(const QModelIndex &index) const
{
    if (!index.isValid())
        return nullptr;
    return static_cast<InvenTreeCategoryItem*>(itemFromIndex(index));
}

QVariant InvenTreeCategoryModel::data(const QModelIndex &index, int role) const
{
    auto item = categoryItem(index);
    if (!item)
        return QVariant();

    switch (role) {
    case Qt::DisplayRole:
        return item->data.getName();
    case IsStructuralRole:
        return item->data.isStructural();
    case PkRole:
        return item->data.getPk();
    case CategoryPathRole:
        return item->data.getPathstring();
    case CategoryDefaultLocation:
        return item->data.getDefaultLocation();
    }
    return QVariant();
}

InvenTree::Category InvenTreeCategoryModel::getCategoryByIndex(const QModelIndex &index)
{
    auto item = categoryItem(index);
    return item ? item->data : InvenTree::Category();
}

void InvenTreeCategoryModel::requestChildren(int parentPk)
{
    InvenTree::OptionalParam<qint32> parent(parentPk, parentPk == 0);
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

void InvenTreeCategoryModel::requestItem(int pk)
{
    m_api->partCategoryRetrieve(pk);
}
