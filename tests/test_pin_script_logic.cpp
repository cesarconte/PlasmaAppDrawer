#include <QJSEngine>
#include <QJSValue>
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

    void generatedScriptsUseArrayWriteReloadAndSelfHealInJsEngine()
    {
        const QString readScript = PinScriptLogic::buildReadScript(0, 4);
        const QString toggleScript = PinScriptLogic::buildToggleScript(QStringLiteral("firefox.desktop"), 0, 4);

        QVERIFY(readScript.contains(QStringLiteral("readConfig(\"launchers\", [])")));
        QVERIFY(toggleScript.contains(QStringLiteral("readConfig(\"launchers\", [])")));
        QVERIFY(toggleScript.contains(QStringLiteral("best.writeConfig(\"launchers\", next)")));
        QVERIFY(!toggleScript.contains(QStringLiteral("next.join(\",\")")));
        QVERIFY(toggleScript.contains(QStringLiteral("best.reloadConfig()")));

        QJSEngine engine;
        QJSValue evalHarness = engine.evaluate(QStringLiteral(
            "var __harness = {"
            "  initial: ['preferred://filemanager', 'applications:proton-mail.desktop'],"
            "  written: null,"
            "  writtenIsArray: false,"
            "  reloaded: 0,"
            "  logs: []"
            "};"
            "function print(msg) { __harness.logs.push(String(msg)); }"
            "function panels() {"
            "  return [{"
            "    screen: 0,"
            "    location: 'bottom',"
            "    widgets: function() {"
            "      return [{"
            "        type: 'org.kde.plasma.icontasks',"
            "        currentConfigGroup: [],"
            "        readConfig: function(key, defVal) {"
            "          return (key === 'launchers') ? __harness.initial : defVal;"
            "        },"
            "        writeConfig: function(key, val) {"
            "          if (key === 'launchers') {"
            "            __harness.writtenIsArray = Array.isArray(val);"
            "            __harness.written = Array.isArray(val) ? val.slice() : val;"
            "            __harness.initial = val;"
            "          }"
            "        },"
            "        reloadConfig: function() { __harness.reloaded += 1; }"
            "      }];"
            "    }"
            "  }];"
            "}"
            "true;"));
        QVERIFY2(!evalHarness.isError(), qPrintable(evalHarness.toString()));

        // 1) Pin Firefox on normal array
        QVERIFY(!engine.evaluate(toggleScript).isError());
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.writtenIsArray")).toBool(), true);
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.reloaded")).toInt(), 1);
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written.length")).toInt(), 3);
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written[2]")).toString(),
                 QStringLiteral("applications:firefox.desktop"));

        // 2) Self-heal collapsed comma-joined entry while pinning Firefox
        QVERIFY(!engine.evaluate(QStringLiteral(
            "__harness.initial = [\"applications:proton-mail.desktop,applications:mpv.desktop\"];"
            "__harness.reloaded = 0;"
            "__harness.logs = [];"
        )).isError());
        QVERIFY(!engine.evaluate(toggleScript).isError());
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.writtenIsArray")).toBool(), true);
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.reloaded")).toInt(), 1);
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written.length")).toInt(), 3);
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written[0]")).toString(),
                 QStringLiteral("applications:proton-mail.desktop"));
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written[1]")).toString(),
                 QStringLiteral("applications:mpv.desktop"));
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written[2]")).toString(),
                 QStringLiteral("applications:firefox.desktop"));

        // 3) Read self-healed launchers & unpin one while preserving preferred:// entries
        QVERIFY(!engine.evaluate(QStringLiteral(
            "__harness.initial = [\"preferred://filemanager\", \"preferred://browser\", \"applications:firefox.desktop\"];"
            "__harness.logs = [];"
        )).isError());
        QVERIFY(!engine.evaluate(readScript).isError());
        const auto readState = PinScriptLogic::parseScriptOutput(
            engine.evaluate(QStringLiteral("__harness.logs.join('')")).toString());
        QCOMPARE(readState.available, true);
        QCOMPARE(readState.launchers.size(), 3);

        QVERIFY(!engine.evaluate(toggleScript).isError());
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written.length")).toInt(), 2);
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written[0]")).toString(),
                 QStringLiteral("preferred://filemanager"));
        QCOMPARE(engine.evaluate(QStringLiteral("__harness.written[1]")).toString(),
                 QStringLiteral("preferred://browser"));
    }
};

QTEST_GUILESS_MAIN(PinScriptLogicTest)
#include "test_pin_script_logic.moc"
