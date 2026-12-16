#pragma once

#include <QDialog>
#include <QSettings>

class InvenTreeTreeModel;
class InventreePathLineEdit;
class QTreeView;
class QLabel;

/**
 * @brief Base dialog for selecting an item of an InvenTree tree structure (category, stock location)
 * Shows the tree of the model and a path search line edit. Double clicking an item in the tree
 * or selecting a search completion with Enter chooses the item (see itemChosen()).
 *
 * The dialog takes the ownership of the model and the line edit.
 */
class DialogSelectInvenTreeTreeItem : public QDialog
{
    Q_OBJECT

public:
    DialogSelectInvenTreeTreeItem(InvenTreeTreeModel *model,
                                  InventreePathLineEdit *lineEdit,
                                  const QString &settingsGroup,
                                  int selectedPk,
                                  QWidget *parent = nullptr);
    ~DialogSelectInvenTreeTreeItem();

    void setFilterForNonStructural(bool newFilterForNonStructural);

protected:
    /// Called when the user has chosen a (non structural, if filtered) item
    virtual void itemChosen(const QModelIndex &index) = 0;
    /// Warning shown when a structural item is chosen while filtering for non structural items
    virtual QString structuralItemWarning(const QString &itemName) const = 0;

    InvenTreeTreeModel *treeModel() const {return m_model;}
    InventreePathLineEdit *lineEditFilterSelector() const {return m_lineEdit;}

private:
    void chooseItem(const QModelIndex &index);
    int pkOfIndex(const QModelIndex &index) const;

    InvenTreeTreeModel *m_model = nullptr;
    InventreePathLineEdit *m_lineEdit = nullptr;
    QTreeView *m_treeView = nullptr;
    QLabel *m_labelError = nullptr;

    QString m_settingsGroup;
    QSettings m_settings;
    bool m_filterForNonStructural = true;
    // item to be chosen as soon as the tree is populated down to it (-1 if none)
    int m_pkToAcceptWhenShown = -1;
};
