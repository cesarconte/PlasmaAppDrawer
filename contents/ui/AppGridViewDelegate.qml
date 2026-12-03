/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components 3.0 as PlasmaComponents

import "../code/tools.js" as Tools

Item {
    id: gridDelegate

    required property int index
    required property string display
    required property string name
    required property var decoration
    required property string url
    required property string appId
    required property bool hasActionList
    required property var actionList

    property var launcher: null
    property var triggerModel: null
    property var gridView: null
    property int cellSizeWidth: 96
    property int cellSizeHeight: 96
    property int iconSize: 64

    property bool highlighted: false
    readonly property bool isSelected: (gridView && gridView.activeFocus && gridView.currentIndex === index) || highlighted
    readonly property color frameBorderColor: Kirigami.ColorUtils.linearInterpolation(
        Kirigami.Theme.backgroundColor,
        Kirigami.Theme.textColor,
        Kirigami.Theme.frameContrast
    )

    signal closeRequested()

    width: cellSizeWidth
    height: cellSizeHeight

    function openActionMenu(visualParentItem, posX, posY) {
        var effectiveUrl = url || appId || "";
        var rawActions = (hasActionList && actionList) ? actionList : [];
        var l = gridDelegate.launcher;

        Tools.fillActionMenu(actionMenu, {
            isApplication: true,
            hasLocalFile: Boolean(l && l.isLocalFileUrl && l.isLocalFileUrl(effectiveUrl)),
            appUrl: effectiveUrl,
            isPinned: Boolean(l && l.isPanelPinned && l.isPanelPinned(effectiveUrl)),
            pinAvailable: Boolean(l && l.panelPinAvailable),
            canEditApplications: Boolean(l && l.canEditApplications),
            desktopActions: rawActions,
            runnerActions: []
        });
        actionMenu.visualParent = visualParentItem;
        actionMenu.open(posX, posY);
    }

    function openContextMenuFromKeyboard() {
        openActionMenu(gridDelegate, width / 2, height / 2);
    }

    function trigger() {
        if (triggerModel && triggerModel.trigger) {
            if (triggerModel.trigger(index, "", null)) {
                closeRequested();
            }
        }
    }

    Rectangle {
        id: cardBg
        anchors.fill: parent
        anchors.margins: 4
        radius: Kirigami.Units.cornerRadius
        color: gridDelegate.isSelected
            ? Qt.alpha(Kirigami.Theme.highlightColor, 0.22)
            : "transparent"
        border.width: (gridDelegate.gridView && gridDelegate.gridView.activeFocus && gridDelegate.gridView.currentIndex === gridDelegate.index)
            ? 1
            : 0
        border.color: (gridDelegate.gridView && gridDelegate.gridView.activeFocus && gridDelegate.gridView.currentIndex === gridDelegate.index)
            ? Kirigami.Theme.focusColor
            : gridDelegate.frameBorderColor

        Behavior on color {
            ColorAnimation { duration: Kirigami.Units.shortDuration }
        }
    }

    Kirigami.Icon {
        id: appicon
        anchors.top: cardBg.top
        anchors.topMargin: 10
        anchors.horizontalCenter: cardBg.horizontalCenter
        width: gridDelegate.iconSize
        height: width
        source: gridDelegate.decoration
        scale: gridDelegate.isSelected ? 1.06 : 1.0

        Behavior on scale {
            NumberAnimation { duration: Kirigami.Units.shortDuration; easing.type: Easing.OutCubic }
        }
    }

    Rectangle {
        visible: Boolean(gridDelegate.launcher && gridDelegate.launcher.isAppRunning
            && gridDelegate.launcher.isAppRunning(gridDelegate.appId, gridDelegate.url))
        width: 4
        height: 4
        radius: 2
        anchors.top: appicon.bottom
        anchors.topMargin: 3
        anchors.horizontalCenter: cardBg.horizontalCenter
        color: Kirigami.Theme.highlightColor
    }

    Rectangle {
        readonly property string badgeVal: (gridDelegate.launcher && gridDelegate.launcher.getAppBadge)
            ? gridDelegate.launcher.getAppBadge(gridDelegate.appId, gridDelegate.url)
            : ""
        visible: badgeVal.length > 0
        anchors.top: appicon.top
        anchors.topMargin: -4
        anchors.right: appicon.right
        anchors.rightMargin: -6
        height: 16
        width: Math.max(16, badgeTextItem.implicitWidth + 6)
        radius: height / 2
        color: Kirigami.Theme.highlightColor

        PlasmaComponents.Label {
            id: badgeTextItem
            anchors.centerIn: parent
            text: parent.badgeVal
            font.pixelSize: 9
            font.bold: true
            color: Kirigami.Theme.highlightedTextColor
        }
    }

    PlasmaComponents.Label {
        id: appname
        text: gridDelegate.name || gridDelegate.display
        font.pixelSize: 11
        font.weight: gridDelegate.isSelected ? Font.DemiBold : Font.Normal
        anchors {
            top: appicon.bottom
            topMargin: 10
            left: cardBg.left
            leftMargin: 6
            right: cardBg.right
            rightMargin: 6
            bottom: cardBg.bottom
            bottomMargin: 6
        }
        textFormat: Text.PlainText
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignTop
        maximumLineCount: 2
        wrapMode: Text.WrapAtWordBoundaryOrAnywhere
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        hoverEnabled: true
        onClicked: mouse => {
            if (mouse.button === Qt.RightButton) {
                gridDelegate.openActionMenu(gridDelegate, mouse.x, mouse.y);
            } else {
                gridDelegate.trigger();
            }
        }
        onEntered: {
            if (gridDelegate.gridView) {
                gridDelegate.gridView.movedWithKeyboard = false;
                gridDelegate.gridView.currentIndex = gridDelegate.index;
            }
            gridDelegate.highlighted = true;
        }
        onExited: gridDelegate.highlighted = false
    }

    ActionMenu {
        id: actionMenu
        onActionClicked: (actionId, actionArgument) => {
            if (Tools.triggerAction(gridDelegate.triggerModel, gridDelegate.index, actionId, actionArgument, gridDelegate.launcher)) {
                gridDelegate.closeRequested();
            }
        }
    }
}
