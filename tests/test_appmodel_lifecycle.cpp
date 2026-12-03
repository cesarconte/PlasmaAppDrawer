#include <QAbstractItemModel>
#include <QObject>
#include <QTest>
#include <QVariantList>

#include "appmodel.h"

class AppModelLifecycleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void loadsOnceAndDoesNotReloadOnModelAccess()
    {
        int loadCalls = 0;
        auto loader = [&loadCalls]() -> QList<CatalogLogic::RawGroupNode> {
            ++loadCalls;
            CatalogLogic::RawAppEntry browser{
                QStringLiteral("Navegador"),
                QStringLiteral("Explorar la web"),
                QStringLiteral("/usr/share/applications/browser.desktop"),
                QStringLiteral("internet-web-browser"),
                QStringLiteral("browser.desktop"),
                true,
                false,
                true,
                {
                    {QStringLiteral("new-window"), QStringLiteral("Nueva ventana"), QStringLiteral("window-new")},
                    {QStringLiteral("incognito"), QStringLiteral("Ventana privada"), QStringLiteral("view-private")},
                }};
            return {
                CatalogLogic::RawGroupNode{
                    QStringLiteral("Internet"),
                    QStringLiteral("applications-internet"),
                    false,
                    {browser},
                    {},
                },
            };
        };

        AppModel model(loader);
        QCOMPARE(loadCalls, 1);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.data(model.index(0, 0), Qt::DisplayRole).toString(), QStringLiteral("Internet"));

        QAbstractItemModel *sub = model.modelForRow(0);
        QVERIFY(sub != nullptr);
        QCOMPARE(sub->rowCount(), 1);
        QCOMPARE(model.modelForRow(-1), nullptr);
        QCOMPARE(model.modelForRow(1), nullptr);

        // Accessing model data multiple times must not trigger catalog reloads (RNF-01)
        const QModelIndex appIdx = sub->index(0, 0);
        QCOMPARE(sub->data(appIdx, AppsModel::NameRole).toString(), QStringLiteral("Navegador"));
        QCOMPARE(sub->data(appIdx, AppsModel::DescriptionRole).toString(), QStringLiteral("Explorar la web"));
        QCOMPARE(sub->data(appIdx, AppsModel::AppIdRole).toString(), QStringLiteral("browser.desktop"));
        QCOMPARE(sub->data(appIdx, AppsModel::UrlRole).toString(), QStringLiteral("/usr/share/applications/browser.desktop"));
        QCOMPARE(sub->data(appIdx, AppsModel::CategoryRole).toString(), QStringLiteral("Internet"));
        QCOMPARE(sub->data(appIdx, AppsModel::HasActionListRole).toBool(), true);

        const QVariantList actions = sub->data(appIdx, AppsModel::ActionListRole).toList();
        QCOMPARE(actions.size(), 2);
        QCOMPARE(actions.at(0).toMap().value(QStringLiteral("actionId")).toString(), QStringLiteral("new-window"));
        QCOMPARE(loadCalls, 1);

        // Invalid trigger indexes safely return false
        auto *appsModel = qobject_cast<AppsModel *>(sub);
        QVERIFY(appsModel != nullptr);
        QCOMPARE(appsModel->trigger(-1, QString(), QVariant()), false);
        QCOMPARE(appsModel->trigger(99, QString(), QVariant()), false);

        // Explicit refresh reloads once
        model.refresh();
        QCOMPARE(loadCalls, 2);
    }
};

QTEST_MAIN(AppModelLifecycleTest)
#include "test_appmodel_lifecycle.moc"
