#include "inventreepathlineedit.h"

#include "inventreesettingsdialog.h"
#include "inventreeprofilemanager.h"

#include <QAbstractItemView>
#include <QKeyEvent>
#include <QSettings>

InventreePathListModel::InventreePathListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int InventreePathListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_items.size();
}

QVariant InventreePathListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};

    const auto &item = m_items[index.row()];
    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        if (item.description.isEmpty())
            return item.path;
        return item.path + " (" + item.description + ")";
    }
    if (role == IdRole)
        return item.id;
    return {};
}

void InventreePathListModel::setItems(const QList<InventreePathListItem> &items)
{
    beginResetModel();
    m_items = items;
    endResetModel();
}

InventreePathLineEdit::InventreePathLineEdit(QWidget *parent)
    : QLineEdit(parent)
{
    m_model = new InventreePathListModel(this);
    m_completer = new QCompleter(m_model, this);
    m_completer->setCaseSensitivity(Qt::CaseInsensitive);
    m_completer->setFilterMode(Qt::MatchContains);
    m_completer->setCompletionMode(QCompleter::PopupCompletion);
    setCompleter(m_completer);

    connect(this, &QLineEdit::textEdited, this, &InventreePathLineEdit::onTextEdited);

    connect(m_completer, QOverload<const QModelIndex &>::of(&QCompleter::activated), this,
            [this](const QModelIndex &index) {
                const bool accepted = m_activatedByEnter;
                m_activatedByEnter = false;
                const auto id = index.data(InventreePathListModel::IdRole).toUInt();
                emit itemSelected(id);
                if (accepted)
                    emit itemAccepted(id);
            });

    // Installed after QCompleter's own filter, so it sees the key press before the completer activates the item
    m_completer->popup()->installEventFilter(this);
}

QString InventreePathLineEdit::currentApiToken()
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("InvenTreeProfiles"));
    settings.beginGroup(InvenTreeProfileManager::currentInstanceUuid());
    const auto token = settings.value(InventreeSettingsDialog::KEY_TOKEN).toString();
    settings.endGroup();
    settings.endGroup();
    return token;
}

QUrl InventreePathLineEdit::currentServerUrl()
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("InvenTreeProfiles"));
    settings.beginGroup(InvenTreeProfileManager::currentInstanceUuid());
    const QUrl url(settings.value(InventreeSettingsDialog::KEY_SERVER).toString());
    settings.endGroup();
    settings.endGroup();
    return url;
}

bool InventreePathLineEdit::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_completer->popup()) {
        if (event->type() == QEvent::KeyPress) {
            const auto key = static_cast<QKeyEvent *>(event)->key();
            m_activatedByEnter = (key == Qt::Key_Return || key == Qt::Key_Enter);
        } else if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease) {
            m_activatedByEnter = false;
        }
    }
    return QLineEdit::eventFilter(watched, event);
}

void InventreePathLineEdit::onTextEdited(const QString &text)
{
    const auto searchText = text.trimmed();
    if (searchText.length() < 2)
        return;
    requestSearch(searchText);
}

void InventreePathLineEdit::setSearchResults(const QList<InventreePathListItem> &items)
{
    m_model->setItems(items);
    if (!text().isEmpty())
        m_completer->complete();
}
