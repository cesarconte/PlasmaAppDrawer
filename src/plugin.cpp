#include "plugin.h"

#include <KPluginFactory>
#include <Plasma/Containment>
#include <KLocalizedString>

K_PLUGIN_CLASS_WITH_JSON(PlasmaAppDrawerPlugin, "metadata.json")

PlasmaAppDrawerPlugin::PlasmaAppDrawerPlugin(QObject *parent, const KPluginMetaData &metaData)
    : Plasma::Applet(parent, metaData) {
}

void PlasmaAppDrawerPlugin::init() {
    setHasConfigurationInterface(true);
}

#include "plugin.moc"
