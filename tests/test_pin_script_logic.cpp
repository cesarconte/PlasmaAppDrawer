#include <QObject>
#include <QTest>

#include "pinscriptlogic.h"

class PinScriptLogicTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void normalizesValidIdsAndRejectsInjectionPayloads()
    {
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("org.kde.dolphin")),
                 QStringLiteral("applications:org.kde.dolphin.desktop"));
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("applications:firefox.desktop")),
                 QStringLiteral("applications:firefox.desktop"));
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("/usr/share/applications/org.kde.kate.desktop")),
                 QStringLiteral("applications:org.kde.kate.desktop"));
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("file:///home/user/.local/share/applications/app_1-2.desktop")),
                 QStringLiteral("applications:app_1-2.desktop"));
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("My App+.desktop")),
                 QStringLiteral("applications:My App+.desktop"));
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("/home/u/.local/share/applications/wine/My App.desktop")),
                 QStringLiteral("applications:My App.desktop"));

        // Malicious or invalid inputs
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QString()), QString());
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("   ")), QString());
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("foo,bar.desktop")), QString());
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("foo';alert(1);//.desktop")), QString());
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("foo\".desktop")), QString());
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("foo\nbar.desktop")), QString());
        QCOMPARE(PinScriptLogic::normalizeLauncherId(QStringLiteral("https://example.com")), QString());
    }

    void checksContainsLauncherCaseInsensitively()
    {
        const QStringList launchers{
            QStringLiteral("preferred://filemanager"),
            QStringLiteral("applications:Antigravity.desktop"),
            QStringLiteral("applications:org.kde.elisa.desktop"),
        };

        QCOMPARE(PinScriptLogic::containsLauncher(launchers, QStringLiteral("antigravity.desktop")), true);
        QCOMPARE(PinScriptLogic::containsLauncher(launchers, QStringLiteral("applications:org.kde.elisa.desktop")), true);
        QCOMPARE(PinScriptLogic::containsLauncher(launchers, QStringLiteral("/usr/share/applications/org.kde.elisa.desktop")), true);
        QCOMPARE(PinScriptLogic::containsLauncher(launchers, QStringLiteral("firefox.desktop")), false);
        QCOMPARE(PinScriptLogic::containsLauncher(launchers, QStringLiteral("bad';payload")), false);
    }

    void buildsScriptsAndParsesJsonOutputs()
    {
        const QString readScript = PinScriptLogic::buildReadScript(0, 4);
        QVERIFY(readScript.contains(QStringLiteral("org.kde.plasma.icontasks")));
        QVERIFY(readScript.contains(QStringLiteral("org.kde.plasma.taskmanager")));
        QVERIFY(readScript.contains(QStringLiteral("targetLocationName = \"bottom\"")));

        const QString topScript = PinScriptLogic::buildReadScript(0, 3);
        QVERIFY(topScript.contains(QStringLiteral("targetLocationName = \"top\"")));
        QVERIFY(PinScriptLogic::buildReadScript(0, 5).contains(QStringLiteral("targetLocationName = \"left\"")));
        QVERIFY(PinScriptLogic::buildReadScript(0, 6).contains(QStringLiteral("targetLocationName = \"right\"")));
        QVERIFY(PinScriptLogic::buildReadScript(0, -1).contains(QStringLiteral("targetLocationName = \"\"")));

        const QString toggleScript = PinScriptLogic::buildToggleScript(QStringLiteral("org.kde.kate.desktop"), 0, 4);
        QVERIFY(toggleScript.contains(QStringLiteral("[\"applications:org.kde.kate.desktop\"]")));
        QCOMPARE(PinScriptLogic::buildToggleScript(QStringLiteral("bad';js"), 0, 4), QString());

        const auto okState = PinScriptLogic::parseScriptOutput(
            QStringLiteral("{\"available\":true,\"launchers\":[\"preferred://filemanager\",\"applications:org.kde.kate.desktop\"]}"));
        QCOMPARE(okState.available, true);
        QCOMPARE(okState.launchers.size(), 2);

        const auto noneState = PinScriptLogic::parseScriptOutput(
            QStringLiteral("{\"available\":false,\"launchers\":[]}"));
        QCOMPARE(noneState.available, false);
        QCOMPARE(noneState.launchers.size(), 0);

        const auto badJson = PinScriptLogic::parseScriptOutput(QStringLiteral("not-json"));
        QCOMPARE(badJson.available, false);
        QCOMPARE(PinScriptLogic::parseScriptOutput(QString()).available, false);
    }
};

QTEST_GUILESS_MAIN(PinScriptLogicTest)
#include "test_pin_script_logic.moc"
