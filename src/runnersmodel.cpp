#include "runnersmodel.h"

#include "actionguard.h"
#include "cataloglogic.h"
#include "logging.h"

#include <KIO/ApplicationLauncherJob>
#include <KRunner/AbstractRunner>
#include <KRunner/QueryMatch>
#include <KRunner/RunnerManager>
#include <KService>
#include <KServiceAction>

#include <QFileInfo>
#include <QUrl>

namespace {

KService::Ptr resolveMatchService(const KRunner::QueryMatch &match)
{
    if (!match.isValid()) {
        return {};
    }

    const QString dataStr = match.data().toString();
    const QString storageId = ActionGuard::extractStorageId(dataStr);
    if (!storageId.isEmpty() && (storageId.endsWith(QStringLiteral(".desktop"), Qt::CaseInsensitive)
                                 || (match.runner() && match.runner()->id() == QLatin1String("krunner_services")))) {
        KService::Ptr service = KService::serviceByDesktopPath(storageId);
        if (!service || !service->isValid()) {
            service = KService::serviceByStorageId(storageId);
        }
        if (service && service->isValid() && service->isApplication()) {
            return service;
        }
    }

    if (!match.urls().isEmpty()) {
        const QString local = ActionGuard::normalizeLocalFilePath(match.urls().constFirst().toString());
        if (!local.isEmpty() && local.endsWith(QStringLiteral(".desktop"), Qt::CaseInsensitive) && QFileInfo::exists(local)) {
            KService::Ptr service = KService::serviceByDesktopPath(local);
            if (!service || !service->isValid()) {
                service = new KService(local);
            }
            if (service && service->isValid() && service->isApplication()) {
                return service;
            }
        }
    }

    return {};
}

} // namespace

RunnersModel::RunnersModel(QObject *parent)
    : KRunner::ResultsModel(parent)
{
    auto *mgr = new KRunner::RunnerManager(this);
    setRunnerManager(mgr);
    setLimit(50);

    connect(this, &KRunner::ResultsModel::queryingChanged, this, [this]() {
        if (!querying()) {
            Q_EMIT queryFinished();
            Q_EMIT countChanged();
        }
    });
    connect(this, &QAbstractItemModel::rowsInserted, this, &RunnersModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &RunnersModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &RunnersModel::countChanged);
}

void RunnersModel::setQuery(const QString &q)
{
    const QString effective = q.trimmed().isEmpty() ? QString() : q;
    if (effective == queryString()) {
        return;
    }
    Q_EMIT queryChanged();
    setQueryString(effective);
    if (effective.isEmpty() || !querying()) {
        Q_EMIT queryFinished();
    }
}

QHash<int, QByteArray> RunnersModel::roleNames() const
{
    auto roles = KRunner::ResultsModel::roleNames();
    roles.insert(DescriptionRole, "description");
    roles.insert(UrlRole, "url");
    roles.insert(AppIdRole, "appId");
    roles.insert(HasActionListRole, "hasActionList");
    roles.insert(ActionListRole, "actionList");
    roles.insert(IsApplicationRole, "isApplication");
    roles.insert(DesktopActionsRole, "desktopActions");
    return roles;
}

QVariant RunnersModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }

    switch (role) {
    case DescriptionRole:
        return KRunner::ResultsModel::data(index, KRunner::ResultsModel::SubtextRole);
    case UrlRole: {
        const KRunner::QueryMatch match = getQueryMatch(index);
        if (const KService::Ptr service = resolveMatchService(match)) {
            if (!service->entryPath().isEmpty()) {
                return service->entryPath();
            }
        }
        if (!match.urls().isEmpty()) {
            return match.urls().constFirst().toString();
        }
        return QString();
    }
    case AppIdRole: {
        const KRunner::QueryMatch match = getQueryMatch(index);
        if (const KService::Ptr service = resolveMatchService(match)) {
            if (!service->desktopEntryName().isEmpty()) {
                return service->desktopEntryName();
            }
        }
        if (!match.urls().isEmpty()) {
            return match.urls().constFirst().fileName();
        }
        return QString();
    }
    case IsApplicationRole: {
        const KRunner::QueryMatch match = getQueryMatch(index);
        return static_cast<bool>(resolveMatchService(match));
    }
    case HasActionListRole: {
        const KRunner::QueryMatch match = getQueryMatch(index);
        return !match.actions().isEmpty();
    }
    case ActionListRole: {
        const KRunner::QueryMatch match = getQueryMatch(index);
        QVariantList list;
        for (const KRunner::Action &act : match.actions()) {
            QVariantMap map;
            map.insert(QStringLiteral("text"), act.text());
            map.insert(QStringLiteral("icon"), act.iconSource());
            map.insert(QStringLiteral("actionId"), act.id());
            map.insert(QStringLiteral("actionArgument"), QVariant());
            list.append(map);
        }
        return list;
    }
    case DesktopActionsRole: {
        const KRunner::QueryMatch match = getQueryMatch(index);
        const KService::Ptr service = resolveMatchService(match);
        if (!service) {
            return QVariantList();
        }
        QList<CatalogLogic::ServiceActionEntry> entries;
        for (const KServiceAction &act : service->actions()) {
            if (act.noDisplay()) {
                continue;
            }
            entries.append({ActionGuard::makeDesktopActionId(act.name()), act.text(), act.icon()});
        }
        return CatalogLogic::toActionVariantList(entries);
    }
    default:
        return KRunner::ResultsModel::data(index, role);
    }
}

bool RunnersModel::trigger(int index, const QString &actionId, const QVariant &argument)
{
    Q_UNUSED(argument);

    auto *mgr = runnerManager();
    const QModelIndex idx = this->index(index, 0);
    if (!mgr || !idx.isValid()) {
        return false;
    }

    const KRunner::QueryMatch match = getQueryMatch(idx);
    if (!match.isValid() || !match.isEnabled()) {
        return false;
    }

    const QString desktopActionName = ActionGuard::parseDesktopActionId(actionId);
    if (!desktopActionName.isEmpty()) {
        const KService::Ptr service = resolveMatchService(match);
        if (!service) {
            return false;
        }
        for (const KServiceAction &act : service->actions()) {
            if (act.name() == desktopActionName) {
                auto *job = new KIO::ApplicationLauncherJob(act);
                job->start();
                return true;
            }
        }
        qCWarning(lcAppDrawer) << "Acción rápida no encontrada en resultado de búsqueda:" << desktopActionName;
        return false;
    }

    KRunner::Action selectedAction;
    if (!actionId.isEmpty()) {
        for (const KRunner::Action &act : match.actions()) {
            if (act.id() == actionId) {
                selectedAction = act;
                break;
            }
        }
    }

    return mgr->run(match, selectedAction);
}
