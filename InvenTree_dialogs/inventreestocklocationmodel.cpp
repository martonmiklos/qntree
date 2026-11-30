#include "inventreestocklocationmodel.h"
#include "gen_src/client/Location.h"

InvenTreeStockLocationModel::InvenTreeStockLocationModel(InvenTree::StockApi *api, QObject *parent)
    : InvenTreeTreeModel(parent), m_api(api)
{
    connect(m_api, &InvenTree::StockApi::stockLocationListSignal, this, [this](InvenTree::PaginatedLocationList summary) {
        QList<InvenTreeTreeItem *> items;
        for (const auto &location : summary.getResults()) {
            items.append(new InvenTreeStockLocationItem(location, location.getPk(), invenTreeParentPk(location),
                                                        location.is_sublocations_Set() ? location.getSublocations() : -1));
        }
        childrenReceived(items);
    });
    connect(m_api, &InvenTree::StockApi::stockLocationListSignalError, this,
            [this](InvenTree::PaginatedLocationList, QNetworkReply::NetworkError, const QString &error) {
        childrenRequestFailed(error);
    });
    connect(m_api, &InvenTree::StockApi::stockLocationRetrieveSignal, this, [this](InvenTree::Location location) {
        itemReceived(location.getPk(), invenTreeParentPk(location));
    });
    connect(m_api, &InvenTree::StockApi::stockLocationRetrieveSignalError, this, [this]() {
        itemRequestFailed();
    });

    fetchTopLevel();
}

QVariant InvenTreeStockLocationModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    Q_UNUSED(section)
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        return tr("Stock location name");
    }
    return QVariant();
}

QVariant InvenTreeStockLocationModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    auto item = static_cast<InvenTreeStockLocationItem*>(itemFromIndex(index));
    switch (role) {
    case Qt::DisplayRole:
        if (item->data.getDescription().isEmpty())
            return item->data.getName();
        return QString("%1 (%2)").arg(item->data.getName(), item->data.getDescription());
    case IsStructuralRole:
        return item->data.isStructural();
    case PkRole:
        return item->data.getPk();
    case LocationPathRole:
        return item->data.getPathstring();
    }
    return QVariant();
}

void InvenTreeStockLocationModel::requestChildren(int parentPk)
{
    InvenTree::OptionalParam<qint32> parent(parentPk, parentPk == 0);
    m_api->stockLocationList(
        65535, // limit
        false, //cascade
        1, //depth
        InvenTree::OptionalParam<bool>(), //external
        InvenTree::OptionalParam<bool>(), //has_location_type
        InvenTree::OptionalParam<qint32>(), //location_type
        InvenTree::OptionalParam<QString>(), //name
        InvenTree::OptionalParam<qint32>(), //offset
        InvenTree::OptionalParam<QString>(), //ordering
        parent, //parent
        InvenTree::OptionalParam<bool>(), //path_detail
        InvenTree::OptionalParam<QString>(), //search
        InvenTree::OptionalParam<bool>(), //structural
        InvenTree::OptionalParam<bool>() //top_level
        );
}

void InvenTreeStockLocationModel::requestItem(int pk)
{
    m_api->stockLocationRetrieve(pk);
}
