/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components 3.0 as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras

import "../code/tools.js" as Tools

Item {
    id: searchList

    property var launcher: null
    property var searchRunnerModel: null
    property var searchBarRef: null

    property alias count: resultsView.count
    property alias currentIndex: resultsView.currentIndex
    property bool queryFinished: false
    property bool pendingEnterTrigger: false
    readonly property color frameBorderColor: Kirigami.ColorUtils.linearInterpolation(
        Kirigami.Theme.backgroundColor,
        Kirigami.Theme.textColor,
        Kirigami.Theme.frameContrast
    )
    readonly property color secondaryTextColor: Kirigami.ColorUtils.linearInterpolation(
        Kirigami.Theme.textColor,
        Kirigami.Theme.backgroundColor,
        0.28
    )

    signal closeRequested()

    function focusResults() {
        resultsView.forceActiveFocus();
        if (resultsView.count > 0 && resultsView.currentIndex < 0) {
            resultsView.currentIndex = 0;
        }
    }

    function requestTriggerCurrent() {
        if (searchList.queryFinished && resultsView.model && resultsView.count > 0) {
            pendingEnterTrigger = false;
            triggerCurrent();
        } else if (!searchList.queryFinished) {
            pendingEnterTrigger = true;
        }
    }

    function triggerCurrent() {
        if (!searchList.queryFinished || !resultsView.model || resultsView.count <= 0) {
            return;
        }
        const targetIdx = Math.max(0, resultsView.currentIndex);
        if (resultsView.model.trigger && resultsView.model.trigger(targetIdx, "", null)) {
            searchList.closeRequested();
        }
    }

    ListView {
        id: resultsView
        anchors.fill: parent
        clip: true
        spacing: 4
        boundsBehavior: Flickable.StopAtBounds
        highlightFollowsCurrentItem: true
        highlightMoveDuration: 80

        header: Item {
            width: resultsView.width
            height: 24
            visible: resultsView.count > 0

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8

                PlasmaComponents.Label {
                    text: "Mejor resultado"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    color: Kirigami.Theme.highlightColor
                }

                Item { Layout.fillWidth: true }

                PlasmaComponents.Label {
                    text: "↵ para abrir"
                    font.pixelSize: 10
                    color: Kirigami.Theme.disabledTextColor
                }
            }
        }

        delegate: Rectangle {
            id: resultDelegate

            required property int index
            required property var model

            readonly property bool isSelected: resultsView.currentIndex === index
            readonly property bool isTopHit: index === 0
            readonly property bool isApp: Boolean(model && model.isApplication)
            readonly property var krunnerActions: (model && model.actionList && Array.isArray(model.actionList))
                ? model.actionList
                : []
            readonly property var desktopActions: (model && model.desktopActions && Array.isArray(model.desktopActions))
                ? model.desktopActions
                : []

            function openContextMenu(posX, posY) {
                if (!resultDelegate.model) {
                    return;
                }
                var m = resultDelegate.model;
                var appUrl = m.url || (m.urls && m.urls.length > 0 ? String(m.urls[0]) : "") || m.appId || "";
                var l = searchList.launcher;
                Tools.fillActionMenu(searchActionMenu, {
                    isApplication: resultDelegate.isApp,
                    hasLocalFile: Boolean(l && l.isLocalFileUrl && l.isLocalFileUrl(appUrl)),
                    appUrl: appUrl,
                    isPinned: Boolean(l && resultDelegate.isApp && l.isPanelPinned && l.isPanelPinned(appUrl)),
                    pinAvailable: Boolean(l && l.panelPinAvailable),
                    canEditApplications: Boolean(l && l.canEditApplications),
                    desktopActions: resultDelegate.desktopActions,
                    runnerActions: resultDelegate.krunnerActions
                });
                searchActionMenu.visualParent = resultDelegate;
                searchActionMenu.open(posX, posY);
            }

            width: resultsView.width
            implicitHeight: isTopHit ? 54 : 46
            height: implicitHeight
            radius: Kirigami.Units.cornerRadius
            clip: true

            color: {
                if (isSelected) {
                    return isTopHit
                        ? Qt.alpha(Kirigami.Theme.highlightColor, 0.24)
                        : Qt.alpha(Kirigami.Theme.highlightColor, 0.18);
                }
                return isTopHit ? Kirigami.Theme.alternateBackgroundColor : "transparent";
            }
            border.width: isSelected || isTopHit ? 1 : 0
            border.color: isSelected ? Kirigami.Theme.focusColor : searchList.frameBorderColor

            Behavior on color {
                ColorAnimation { duration: Kirigami.Units.shortDuration }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 10

                Item {
                    Layout.preferredWidth: resultDelegate.isTopHit ? 34 : 26
                    Layout.preferredHeight: resultDelegate.isTopHit ? 34 : 26
                    Layout.alignment: Qt.AlignVCenter

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: parent.width
                        height: parent.height
                        source: (resultDelegate.model && resultDelegate.model.decoration) ? resultDelegate.model.decoration : ""
                    }

                    Rectangle {
                        visible: Boolean(resultDelegate.isApp
                            && searchList.launcher
                            && searchList.launcher.isAppRunning
                            && resultDelegate.model
                            && searchList.launcher.isAppRunning(resultDelegate.model.appId, resultDelegate.model.url))
                        width: 4
                        height: 4
                        radius: 2
                        anchors.top: parent.bottom
                        anchors.topMargin: 1
                        anchors.horizontalCenter: parent.horizontalCenter
                        color: Kirigami.Theme.highlightColor
                    }

                    Rectangle {
                        readonly property string badgeText: (resultDelegate.isApp
                            && searchList.launcher
                            && searchList.launcher.getAppBadge
                            && resultDelegate.model)
                            ? searchList.launcher.getAppBadge(resultDelegate.model.appId, resultDelegate.model.url)
                            : ""
                        visible: badgeText.length > 0
                        anchors.top: parent.top
                        anchors.topMargin: -3
                        anchors.right: parent.right
                        anchors.rightMargin: -4
                        height: 15
                        width: Math.max(15, searchBadgeLabel.implicitWidth + 6)
                        radius: height / 2
                        color: Kirigami.Theme.highlightColor

                        PlasmaComponents.Label {
                            id: searchBadgeLabel
                            anchors.centerIn: parent
                            text: parent.badgeText
                            font.pixelSize: 9
                            font.bold: true
                            color: Kirigami.Theme.highlightedTextColor
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 1

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            text: (resultDelegate.model && resultDelegate.model.display) ? String(resultDelegate.model.display) : ""
                            font.pixelSize: resultDelegate.isTopHit ? 13 : 12
                            font.weight: (resultDelegate.isTopHit || resultDelegate.isSelected) ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                            maximumLineCount: 1
                        }

                        Rectangle {
                            readonly property string catName: (resultDelegate.model && resultDelegate.model.category)
                                ? String(resultDelegate.model.category).trim()
                                : ""
                            visible: catName.length > 0 && catName.length < 24
                            Layout.preferredHeight: 18
                            Layout.preferredWidth: catText.implicitWidth + 10
                            radius: Kirigami.Units.cornerRadius
                            color: Kirigami.Theme.backgroundColor
                            border.width: 1
                            border.color: searchList.frameBorderColor

                            PlasmaComponents.Label {
                                id: catText
                                anchors.centerIn: parent
                                text: parent.catName
                                font.pixelSize: 9
                                color: searchList.secondaryTextColor
                            }
                        }
                    }

                    PlasmaComponents.Label {
                        readonly property string desc: (resultDelegate.model && resultDelegate.model.description)
                            ? String(resultDelegate.model.description).trim()
                            : ""
                        visible: desc.length > 0
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        text: desc
                        font.pixelSize: 10
                        color: searchList.secondaryTextColor
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                }

                // Acciones secundarias de KRunner en fila (RF-07: hasta 3 botones visibles)
                Row {
                    visible: (resultDelegate.isSelected || resHover.hovered) && resultDelegate.krunnerActions.length > 0
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 2
                    z: 2

                    Repeater {
                        model: resultDelegate.krunnerActions.slice(0, 3)

                        PlasmaComponents.ToolButton {
                            required property var modelData
                            implicitWidth: 26
                            implicitHeight: 26
                            icon.name: (modelData && modelData.icon) ? String(modelData.icon) : "system-run"
                            display: QQC2.AbstractButton.IconOnly
                            Accessible.name: (modelData && modelData.text) ? String(modelData.text) : "Acción rápida"
                            PlasmaComponents.ToolTip.visible: hovered
                            PlasmaComponents.ToolTip.text: (modelData && modelData.text) ? String(modelData.text) : ""
                            onClicked: {
                                if (searchList.searchRunnerModel && searchList.searchRunnerModel.trigger) {
                                    if (searchList.searchRunnerModel.trigger(resultDelegate.index, modelData.actionId || "", null)) {
                                        searchList.closeRequested();
                                    }
                                }
                            }
                        }
                    }
                }

                Kirigami.Icon {
                    visible: resultDelegate.isTopHit
                    Layout.preferredWidth: 14
                    Layout.preferredHeight: 14
                    Layout.alignment: Qt.AlignVCenter
                    source: "edit-undo"
                    color: resultDelegate.isSelected ? Kirigami.Theme.highlightColor : Kirigami.Theme.disabledTextColor
                }
            }

            HoverHandler {
                id: resHover
                cursorShape: Qt.PointingHandCursor
                onHoveredChanged: {
                    if (hovered) {
                        resultsView.currentIndex = resultDelegate.index;
                    }
                }
            }

            TapHandler {
                acceptedButtons: Qt.LeftButton
                onTapped: {
                    resultsView.currentIndex = resultDelegate.index;
                    searchList.triggerCurrent();
                }
            }

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: eventPoint => resultDelegate.openContextMenu(eventPoint.position.x, eventPoint.position.y)
            }

            ActionMenu {
                id: searchActionMenu
                onActionClicked: (actionId, actionArgument) => {
                    if (Tools.triggerAction(searchList.searchRunnerModel, resultDelegate.index, actionId, actionArgument, searchList.launcher)) {
                        searchList.closeRequested();
                    }
                }
            }
        }
    }

    Loader {
        anchors.fill: parent
        active: searchList.queryFinished
            && resultsView.count === 0
            && Boolean(searchList.searchRunnerModel && searchList.searchRunnerModel.query.length > 0)
        visible: active

        sourceComponent: PlasmaExtras.PlaceholderMessage {
            iconName: "edit-none"
            text: "Sin resultados para esta búsqueda"
        }
    }

    Connections {
        target: searchList.searchRunnerModel
        ignoreUnknownSignals: true

        function onQueryChanged() {
            searchList.queryFinished = false;
            searchList.pendingEnterTrigger = false;
            resultsView.model = null;
            resultsView.currentIndex = 0;
        }

        function onQueryFinished() {
            searchList.queryFinished = true;
            const t0 = Date.now();
            resultsView.model = searchList.searchRunnerModel;
            if (resultsView.currentIndex < 0 && resultsView.count > 0) {
                resultsView.currentIndex = 0;
            }
            if (searchList.launcher && searchList.launcher.logPerfMetric) {
                searchList.launcher.logPerfMetric("search_render", Date.now() - t0);
            }
            if (searchList.pendingEnterTrigger) {
                searchList.pendingEnterTrigger = false;
                if (resultsView.count > 0) {
                    searchList.triggerCurrent();
                }
            }
        }

        function onQueryStringChangeRequested(queryString, pos) {
            if (searchList.searchBarRef) {
                searchList.searchBarRef.text = queryString;
                searchList.searchBarRef.cursorPosition = pos;
            }
        }
    }

    Keys.onDownPressed: event => {
        event.accepted = true;
        if (resultsView.currentIndex < resultsView.count - 1) {
            resultsView.currentIndex++;
        }
    }

    Keys.onUpPressed: event => {
        event.accepted = true;
        if (resultsView.currentIndex > 0) {
            resultsView.currentIndex--;
        } else if (searchBarRef) {
            searchBarRef.forceActiveFocus();
        }
    }

    Keys.onReturnPressed: event => {
        event.accepted = true;
        searchList.triggerCurrent();
    }

    Keys.onEnterPressed: event => {
        event.accepted = true;
        searchList.triggerCurrent();
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
            event.accepted = true;
            if (resultsView.currentItem && typeof resultsView.currentItem.openContextMenu === "function") {
                resultsView.currentItem.openContextMenu(resultsView.currentItem.width / 2, resultsView.currentItem.height / 2);
            }
        }
    }
}
