#include "appmodel.h"

#include "logging.h"

#include <KIO/ApplicationLauncherJob>
#include <KService>
#include <KServiceAction>
#include <KServiceGroup>
#include <KSycoca>

#include <QElapsedTimer>
#include <QFileInfo>
#include <QIcon>

namespace {

CatalogLogic::RawGroupNode readServiceGroup(const KServiceGroup::Ptr &group)
{
    CatalogLogic::RawGroupNode node;
    if (!group || !group->isValid() || group->noDisplay()) {
        node.noDisplay = true;
        return node;
    }

    node.name = group->caption().isEmpty() ? group->name() : group->caption();
    node.icon = group->icon();
    node.noDisplay = group->noDisplay();

    for (const KSycocaEntry::Ptr &entry : group->entries(true, true)) {
        if (!entry) {
            continue;
        }
        if (entry->isType(KST_KServiceGroup)) {
            auto subGroup = KServiceGroup::Ptr(static_cast<KServiceGroup *>(entry.data()));
            if (subGroup && subGroup->isValid() && !subGroup->noDisplay()) {
                node.subgroups.append(readServiceGroup(subGroup));
            }
        } else if (entry->isType(KST_KService)) {
            auto service = KService::Ptr(static_cast<KService *>(entry.data()));
            if (!service || !service->isValid()) {
                continue;
            }
            CatalogLogic::RawAppEntry raw;
            raw.name = service->name();
            raw.description = service->comment();
            raw.desktopPath = service->entryPath();
            raw.icon = service->icon();
            raw.appId = service->desktopEntryName();
            raw.isApplication = service->isApplication();
            raw.noDisplay = service->noDisplay();
            raw.showInCurrentDesktop = service->showInCurrentDesktop();

            for (const KServiceAction &act : service->actions()) {
                if (act.noDisplay()) {
                    continue;
                }
                raw.actions.append({act.name(), act.text(), act.icon()});
            }
            node.apps.append(raw);
        }
    }

    return node;
}

QList<CatalogLogic::RawGroupNode> loadSystemCatalog()
{
    KSycoca::self()->ensureCacheValid();
    QList<CatalogLogic::RawGroupNode> groups;

    KServiceGroup::Ptr root = KServiceGroup::root();
    if (!root || !root->isValid()) {
        return groups;
    }

    for (const KSycocaEntry::Ptr &entry : root->entries(true, true)) {
        if (!entry || !entry->isType(KST_KServiceGroup)) {
            continue;
        }
        auto group = KServiceGroup::Ptr(static_cast<KServiceGroup *>(entry.data()));
        if (!group || !group->isValid() || group->noDisplay()) {
            continue;
        }
        groups.append(readServiceGroup(group));
    }
    return groups;
}

KService::Ptr resolveService(const CatalogLogic::AppEntry &app)
{
    KService::Ptr service;
    if (!app.url.isEmpty()) {
        service = KService::serviceByDesktopPath(app.url);
    }
    if (!service && !app.appId.isEmpty()) {
        service = KService::serviceByStorageId(app.appId);
    }
    if (!service && !app.url.isEmpty() && QFileInfo::exists(app.url)) {
        service = new KService(app.url);
    }
    return service;
}

} // namespace

AppsModel::AppsModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AppsModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_apps.size());
}

QVariant AppsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_apps.size()) {
        return {};
    }
    const CatalogLogic::AppEntry &app = m_apps.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
    case TitleRole:
        return app.name;
    case DescriptionRole:
        return app.description;
    case UrlRole:
        return app.url;
    case IconRole:
    case Qt::DecorationRole:
        return QIcon::fromTheme(app.icon);
    case AppIdRole:
        return app.appId;
    case CategoryRole:
        return app.category;
    case HasActionListRole:
        return !app.actions.isEmpty();
    case ActionListRole:
        return CatalogLogic::toActionVariantList(app.actions);
    default:
        return {};
    }
}

QHash<int, QByteArray> AppsModel::roleNames() const
{
    return {
        {Qt::DisplayRole, "display"},
        {Qt::DecorationRole, "decoration"},
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {UrlRole, "url"},
        {IconRole, "icon"},
        {AppIdRole, "appId"},
        {CategoryRole, "category"},
        {HasActionListRole, "hasActionList"},
        {ActionListRole, "actionList"},
        {TitleRole, "title"},
    };
}

bool AppsModel::trigger(int index, const QString &actionId, const QVariant &argument)
{
    Q_UNUSED(argument);
    if (index < 0 || index >= m_apps.size()) {
        return false;
    }

    const KService::Ptr service = resolveService(m_apps.at(index));
    if (!service || !service->isValid()) {
        qCWarning(lcAppDrawer) << "No se pudo resolver servicio para lanzar aplicación en índice" << index;
        return false;
    }

    if (!actionId.isEmpty()) {
        for (const KServiceAction &act : service->actions()) {
            if (act.name() == actionId) {
                auto *job = new KIO::ApplicationLauncherJob(act);
                job->start();
                return true;
            }
        }
        qCWarning(lcAppDrawer) << "Acción rápida no encontrada:" << actionId;
        return false;
    }

    auto *job = new KIO::ApplicationLauncherJob(service);
    job->start();
    return true;
}

AppModel::AppModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_loader(loadSystemCatalog)
{
    reload();
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, &AppModel::reload);
}

AppModel::AppModel(CatalogLoader loader, QObject *parent)
    : QAbstractListModel(parent)
    , m_loader(std::move(loader))
{
    reload();
}

AppModel::~AppModel() = default;

int AppModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_categories.size());
}

QVariant AppModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_categories.size()) {
        return {};
    }
    const Category &cat = m_categories.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
        return cat.name;
    case Qt::DecorationRole:
        return QIcon::fromTheme(cat.icon);
    default:
        return {};
    }
}

QHash<int, QByteArray> AppModel::roleNames() const
{
    return {
        {Qt::DisplayRole, "display"},
        {Qt::DecorationRole, "decoration"},
    };
}

QAbstractItemModel *AppModel::modelForRow(int row)
{
    if (row < 0 || row >= m_categories.size()) {
        return nullptr;
    }
    return m_categories.at(row).model;
}

void AppModel::refresh()
{
    reload();
}

void AppModel::reload()
{
    QElapsedTimer timer;
    timer.start();

    beginResetModel();
    for (Category &c : m_categories) {
        delete c.model;
    }
    m_categories.clear();

    const QList<CatalogLogic::RawGroupNode> rawGroups = m_loader ? m_loader() : QList<CatalogLogic::RawGroupNode>{};
    const QList<CatalogLogic::CategoryEntry> built = CatalogLogic::buildCatalog(rawGroups);

    m_categories.reserve(built.size());
    for (const CatalogLogic::CategoryEntry &entry : built) {
        Category cat;
        cat.name = entry.name;
        cat.icon = entry.icon;
        cat.model = new AppsModel(this);
        cat.model->m_apps = entry.apps;
        m_categories.append(cat);
    }

    endResetModel();
    qCDebug(lcAppDrawer) << "Catálogo cargado:" << m_categories.size() << "categorías en" << timer.elapsed() << "ms";
    Q_EMIT countChanged();
    Q_EMIT refreshed();
}
