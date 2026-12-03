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
    property double lastDeactivatedHideMs: 0
    property int tasksRevision: 0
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
    preferredRepresentation: fullRepresentation
    activationTogglesExpanded: false

    Plasmoid.icon: Plasmoid.configuration.useCustomButtonImage
        ? Plasmoid.configuration.customButtonImage
        : (Plasmoid.configuration.icon || "applications-all-symbolic")
    Plasmoid.status: drawerOpen
        ? PlasmaCore.Types.RequiresAttentionStatus
        : PlasmaCore.Types.PassiveStatus
    toolTipMainText: "App Drawer"
    toolTipSubText: "Abrir o cerrar el cajón de aplicaciones"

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

    function noteDrawerDeactivated() {
        lastDeactivatedHideMs = Date.now();
    }

    function toggleDrawer(fromPointerClick) {
        if (!dashWindow) {
            return;
        }
        if (!dashWindow.visible) {
            if (Boolean(fromPointerClick) && (Date.now() - lastDeactivatedHideMs) < 350) {
                return;
            }
            openRequestTimestampMs = Date.now();
            pinController.refreshForContext(currentScreenId(), currentPanelLocation());
            dashWindow.updatePosition(true);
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

    function _cleanTaskId(raw) {
        return raw ? String(raw).replace("applications:", "").replace(/^.*[\\\/]/, "").replace(/\.desktop$/i, "").toLowerCase() : "";
    }

    function isAppRunning(appId, url) {
        if (!runningTasksModel || tasksRevision < 0) {
            return false;
        }
        const t1 = _cleanTaskId(appId);
        const t2 = _cleanTaskId(url);
        for (let i = 0; i < runningTasksModel.count; ++i) {
            const mIdx = runningTasksModel.makeModelIndex(i);
            const taskAppId = _cleanTaskId(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.AppId));
            const taskUrlId = _cleanTaskId(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.LauncherUrlWithoutIcon));
            if (t1.length > 0 && (taskAppId === t1 || taskUrlId === t1)) {
                return true;
            }
            if (t2.length > 0 && (taskAppId === t2 || taskUrlId === t2)) {
                return true;
            }
        }
        return false;
    }

    function getAppBadge(appId, url) {
        if (!runningTasksModel || tasksRevision < 0) {
            return "";
        }
        const t1 = _cleanTaskId(appId);
        const t2 = _cleanTaskId(url);
        for (let i = 0; i < runningTasksModel.count; ++i) {
            const mIdx = runningTasksModel.makeModelIndex(i);
            const taskAppId = _cleanTaskId(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.AppId));
            const taskUrlId = _cleanTaskId(runningTasksModel.data(mIdx, TaskManager.AbstractTasksModel.LauncherUrlWithoutIcon));
            const matches = (t1.length > 0 && (taskAppId === t1 || taskUrlId === t1))
                || (t2.length > 0 && (taskAppId === t2 || taskUrlId === t2));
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

    Connections {
        target: runningTasksModel
        function onDataChanged() { kicker.tasksRevision++; }
        function onRowsInserted() { kicker.tasksRevision++; }
        function onRowsRemoved() { kicker.tasksRevision++; }
        function onModelReset() { kicker.tasksRevision++; }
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
            kicker.toggleDrawer(false);
        }
    }

    Component.onCompleted: {
        dashWindow = menuRepComponent.createObject(kicker);
        pinController.refreshForContext(currentScreenId(), currentPanelLocation());
    }
}
