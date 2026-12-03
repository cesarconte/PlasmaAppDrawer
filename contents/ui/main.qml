/*
    SPDX-FileCopyrightText: 2014-2015 Eike Hein <hein@kde.org>
    SPDX-FileCopyrightText: 2021 Prateek SU <pankajsunal123@gmail.com>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.cesar.plasmaappdrawer 1.0
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.taskmanager as TaskManager

PlasmoidItem {
    id: kicker

    property var dashWindow: null
    property double openRequestTimestampMs: 0
    readonly property bool drawerOpen: Boolean(dashWindow && dashWindow.visible)
    readonly property bool panelPinAvailable: pinController.available
    readonly property bool canEditApplications: SystemActions.canEditApplications

    Layout.minimumWidth: Kirigami.Units.iconSizes.small
    Layout.minimumHeight: Kirigami.Units.iconSizes.small
    Layout.preferredWidth: (Plasmoid.formFactor === PlasmaCore.Types.Horizontal)
        ? kicker.height
        : Kirigami.Units.iconSizes.large
    Layout.preferredHeight: (Plasmoid.formFactor === PlasmaCore.Types.Vertical)
        ? kicker.width
        : Kirigami.Units.iconSizes.large

    compactRepresentation: null
    fullRepresentation: compactRepComponent

    Plasmoid.icon: Plasmoid.configuration.useCustomButtonImage
        ? Plasmoid.configuration.customButtonImage
        : (Plasmoid.configuration.icon || "applications-all-symbolic")
    Plasmoid.status: drawerOpen
        ? PlasmaCore.Types.RequiresAttentionStatus
        : PlasmaCore.Types.PassiveStatus

    function currentScreenId() {
        if (Plasmoid.containment && Plasmoid.containment.screen !== undefined) {
            return Number(Plasmoid.containment.screen);
        }
        return -1;
    }

    function currentPanelLocation() {
        if (Plasmoid.location !== undefined) {
            return Number(Plasmoid.location);
        }
        return -1;
    }

    function toggleDrawer() {
        if (!dashWindow) {
            return;
        }
        if (!dashWindow.visible) {
            openRequestTimestampMs = Date.now();
            pinController.refreshForContext(currentScreenId(), currentPanelLocation());
            dashWindow.visible = true;
        } else {
            dashWindow.visible = false;
        }
    }

    function closeDrawer() {
        if (dashWindow) {
            dashWindow.visible = false;
        }
    }

    function isAppRunning(appId, url) {
        if (!runningTasksModel) {
            return false;
        }
        const t1 = appId ? String(appId).replace(/\.desktop$/i, "").toLowerCase() : "";
        const t2 = url ? String(url).replace(/^.*[\\\/]/, "").replace(/\.desktop$/i, "").toLowerCase() : "";
        for (let i = 0; i < runningTasksModel.count; ++i) {
            const mIdx = runningTasksModel.makeModelIndex(i);
            const taskAppId = String(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.AppId) || "")
                .replace(/\.desktop$/i, "").toLowerCase();
            const taskUrl = String(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.LauncherUrlWithoutIcon) || "")
                .toLowerCase();
            if (t1.length > 0 && (taskAppId === t1 || taskUrl.indexOf(t1) !== -1)) {
                return true;
            }
            if (t2.length > 0 && (taskAppId === t2 || taskUrl.indexOf(t2) !== -1)) {
                return true;
            }
        }
        return false;
    }

    function getAppBadge(appId, url) {
        if (!runningTasksModel) {
            return "";
        }
        const t1 = appId ? String(appId).replace(/\.desktop$/i, "").toLowerCase() : "";
        const t2 = url ? String(url).replace(/^.*[\\\/]/, "").replace(/\.desktop$/i, "").toLowerCase() : "";
        for (let i = 0; i < runningTasksModel.count; ++i) {
            const mIdx = runningTasksModel.makeModelIndex(i);
            const taskAppId = String(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.AppId) || "")
                .replace(/\.desktop$/i, "").toLowerCase();
            const matches = (t1.length > 0 && taskAppId === t1) || (t2.length > 0 && taskAppId === t2);
            if (matches) {
                const demandsAtt = Boolean(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.IsDemandingAttention));
                if (demandsAtt) {
                    return "!";
                }
                const childCount = Number(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.ChildCount) || 0);
                if (childCount > 1) {
                    return String(childCount);
                }
            }
        }
        return "";
    }

    function isPanelPinned(appIdOrUrl) {
        if (!appIdOrUrl || !pinController.available) {
            return false;
        }
        return pinController.isPinned(String(appIdOrUrl));
    }

    function togglePanelPin(appIdOrUrl) {
        if (!appIdOrUrl) {
            return false;
        }
        return pinController.togglePin(String(appIdOrUrl), currentScreenId(), currentPanelLocation());
    }

    function isLocalFileUrl(urlOrPath) {
        if (!urlOrPath) {
            return false;
        }
        return SystemActions.isLocalFileUrl(String(urlOrPath));
    }

    function showInFileManager(pathOrUrl) {
        if (!pathOrUrl) {
            return false;
        }
        return SystemActions.showInFileManager(String(pathOrUrl));
    }

    function runMenuEditor() {
        return SystemActions.openMenuEditor();
    }

    function logPerfMetric(metricName, elapsedMs) {
        SystemActions.logPerfMetric(metricName, elapsedMs);
    }

    TaskManager.TasksModel {
        id: runningTasksModel
        filterByVirtualDesktop: false
        filterByActivity: false
        filterByScreen: false
    }

    AppModel {
        id: rootModel
    }

    RunnersModel {
        id: runnerModel
    }

    PanelPinController {
        id: pinController
    }

    KSvg.FrameSvgItem {
        id: highlightItemSvg
        visible: false
        imagePath: "widgets/viewitem"
        prefix: "hover"
    }

    KSvg.FrameSvgItem {
        id: panelSvg
        visible: false
        imagePath: "widgets/panel-background"
    }

    KSvg.FrameSvgItem {
        id: dialogSvg
        visible: false
        imagePath: "dialogs/background"
    }

    Component {
        id: compactRepComponent
        CompactRepresentation {
            launcher: kicker
        }
    }

    Component {
        id: menuRepComponent
        MenuRepresentation {
            launcher: kicker
            appCatalogModel: rootModel
            searchRunnerModel: runnerModel
            highlightMargins: highlightItemSvg.margins
            panelMargins: panelSvg.margins
            dialogMargins: dialogSvg.margins
        }
    }

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: "Editar aplicaciones…"
            icon.name: "kmenuedit"
            visible: SystemActions.canEditApplications
                && Plasmoid.immutability !== PlasmaCore.Types.SystemImmutable
            onTriggered: kicker.runMenuEditor()
        }
    ]

    Connections {
        target: Plasmoid
        function onActivated() {
            kicker.toggleDrawer();
        }
    }

    Component.onCompleted: {
        dashWindow = menuRepComponent.createObject(kicker);
        pinController.refreshForContext(currentScreenId(), currentPanelLocation());
    }
}
