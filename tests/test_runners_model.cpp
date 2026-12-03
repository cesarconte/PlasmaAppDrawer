#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include "runnersmodel.h"

class RunnersModelTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void exposesExpectedRolesAndGuardsInvalidQueriesAndTriggers()
    {
        RunnersModel model;
        const QHash<int, QByteArray> roles = model.roleNames();

        QVERIFY(roles.values().contains("description"));
        QVERIFY(roles.values().contains("url"));
        QVERIFY(roles.values().contains("appId"));
        QVERIFY(roles.values().contains("hasActionList"));
        QVERIFY(roles.values().contains("actionList"));
        QVERIFY(roles.values().contains("isApplication"));
        QVERIFY(roles.values().contains("desktopActions"));

        // Whitespace-only query must be ignored cleanly without starting a KRunner query
        QSignalSpy querySpy(&model, &RunnersModel::queryChanged);
        model.setQuery(QStringLiteral("   \t  "));
        QCOMPARE(model.queryString(), QString());
        QCOMPARE(model.querying(), false);
        QCOMPARE(querySpy.count(), 0);

        // Invalid index data and trigger calls must fail safely
        QVERIFY(!model.data(QModelIndex(), RunnersModel::IsApplicationRole).isValid());
        QVERIFY(!model.data(QModelIndex(), RunnersModel::DesktopActionsRole).isValid());
        QCOMPARE(model.trigger(-1, QString(), QVariant()), false);
        QCOMPARE(model.trigger(99, QStringLiteral("_desktop_action:open"), QVariant()), false);
    }
};

QTEST_MAIN(RunnersModelTest)
#include "test_runners_model.moc"
