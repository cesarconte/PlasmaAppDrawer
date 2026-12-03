#include "panelpincontroller.h"

#include "logging.h"
#include "pinscriptlogic.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QPointer>

namespace {

class PlasmaDBusTransport final : public IPlasmaScriptTransport
{
public:
    void evaluateScript(const QString &script, std::function<void(bool ok, const QString &output)> callback) override
    {
        QDBusInterface iface(
            QStringLiteral("org.kde.plasmashell"),
            QStringLiteral("/PlasmaShell"),
            QStringLiteral("org.kde.PlasmaShell"),
            QDBusConnection::sessionBus());

        if (!iface.isValid()) {
            if (callback) {
                callback(false, iface.lastError().message());
            }
            return;
        }

        const QDBusPendingCall call = iface.asyncCall(QStringLiteral("evaluateScript"), script);
        auto *watcher = new QDBusPendingCallWatcher(call);
        QObject::connect(watcher, &QDBusPendingCallWatcher::finished, watcher, [cb = std::move(callback)](QDBusPendingCallWatcher *w) {
            const QDBusPendingReply<QString> reply = *w;
            if (cb) {
                cb(!reply.isError(), reply.isError() ? reply.error().message() : reply.value());
            }
            w->deleteLater();
        });
    }
};

} // namespace

PanelPinController::PanelPinController(QObject *parent)
    : PanelPinController(std::make_unique<PlasmaDBusTransport>(), parent)
{
}

PanelPinController::PanelPinController(std::unique_ptr<IPlasmaScriptTransport> transport, QObject *parent)
    : QObject(parent)
    , m_transport(std::move(transport))
{
}

PanelPinController::~PanelPinController() = default;

void PanelPinController::refreshForContext(int screenId, int panelLocation)
{
    if (!m_transport) {
        return;
    }

    const QString script = PinScriptLogic::buildReadScript(screenId, panelLocation);
    QPointer<PanelPinController> self(this);
    m_transport->evaluateScript(script, [self](bool ok, const QString &output) {
        if (self) {
            self->applyScriptResult(ok, output);
        }
    });
}

bool PanelPinController::isPinned(const QString &appIdOrUrl) const
{
    if (!m_available) {
        return false;
    }
    return PinScriptLogic::containsLauncher(m_pinnedLaunchers, appIdOrUrl);
}

bool PanelPinController::togglePin(const QString &appIdOrUrl, int screenId, int panelLocation)
{
    if (!m_transport) {
        return false;
    }

    const QString script = PinScriptLogic::buildToggleScript(appIdOrUrl, screenId, panelLocation);
    if (script.isEmpty()) {
        qCWarning(lcAppDrawer) << "Identificador inválido al fijar o desfijar lanzador";
        return false;
    }

    QPointer<PanelPinController> self(this);
    m_transport->evaluateScript(script, [self](bool ok, const QString &output) {
        if (self) {
            self->applyScriptResult(ok, output);
        }
    });
    return true;
}

void PanelPinController::applyScriptResult(bool ok, const QString &output)
{
    if (!ok) {
        qCWarning(lcAppDrawer) << "Error en consulta D-Bus de gestor de tareas:" << output;
        if (m_available) {
            m_available = false;
            Q_EMIT availableChanged();
        }
        if (!m_pinnedLaunchers.isEmpty()) {
            m_pinnedLaunchers.clear();
            Q_EMIT pinnedLaunchersChanged();
        }
        return;
    }

    const PinScriptLogic::PinState state = PinScriptLogic::parseScriptOutput(output);
    if (m_available != state.available) {
        m_available = state.available;
        Q_EMIT availableChanged();
    }
    if (m_pinnedLaunchers != state.launchers) {
        m_pinnedLaunchers = state.launchers;
        Q_EMIT pinnedLaunchersChanged();
    }
}
