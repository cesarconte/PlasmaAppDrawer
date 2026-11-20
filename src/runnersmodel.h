#pragma once

#include <KRunner/Action>
#include <KRunner/ResultsModel>
#include <KRunner/RunnerManager>
#include <qqmlregistration.h>

class RunnersModel : public KRunner::ResultsModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString query READ queryString WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QObject* favoritesModel READ favoritesModel WRITE setFavoritesModel)
    Q_PROPERTY(QObject* appletInterface READ appletInterface WRITE setAppletInterface)
    Q_PROPERTY(bool mergeResults READ mergeResults WRITE setMergeResults)
public:
    enum ExtraRoles {
        DescriptionRole = KRunner::ResultsModel::FavoriteCountRole + 10,
        UrlRole,
        AppIdRole,
        FavoriteIdRole,
        HasActionListRole,
        ActionListRole,
    };

    explicit RunnersModel(QObject *parent = nullptr);

    void setQuery(const QString &q);

    QObject *favoritesModel() const { return m_favoritesModel; }
    void setFavoritesModel(QObject *f) { m_favoritesModel = f; }
    QObject *appletInterface() const { return m_appletInterface; }
    void setAppletInterface(QObject *a) { m_appletInterface = a; }
    bool mergeResults() const { return m_mergeResults; }
    void setMergeResults(bool m) { m_mergeResults = m; }

    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    Q_INVOKABLE QAbstractItemModel *modelForRow(int row) { Q_UNUSED(row); return this; }
    Q_INVOKABLE bool trigger(int index, const QString &actionId = QString(), const QVariant &argument = QVariant());

Q_SIGNALS:
    void queryChanged();
    void queryFinished();
    void countChanged();

private:
    QObject *m_favoritesModel = nullptr;
    QObject *m_appletInterface = nullptr;
    bool m_mergeResults = true;
};
