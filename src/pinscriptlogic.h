#pragma once

#include <QString>
#include <QStringList>

namespace PinScriptLogic {

struct PinState {
    bool available = false;
    QStringList launchers;
};

QString normalizeLauncherId(const QString &appIdOrUrl);
bool containsLauncher(const QStringList &launchers, const QString &appIdOrUrl);
QString buildReadScript(int screenId, int panelLocation);
QString buildToggleScript(const QString &appIdOrUrl, int screenId, int panelLocation);
PinState parseScriptOutput(const QString &rawOutput);

} // namespace PinScriptLogic
