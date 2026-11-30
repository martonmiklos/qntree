#include "inventreecategorypathlineedit.h"

#include "gen_src/client/PartApi.h"

InventreeCategoryPathLineEdit::InventreeCategoryPathLineEdit(QWidget *parent)
    : InventreePathLineEdit(parent)
{
    m_api = new InvenTree::PartApi();
    m_api->addHeaders("Authorization", "Token " + currentApiToken());

    connect(m_api, &InvenTree::PartApi::partCategoryListSignal, this, [this](InvenTree::PaginatedCategoryList categories) {
        QList<InventreePathListItem> items;
        for (const auto &c : categories.getResults())
            items.append({c.getPk(), c.getPathstring(), QString()});
        setSearchResults(items);
    });
}

InventreeCategoryPathLineEdit::~InventreeCategoryPathLineEdit()
{
    delete m_api;
}

void InventreeCategoryPathLineEdit::requestSearch(const QString &text)
{
    m_api->partCategoryList(
        10, // limit
        ::InvenTree::OptionalParam<bool>(), // cascade
        ::InvenTree::OptionalParam<double>(), // depth
        ::InvenTree::OptionalParam<qint32>(), // exclude_tree
        ::InvenTree::OptionalParam<QString>(), // name
        0, // offset
        ::InvenTree::OptionalParam<QString>(), // ordering
        ::InvenTree::OptionalParam<qint32>(), //&parent,
        ::InvenTree::OptionalParam<bool>(), // &path_detail,
        text
        );
}
