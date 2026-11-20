#pragma once

#include <QAbstractListModel>
#include <QExplicitlySharedDataPointer>
#include <QStringList>
#include <KService>
#include <KServiceGroup>
#include <KConfig>
#include <KConfigGroup>
#include <qqmlregistration.h>

class AppsModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
public:
    enum Roles {
        DisplayRole = Qt::DisplayRole,
        DecorationRole = Qt::DecorationRole,
        NameRole = Qt::UserRole + 1,
        DescriptionRole = Qt::UserRole + 2,
        AppIdRole = Qt::UserRole + 3,       // 259
        IconRole = Qt::UserRole + 4,
        CategoryRole = Qt::UserRole + 5,
        PluginNameRole = Qt::UserRole + 6,
        FavoriteIdRole = Qt::UserRole + 7,
        HasActionListRole = Qt::UserRole + 8,
        ActionListRole = Qt::UserRole + 9,  // 265
        UrlRole = Qt::UserRole + 10,        // 266
        CheckedRole = Qt::UserRole + 11,
        EnabledRole = Qt::UserRole + 12,
        TitleRole = Qt::UserRole + 13,
    };
    Q_ENUM(Roles)

    explicit AppsModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    Q_INVOKABLE void trigger(int index, const QString &actionId, const QVariant &argument);

Q_SIGNALS:
    void countChanged();

private:
    struct App { QString name; QString description; QString url; QString icon; QString appId; QString category; };
    QList<App> m_apps;
    friend class AppModel;
};

class AppModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QObject* favoritesModel READ favoritesModel CONSTANT)
    Q_PROPERTY(QObject* systemFavoritesModel READ systemFavoritesModel CONSTANT)
    Q_PROPERTY(bool autoPopulate READ autoPopulate WRITE setAutoPopulate)
    Q_PROPERTY(int appNameFormat READ appNameFormat WRITE setAppNameFormat)
    Q_PROPERTY(bool flat READ flat WRITE setFlat)
    Q_PROPERTY(bool sorted READ sorted WRITE setSorted)
    Q_PROPERTY(bool showSeparators READ showSeparators WRITE setShowSeparators)
    Q_PROPERTY(bool showRootSeparator READ showRootSeparator WRITE setShowRootSeparator)
    Q_PROPERTY(bool showTopLevelItems READ showTopLevelItems WRITE setShowTopLevelItems)
    Q_PROPERTY(bool showAllApps READ showAllApps WRITE setShowAllApps)
    Q_PROPERTY(bool showAllAppsCategorized READ showAllAppsCategorized WRITE setShowAllAppsCategorized)
    Q_PROPERTY(bool showRecentApps READ showRecentApps WRITE setShowRecentApps)
    Q_PROPERTY(bool showRecentDocs READ showRecentDocs WRITE setShowRecentDocs)
    Q_PROPERTY(bool showPowerSession READ showPowerSession WRITE setShowPowerSession)
    Q_PROPERTY(int recentOrdering READ recentOrdering WRITE setRecentOrdering NOTIFY recentOrderingChanged)
    Q_PROPERTY(QObject* appletInterface READ appletInterface WRITE setAppletInterface)
public:
    enum Roles { DisplayRole = Qt::DisplayRole, DecorationRole = Qt::DecorationRole };
    explicit AppModel(QObject *parent = nullptr);
    ~AppModel() override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    Q_INVOKABLE QAbstractItemModel *modelForRow(int row);
    QObject *favoritesModel() const { return m_favorites; }
    QObject *systemFavoritesModel() const { return m_systemFavorites; }
    Q_INVOKABLE void refresh();

    bool autoPopulate() const { return true; } void setAutoPopulate(bool){ }
    int appNameFormat() const { return 0; } void setAppNameFormat(int){ }
    bool flat() const { return true; } void setFlat(bool){ }
    bool sorted() const { return true; } void setSorted(bool){ }
    bool showSeparators() const { return false; } void setShowSeparators(bool){ }
    bool showRootSeparator() const { return false; } void setShowRootSeparator(bool){ }
    bool showTopLevelItems() const { return true; } void setShowTopLevelItems(bool){ }
    bool showAllApps() const { return true; } void setShowAllApps(bool){ }
    bool showAllAppsCategorized() const { return false; } void setShowAllAppsCategorized(bool){ }
    bool showRecentApps() const { return false; } void setShowRecentApps(bool){ }
    bool showRecentDocs() const { return false; } void setShowRecentDocs(bool){ }
    bool showPowerSession() const { return false; } void setShowPowerSession(bool){ }
    int recentOrdering() const { return m_recentOrdering; } void setRecentOrdering(int v){ if (v!=m_recentOrdering){m_recentOrdering=v; Q_EMIT recentOrderingChanged();} }
    QObject *appletInterface() const { return nullptr; } void setAppletInterface(QObject*){ }

Q_SIGNALS:
    void countChanged();
    void refreshed();
    void recentOrderingChanged();

private Q_SLOTS:
    void reload();

private:
    struct Category { QString name; QString icon; AppsModel *model; };
    QList<Category> m_categories;
    QObject *m_favorites;
    QObject *m_systemFavorites;
    int m_recentOrdering = 0;
};

class FavoritesModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QStringList favorites READ favorites WRITE setFavorites NOTIFY favoritesChanged)
public:
    enum Roles { DisplayRole = Qt::DisplayRole };
    explicit FavoritesModel(QObject *parent = nullptr);
    explicit FavoritesModel(const QString &client, QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    QStringList favorites() const { return m_favorites; }
    void setFavorites(const QStringList &f);
    Q_INVOKABLE void initForClient(const QString &client);
    Q_INVOKABLE void portOldFavorites(const QStringList &old);
    Q_INVOKABLE void trigger(int index, const QString &actionId, const QVariant &argument);
Q_SIGNALS:
    void favoritesChanged();
    void countChanged();
private:
    void load();
    void save();
    QString m_client;
    QStringList m_favorites;
};
