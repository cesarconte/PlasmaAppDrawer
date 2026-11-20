#include "runnersmodel.h"

#include <KRunner/AbstractRunner>
#include <KRunner/QueryMatch>
#include <KRunner/RunnerManager>

RunnersModel::RunnersModel(QObject *parent) : KRunner::ResultsModel(parent) {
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

void RunnersModel::setQuery(const QString &q) {
    if (q == queryString()) {
        return;
    }
    Q_EMIT queryChanged();
    setQueryString(q);
    if (q.trimmed().isEmpty() || !querying()) {
        Q_EMIT queryFinished();
    }
}

QHash<int, QByteArray> RunnersModel::roleNames() const {
    auto roles = KRunner::ResultsModel::roleNames();
    roles.insert(DescriptionRole, "description");
    roles.insert(UrlRole, "url");
    roles.insert(AppIdRole, "appId");
    roles.insert(FavoriteIdRole, "favoriteId");
    roles.insert(HasActionListRole, "hasActionList");
    roles.insert(ActionListRole, "actionList");
    return roles;
}

QVariant RunnersModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) {
        return {};
    }
    switch (role) {
        case DescriptionRole:
            return KRunner::ResultsModel::data(index, KRunner::ResultsModel::SubtextRole);
        case UrlRole: {
            const KRunner::QueryMatch match = getQueryMatch(index);
            if (!match.urls().isEmpty()) {
                return match.urls().constFirst().toString();
            }
            const QString dataStr = match.data().toString();
            if (dataStr.endsWith(QStringLiteral(".desktop"))) {
                return QString(QStringLiteral("applications:") + dataStr);
            }
            return QString();
        }
        case AppIdRole: {
            const KRunner::QueryMatch match = getQueryMatch(index);
            if (match.runner() && match.runner()->id() == QLatin1String("krunner_services")) {
                QString dataStr = match.data().toString();
                if (dataStr.startsWith(QStringLiteral("applications:"))) {
                    dataStr = dataStr.mid(QStringLiteral("applications:").size());
                }
                if (!dataStr.isEmpty()) {
                    return dataStr;
                }
            }
            if (!match.urls().isEmpty()) {
                return match.urls().constFirst().fileName();
            }
            return QString();
        }
        case FavoriteIdRole: {
            const KRunner::QueryMatch match = getQueryMatch(index);
            if (match.runner() && match.runner()->id() == QLatin1String("krunner_services")) {
                const QString dataStr = match.data().toString();
                if (!dataStr.isEmpty()) {
                    return dataStr.startsWith(QStringLiteral("applications:"))
                        ? dataStr
                        : QString(QStringLiteral("applications:") + dataStr);
                }
            }
            if (!match.urls().isEmpty()) {
                return match.urls().constFirst().toString();
            }
            return match.id();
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
        default:
            return KRunner::ResultsModel::data(index, role);
    }
}

bool RunnersModel::trigger(int index, const QString &actionId, const QVariant &argument) {
    Q_UNUSED(argument);

    auto *mgr = runnerManager();
    QModelIndex idx = this->index(index, 0);
    if (!mgr || !idx.isValid()) {
        return false;
    }

    KRunner::QueryMatch match = getQueryMatch(idx);
    if (!match.isValid() || !match.isEnabled()) {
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
