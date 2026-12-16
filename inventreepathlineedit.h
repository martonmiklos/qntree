#pragma once

#include <QAbstractListModel>
#include <QCompleter>
#include <QLineEdit>
#include <QUrl>

struct InventreePathListItem
{
    int id = -1;
    QString path;
    QString description;
};

class InventreePathListModel : public QAbstractListModel
{
    Q_OBJECT
public:
    explicit InventreePathListModel(QObject *parent = nullptr);

    enum Roles { IdRole = Qt::UserRole + 1 };

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    void setItems(const QList<InventreePathListItem> &items);

private:
    QList<InventreePathListItem> m_items;
};

/**
 * @brief Line edit searching InvenTree tree objects (categories, stock locations) by their path
 * The matching items are offered in a completer popup.
 *
 * Subclasses implement requestSearch() and pass the results to setSearchResults().
 */
class InventreePathLineEdit : public QLineEdit
{
    Q_OBJECT
public:
    explicit InventreePathLineEdit(QWidget *parent = nullptr);

protected:
    /// Start a search on the server for objects matching the text
    virtual void requestSearch(const QString &text) = 0;
    void setSearchResults(const QList<InventreePathListItem> &items);

    /// API token of the current InvenTree instance
    static QString currentApiToken();
    /// Server URL of the current InvenTree instance (invalid if not set)
    static QUrl currentServerUrl();

    /// Point a generated InvenTree API object to the current instance (token and server URL)
    template<typename Api>
    static void configureApi(Api *api)
    {
        api->addHeaders("Authorization", "Token " + currentApiToken());
        const auto serverUrl = currentServerUrl();
        if (serverUrl.isValid() && !serverUrl.scheme().isEmpty() && !serverUrl.host().isEmpty())
            api->setNewServerForAllOperations(serverUrl);
    }

    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onTextEdited(const QString &text);

private:
    InventreePathListModel *m_model = nullptr;
    QCompleter *m_completer = nullptr;
    bool m_activatedByEnter = false;

signals:
    /// a completion was activated (by mouse or keyboard)
    void itemSelected(quint32 id);
    /// emitted (after itemSelected) when the completion was activated with the Enter/Return key
    void itemAccepted(quint32 id);
};
