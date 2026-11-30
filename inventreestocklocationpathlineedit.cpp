#include "inventreestocklocationpathlineedit.h"

#include "gen_src/client/StockApi.h"

InventreeStockLocationPathLineEdit::InventreeStockLocationPathLineEdit(QWidget *parent)
    : InventreePathLineEdit(parent)
{
    m_api = new InvenTree::StockApi();
    m_api->addHeaders("Authorization", "Token " + currentApiToken());

    connect(m_api, &InvenTree::StockApi::stockLocationListSignal, this, [this](InvenTree::PaginatedLocationList locations) {
        QList<InventreePathListItem> items;
        for (const auto &location : locations.getResults())
            items.append({location.getPk(), location.getPathstring(), location.getDescription()});
        setSearchResults(items);
    });
}

InventreeStockLocationPathLineEdit::~InventreeStockLocationPathLineEdit()
{
    delete m_api;
}

void InventreeStockLocationPathLineEdit::requestSearch(const QString &text)
{
    m_api->stockLocationList(10, {}, {}, {}, {}, {}, {}, 0, {}, {}, true, text);
}
