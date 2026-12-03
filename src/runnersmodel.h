#pragma once

#include <KRunner/Action>
#include <KRunner/ResultsModel>
#include <KRunner/RunnerManager>
#include <qqmlregistration.h>

class RunnersModel : public KRunner::ResultsModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString query READ queryString WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(bool mergeResults READ mergeResults WRITE setMergeResults)

public:
    enum ExtraRoles {
        DescriptionRole = KRunner::ResultsModel::FavoriteCountRole + 10,
        UrlRole,
        AppIdRole,
        HasActionListRole,
        ActionListRole,
        IsApplicationRole,
        DesktopActionsRole,
    };
    Q_ENUM(ExtraRoles)

    explicit RunnersModel(QObject *parent = nullptr);

    void setQuery(const QString &q);

    bool mergeResults() const { return m_mergeResults; }
    void setMergeResults(bool m) { m_mergeResults = m; }

    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    Q_INVOKABLE bool trigger(int index, const QString &actionId = QString(), const QVariant &argument = QVariant());

Q_SIGNALS:
    void queryChanged();
    void queryFinished();
    void countChanged();

private:
    bool m_mergeResults = true;
};
