#include "runnersmodel.h"

#include <KRunner/RunnerManager>
#include <KRunner/ResultsModel>

RunnersModel::RunnersModel(QObject *parent) : QObject(parent) {
    m_manager = new KRunner::RunnerManager(this);
    m_results = new KRunner::ResultsModel(this);
    m_results->setRunnerManager(m_manager);
    m_results->setLimit(50);
    connect(m_results, &KRunner::ResultsModel::queryingChanged, this, [this]() {
        if (!m_results->querying()) {
            Q_EMIT queryFinished();
            Q_EMIT countChanged();
        }
    });
    connect(m_results, &QAbstractItemModel::rowsInserted, this, &RunnersModel::countChanged);
    connect(m_results, &QAbstractItemModel::rowsRemoved, this, &RunnersModel::countChanged);
    connect(m_results, &QAbstractItemModel::modelReset, this, &RunnersModel::countChanged);
}

void RunnersModel::setQuery(const QString &q) {
    if (m_query == q) return;
    m_query = q;
    m_results->setQueryString(q);
    Q_EMIT queryChanged(q);
}
