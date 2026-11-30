#pragma once

#include "inventreepathlineedit.h"

namespace InvenTree {
class PartApi;
}

class InventreeCategoryPathLineEdit : public InventreePathLineEdit
{
    Q_OBJECT

public:
    explicit InventreeCategoryPathLineEdit(QWidget *parent = nullptr);
    ~InventreeCategoryPathLineEdit();

protected:
    void requestSearch(const QString &text) override;

private:
    InvenTree::PartApi *m_api = nullptr;
};
