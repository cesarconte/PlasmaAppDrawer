#include "cataloglogic.h"

#include <QSet>
#include <QVariantMap>

#include <algorithm>
#include <functional>

namespace CatalogLogic {

QString normalizeIconName(const QString &icon, const QString &fallback)
{
    const QString trimmed = icon.trimmed();
    return trimmed.isEmpty() ? fallback : trimmed;
}

namespace {

QList<ServiceActionEntry> filterValidActions(const QList<ServiceActionEntry> &rawActions)
{
    QList<ServiceActionEntry> valid;
    for (const ServiceActionEntry &act : rawActions) {
        if (act.id.trimmed().isEmpty() || act.text.trimmed().isEmpty()) {
            continue;
        }
        valid.append(act);
    }
    return valid;
}

QString deduplicationKey(const RawAppEntry &raw)
{
    if (!raw.appId.trimmed().isEmpty()) {
        return raw.appId.trimmed();
    }
    if (!raw.desktopPath.trimmed().isEmpty()) {
        return raw.desktopPath.trimmed();
    }
    return raw.name.trimmed();
}

} // namespace

QList<CategoryEntry> buildCatalog(const QList<RawGroupNode> &rootGroups)
{
    QList<CategoryEntry> categories;

    for (const RawGroupNode &rootGroup : rootGroups) {
        if (rootGroup.noDisplay) {
            continue;
        }
        const QString categoryName = rootGroup.name.trimmed();
        if (categoryName.isEmpty()) {
            continue;
        }

        CategoryEntry cat;
        cat.name = categoryName;
        cat.icon = normalizeIconName(rootGroup.icon, QStringLiteral("folder"));

        QSet<QString> seenApps;
        std::function<void(const RawGroupNode &)> collectGroup = [&](const RawGroupNode &node) {
            if (node.noDisplay) {
                return;
            }
            for (const RawAppEntry &raw : node.apps) {
                if (!raw.isApplication || raw.noDisplay || !raw.showInCurrentDesktop) {
                    continue;
                }
                const QString key = deduplicationKey(raw);
                if (key.isEmpty() || seenApps.contains(key)) {
                    continue;
                }
                seenApps.insert(key);

                AppEntry app;
                app.name = raw.name;
                app.description = raw.description;
                app.url = raw.desktopPath;
                app.icon = normalizeIconName(raw.icon, QStringLiteral("application-x-executable"));
                app.appId = raw.appId;
                app.category = cat.name;
                app.actions = filterValidActions(raw.actions);
                cat.apps.append(app);
            }
            for (const RawGroupNode &sub : node.subgroups) {
                collectGroup(sub);
            }
        };

        collectGroup(rootGroup);

        if (cat.apps.isEmpty()) {
            continue;
        }

        std::sort(cat.apps.begin(), cat.apps.end(), [](const AppEntry &a, const AppEntry &b) {
            return QString::localeAwareCompare(a.name, b.name) < 0;
        });

        categories.append(cat);
    }

    std::sort(categories.begin(), categories.end(), [](const CategoryEntry &a, const CategoryEntry &b) {
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });

    return categories;
}

QVariantList toActionVariantList(const QList<ServiceActionEntry> &actions)
{
    QVariantList result;
    result.reserve(actions.size());
    for (const ServiceActionEntry &act : actions) {
        if (act.id.trimmed().isEmpty() || act.text.trimmed().isEmpty()) {
            continue;
        }
        QVariantMap map;
        map.insert(QStringLiteral("text"), act.text);
        map.insert(QStringLiteral("icon"), act.icon);
        map.insert(QStringLiteral("actionId"), act.id);
        map.insert(QStringLiteral("actionArgument"), QVariant());
        result.append(map);
    }
    return result;
}

} // namespace CatalogLogic
