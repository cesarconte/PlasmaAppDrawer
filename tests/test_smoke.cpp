#include <QObject>
#include <QTest>

class SmokeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void qtTestEnvironmentReady()
    {
        QVERIFY(true);
        QCOMPARE(1 + 1, 2);
    }
};

QTEST_GUILESS_MAIN(SmokeTest)
#include "test_smoke.moc"
