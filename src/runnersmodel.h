#pragma once
#include <QObject>
#include <QAbstractItemModel>
#include <KRunner/RunnerManager>
#include <KRunner/ResultsModel>
#include <qqmlregistration.h>

class RunnersModel : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(QAbstractItemModel* model READ model CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QObject* favoritesModel READ favoritesModel WRITE setFavoritesModel)
    Q_PROPERTY(QObject* appletInterface READ appletInterface WRITE setAppletInterface)
    Q_PROPERTY(bool mergeResults READ mergeResults WRITE setMergeResults)
public:
    explicit RunnersModel(QObject *parent = nullptr);
    QString query() const { return m_query; }
    void setQuery(const QString &q);
    QAbstractItemModel *model() const { return m_results; }
    int count() const { return m_results ? m_results->rowCount() : 0; }
    QObject *favoritesModel() const { return nullptr; } void setFavoritesModel(QObject*){ }
    QObject *appletInterface() const { return nullptr; } void setAppletInterface(QObject*){ }
    bool mergeResults() const { return true; } void setMergeResults(bool){ }
    Q_INVOKABLE QAbstractItemModel *modelForRow(int row) { Q_UNUSED(row); return m_results; }
Q_SIGNALS:
    void queryChanged(const QString &query);
    void countChanged();
    void queryFinished();
private:
    QString m_query;
    KRunner::RunnerManager *m_manager = nullptr;
    KRunner::ResultsModel *m_results = nullptr;
};
