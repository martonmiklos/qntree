#pragma once

#include <QString>
#include <QSettings>
#include <QUrl>

class InvenTreeProfileManager
{
public:
    InvenTreeProfileManager(QObject *parent = nullptr);

    static InvenTreeProfileManager* instance(QObject *parent = nullptr);

    static QString currentInstanceUuid();
    static void setCurrentInstanceUuid(const QString &uuid);

    static QList <QPair<QString, QString>> availableProfiles();

    // URL of a page on the web UI of the currently selected InvenTree instance
    static QUrl webUrl(const QString &page);

private:
    static InvenTreeProfileManager *m_instance;
    static QString m_currentInstanceUuid;
    static QSettings *m_settings;
};
