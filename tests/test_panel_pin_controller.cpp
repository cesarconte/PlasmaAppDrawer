#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <memory>

#include "panelpincontroller.h"

namespace {

class FakePlasmaScriptTransport final : public IPlasmaScriptTransport
{
public:
    bool nextOk = true;
    QString nextOutput;
    QStringList executedScripts;

    void evaluateScript(const QString &script, std::function<void(bool ok, const QString &output)> callback) override
    {
        executedScripts.append(script);
        if (callback) {
            callback(nextOk, nextOutput);
        }
    }
};

} // namespace

class PanelPinControllerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void handlesZeroInstancesAndDegradesOnTransportFailure()
    {
        auto fake = std::make_unique<FakePlasmaScriptTransport>();
        auto *fakePtr = fake.get();
        fakePtr->nextOk = true;
        fakePtr->nextOutput = QStringLiteral("{\"available\":false,\"launchers\":[]}");

        PanelPinController controller(std::move(fake));
        QCOMPARE(controller.available(), false);
        QCOMPARE(controller.pinnedLaunchers().size(), 0);

        controller.refreshForContext(0, 4);
        QCOMPARE(fakePtr->executedScripts.size(), 1);
        QCOMPARE(controller.available(), false);
        QCOMPARE(controller.isPinned(QStringLiteral("firefox.desktop")), false);

        // Transport failure must leave available=false cleanly
        fakePtr->nextOk = false;
        fakePtr->nextOutput = QStringLiteral("dbus error");
        controller.refreshForContext(0, 4);
        QCOMPARE(controller.available(), false);
    }

    void refreshesAndTogglesPinsAndRejectsInvalidIds()
    {
        auto fake = std::make_unique<FakePlasmaScriptTransport>();
        auto *fakePtr = fake.get();
        fakePtr->nextOk = true;
        fakePtr->nextOutput = QStringLiteral("{\"available\":true,\"launchers\":[\"applications:firefox.desktop\"]}");

        PanelPinController controller(std::move(fake));
        QSignalSpy availSpy(&controller, &PanelPinController::availableChanged);
        QSignalSpy pinsSpy(&controller, &PanelPinController::pinnedLaunchersChanged);

        controller.refreshForContext(0, 4);
        QCOMPARE(controller.available(), true);
        QCOMPARE(availSpy.count(), 1);
        QCOMPARE(pinsSpy.count(), 1);
        QCOMPARE(controller.isPinned(QStringLiteral("firefox.desktop")), true);
        QCOMPARE(controller.isPinned(QStringLiteral("org.kde.kate.desktop")), false);

        // Invalid id must not invoke transport
        const int callsBefore = fakePtr->executedScripts.size();
        QCOMPARE(controller.togglePin(QStringLiteral("bad';payload"), 0, 4), false);
        QCOMPARE(fakePtr->executedScripts.size(), callsBefore);

        // Pin kate
        fakePtr->nextOutput = QStringLiteral("{\"available\":true,\"launchers\":[\"applications:firefox.desktop\",\"applications:org.kde.kate.desktop\"]}");
        QCOMPARE(controller.togglePin(QStringLiteral("/usr/share/applications/org.kde.kate.desktop"), 0, 4), true);
        QCOMPARE(controller.isPinned(QStringLiteral("org.kde.kate.desktop")), true);

        // Unpin firefox
        fakePtr->nextOutput = QStringLiteral("{\"available\":true,\"launchers\":[\"applications:org.kde.kate.desktop\"]}");
        QCOMPARE(controller.togglePin(QStringLiteral("firefox.desktop"), 0, 4), true);
        QCOMPARE(controller.isPinned(QStringLiteral("firefox.desktop")), false);
    }
};

QTEST_GUILESS_MAIN(PanelPinControllerTest)
#include "test_panel_pin_controller.moc"
