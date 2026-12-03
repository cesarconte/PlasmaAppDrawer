#pragma once

#include <QList>
#include <QString>
#include <QVariantList>

namespace CatalogLogic {

struct ServiceActionEntry {
    QString id;
    QString text;
    QString icon;
};

struct RawAppEntry {
    QString name;
    QString description;
    QString desktopPath;
    QString icon;
    QString appId;
    bool isApplication = true;
    bool noDisplay = false;
    bool showInCurrentDesktop = true;
    QList<ServiceActionEntry> actions;
};

struct RawGroupNode {
    QString name;
    QString icon;
    bool noDisplay = false;
    QList<RawAppEntry> apps;
    QList<RawGroupNode> subgroups;
};

struct AppEntry {
    QString name;
    QString description;
    QString url;
    QString icon;
    QString appId;
    QString category;
    QList<ServiceActionEntry> actions;
};

struct CategoryEntry {
    QString name;
    QString icon;
    QList<AppEntry> apps;
};

QString normalizeIconName(const QString &icon, const QString &fallback);
QList<CategoryEntry> buildCatalog(const QList<RawGroupNode> &rootGroups);
QVariantList toActionVariantList(const QList<ServiceActionEntry> &actions);

} // namespace CatalogLogic
