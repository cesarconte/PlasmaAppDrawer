#include "appmodel.h"

#include <KService>
#include <KServiceAction>
#include <KServiceGroup>
#include <KSycoca>
#include <KConfig>
#include <KConfigGroup>
#include <KIO/ApplicationLauncherJob>
#include <QFileInfo>
#include <QIcon>
#include <QUrl>
#include <QSet>
#include <algorithm>
#include <functional>

AppsModel::AppsModel(QObject *parent) : QAbstractListModel(parent) {}

int AppsModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_apps.size();
}

QVariant AppsModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_apps.size()) return {};
    const App &a = m_apps.at(index.row());
    switch (role) {
        case Qt::DisplayRole:
        case NameRole:
        case TitleRole:
            return a.name;
        case DescriptionRole:
            return a.description;
        case UrlRole:
            return a.url;
        case IconRole:
        case Qt::DecorationRole:
            return QIcon::fromTheme(a.icon.isEmpty() ? QStringLiteral("application-x-executable") : a.icon);
        case AppIdRole:
            return a.appId;
        case CategoryRole:
            return a.category;
        case PluginNameRole:
            return QString();
        case FavoriteIdRole:
            return QString();
        case HasActionListRole:
            return false;
        case ActionListRole:
            return QVariantList();
        case CheckedRole:
            return false;
        case EnabledRole:
            return true;
        default:
            return {};
    }
}

QHash<int, QByteArray> AppsModel::roleNames() const {
    return {
        {Qt::DisplayRole, "display"},
        {Qt::DecorationRole, "decoration"},
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {UrlRole, "url"},
        {IconRole, "icon"},
        {AppIdRole, "appId"},
        {CategoryRole, "category"},
        {PluginNameRole, "pluginName"},
        {FavoriteIdRole, "favoriteId"},
        {HasActionListRole, "hasActionList"},
        {ActionListRole, "actionList"},
        {CheckedRole, "checked"},
        {EnabledRole, "enabled"},
        {TitleRole, "title"},
    };
}

void AppsModel::trigger(int index, const QString &actionId, const QVariant &argument) {
    Q_UNUSED(argument);
    if (index < 0 || index >= m_apps.size()) return;
    const App &a = m_apps.at(index);

    KService::Ptr service;
    if (!a.url.isEmpty()) {
        service = KService::serviceByDesktopPath(a.url);
    }
    if (!service && !a.appId.isEmpty()) {
        service = KService::serviceByStorageId(a.appId);
    }
    if (!service && !a.url.isEmpty() && QFileInfo::exists(a.url)) {
        service = new KService(a.url);
    }
    if (!service || !service->isValid()) return;

    if (!actionId.isEmpty()) {
        for (const KServiceAction &act : service->actions()) {
            if (act.name() == actionId) {
                auto *job = new KIO::ApplicationLauncherJob(act);
                job->start();
                return;
            }
        }
    }

    auto *job = new KIO::ApplicationLauncherJob(service);
    job->start();
}

AppModel::AppModel(QObject *parent) : QAbstractListModel(parent) {
    m_favorites = new FavoritesModel(QStringLiteral("appdrawer"), this);
    m_systemFavorites = new FavoritesModel(QStringLiteral("appdrawer-system"), this);
    reload();
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, &AppModel::reload);
}

AppModel::~AppModel() = default;

int AppModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_categories.size();
}

QVariant AppModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_categories.size()) return {};
    const Category &c = m_categories.at(index.row());
    switch (role) {
        case Qt::DisplayRole:
            return c.name;
        case Qt::DecorationRole:
            return QIcon::fromTheme(c.icon.isEmpty() ? QStringLiteral("folder") : c.icon);
        default:
            return {};
    }
}

QHash<int, QByteArray> AppModel::roleNames() const {
    return {{Qt::DisplayRole, "display"}, {Qt::DecorationRole, "decoration"}};
}

QAbstractItemModel *AppModel::modelForRow(int row) {
    if (row < 0 || row >= m_categories.size()) return nullptr;
    return m_categories.at(row).model;
}

void AppModel::refresh() { reload(); }

void AppModel::reload() {
    beginResetModel();
    for (auto &c : m_categories) delete c.model;
    m_categories.clear();

    KSycoca::self()->ensureCacheValid();

    KServiceGroup::Ptr root = KServiceGroup::root();
    if (root && root->isValid()) {
        for (const KSycocaEntry::Ptr &e : root->entries(true, true)) {
            if (!e || !e->isType(KST_KServiceGroup)) continue;
            auto g = KServiceGroup::Ptr(static_cast<KServiceGroup*>(e.data()));
            if (!g || !g->isValid() || g->noDisplay()) continue;
            Category cat;
            cat.name = g->caption();
            if (cat.name.isEmpty()) cat.name = g->name();
            cat.icon = g->icon();
            cat.model = new AppsModel(this);

            QSet<QString> seenApps;
            std::function<void(const KServiceGroup::Ptr &)> collectApps = [&](const KServiceGroup::Ptr &group) {
                if (!group || !group->isValid() || group->noDisplay()) return;
                for (const KSycocaEntry::Ptr &ae : group->entries(true, true)) {
                    if (!ae) continue;
                    if (ae->isType(KST_KServiceGroup)) {
                        collectApps(KServiceGroup::Ptr(static_cast<KServiceGroup*>(ae.data())));
                    } else if (ae->isType(KST_KService)) {
                        auto s = KService::Ptr(static_cast<KService*>(ae.data()));
                        if (!s || !s->isValid() || !s->isApplication() || s->noDisplay()) continue;
                        const QString key = s->desktopEntryName().isEmpty() ? s->entryPath() : s->desktopEntryName();
                        if (seenApps.contains(key)) continue;
                        seenApps.insert(key);
                        AppsModel::App a;
                        a.name = s->name();
                        a.description = s->comment();
                        a.url = s->entryPath();
                        a.icon = s->icon();
                        a.appId = s->desktopEntryName();
                        a.category = cat.name;
                        cat.model->m_apps.append(a);
                    }
                }
            };
            collectApps(g);

            std::sort(cat.model->m_apps.begin(), cat.model->m_apps.end(), [](const AppsModel::App &a, const AppsModel::App &b) {
                return QString::localeAwareCompare(a.name, b.name) < 0;
            });

            if (!cat.model->m_apps.isEmpty()) m_categories.append(cat);
            else delete cat.model;
        }
    }

    std::sort(m_categories.begin(), m_categories.end(), [](const Category &a, const Category &b) {
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });

    endResetModel();
    Q_EMIT countChanged();
    Q_EMIT refreshed();
}

FavoritesModel::FavoritesModel(QObject *parent) : QAbstractListModel(parent) {
    load();
}

FavoritesModel::FavoritesModel(const QString &client, QObject *parent) : QAbstractListModel(parent), m_client(client) {
    load();
}

int FavoritesModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_favorites.size();
}

QVariant FavoritesModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_favorites.size()) return {};
    if (role == Qt::DisplayRole) return m_favorites.at(index.row());
    return {};
}

QHash<int, QByteArray> FavoritesModel::roleNames() const {
    return {{Qt::DisplayRole, "display"}};
}

void FavoritesModel::setFavorites(const QStringList &f) {
    if (m_favorites == f) return;
    beginResetModel();
    m_favorites = f;
    endResetModel();
    Q_EMIT favoritesChanged();
    Q_EMIT countChanged();
    save();
}

void FavoritesModel::initForClient(const QString &client) {
    m_client = client;
    load();
}

void FavoritesModel::portOldFavorites(const QStringList &old) {
    if (m_favorites.isEmpty() && !old.isEmpty()) setFavorites(old);
}

void FavoritesModel::trigger(int index, const QString &actionId, const QVariant &argument) {
    Q_UNUSED(actionId); Q_UNUSED(argument);
    if (index < 0 || index >= m_favorites.size()) return;
    QString fav = m_favorites.at(index);
    if (fav.startsWith(QStringLiteral("applications:"))) {
        fav = fav.mid(QStringLiteral("applications:").size());
    }
    KService::Ptr service = KService::serviceByStorageId(fav);
    if (!service) {
        service = KService::serviceByDesktopPath(fav);
    }
    if (!service && QFileInfo::exists(fav)) {
        service = new KService(fav);
    }
    if (service && service->isValid()) {
        auto *job = new KIO::ApplicationLauncherJob(service);
        job->start();
    }
}

void FavoritesModel::load() {
    KConfig cfg(m_client.isEmpty() ? QStringLiteral("appdrawer-favorites") : m_client, KConfig::SimpleConfig);
    KConfigGroup g = cfg.group(QStringLiteral("General"));
    m_favorites = g.readEntry("favorites", QStringList());
}

void FavoritesModel::save() {
    KConfig cfg(m_client.isEmpty() ? QStringLiteral("appdrawer-favorites") : m_client, KConfig::SimpleConfig);
    KConfigGroup g = cfg.group(QStringLiteral("General"));
    g.writeEntry("favorites", m_favorites);
    cfg.sync();
}
