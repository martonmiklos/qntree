#pragma once

#include "inventreepathlineedit.h"

namespace InvenTree {
class StockApi;
}

class InventreeStockLocationPathLineEdit : public InventreePathLineEdit
{
    Q_OBJECT
public:
    explicit InventreeStockLocationPathLineEdit(QWidget *parent = nullptr);
    ~InventreeStockLocationPathLineEdit();

protected:
    void requestSearch(const QString &text) override;

private:
    InvenTree::StockApi *m_api = nullptr;
};
