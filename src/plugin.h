#pragma once

#include <Plasma/Applet>
#include <PlasmaQuick/AppletQuickItem>

class PlasmaAppDrawerPlugin : public Plasma::Applet {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.Plasma.Applet" FILE "metadata.json")
public:
    explicit PlasmaAppDrawerPlugin(QObject *parent, const KPluginMetaData &metaData);
    ~PlasmaAppDrawerPlugin() override = default;
    void init() override;
};
