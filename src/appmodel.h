#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QVariant>
#include <qqmlregistration.h>

#include <functional>

#include "cataloglogic.h"

class AppsModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        DisplayRole = Qt::DisplayRole,
        DecorationRole = Qt::DecorationRole,
        NameRole = Qt::UserRole + 1,
        DescriptionRole = Qt::UserRole + 2,
        AppIdRole = Qt::UserRole + 3,
        IconRole = Qt::UserRole + 4,
        CategoryRole = Qt::UserRole + 5,
        HasActionListRole = Qt::UserRole + 8,
        ActionListRole = Qt::UserRole + 9,
        UrlRole = Qt::UserRole + 10,
        TitleRole = Qt::UserRole + 13,
    };
    Q_ENUM(Roles)

    explicit AppsModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE bool trigger(int index, const QString &actionId, const QVariant &argument);

Q_SIGNALS:
    void countChanged();

private:
    QList<CatalogLogic::AppEntry> m_apps;
    friend class AppModel;
};

class AppModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    using CatalogLoader = std::function<QList<CatalogLogic::RawGroupNode>()>;

    enum Roles {
        DisplayRole = Qt::DisplayRole,
        DecorationRole = Qt::DecorationRole,
    };
    Q_ENUM(Roles)

    explicit AppModel(QObject *parent = nullptr);
    explicit AppModel(CatalogLoader loader, QObject *parent = nullptr);
    ~AppModel() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QAbstractItemModel *modelForRow(int row);
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void countChanged();
    void refreshed();

private Q_SLOTS:
    void reload();

private:
    struct Category {
        QString name;
        QString icon;
        AppsModel *model = nullptr;
    };

    CatalogLoader m_loader;
    QList<Category> m_categories;
};
