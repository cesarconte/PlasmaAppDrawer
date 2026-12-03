/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.cesar.plasmaappdrawer 1.0
import org.kde.kirigami as Kirigami
import org.kde.plasma.components 3.0 as PlasmaComponents

import "../code/tools.js" as Tools

Rectangle {
    id: categoryCard

    property var launcher: null
    property string title: ""
    property var categoryModel: null
    property int totalCount: categoryModel ? categoryModel.rowCount() : 0
    property bool cardFocused: false
    property int focusedSlot: -1
    readonly property color frameBorderColor: Kirigami.ColorUtils.linearInterpolation(
        Kirigami.Theme.backgroundColor,
        Kirigami.Theme.textColor,
        Kirigami.Theme.frameContrast
    )

    signal expandRequested()
    signal closeRequested()
    signal slotSelected(int slot)

    function updateCount() {
        totalCount = categoryModel ? categoryModel.rowCount() : 0;
    }

    function _slotLoader(slot) {
        switch (slot) {
        case 0: return slot0Loader;
        case 1: return slot1Loader;
        case 2: return slot2Loader;
        case 3: return slot3Loader;
        default: return null;
        }
    }

    function activateSlot(slot) {
        var ldr = _slotLoader(slot);
        if (ldr && ldr.item && typeof ldr.item.activate === "function") {
            ldr.item.activate();
        }
    }

    function openSlotContextMenu(slot) {
        var ldr = _slotLoader(slot);
        if (ldr && ldr.item && typeof ldr.item.openMenu === "function") {
            ldr.item.openMenu(ldr.item.width / 2, ldr.item.height / 2);
        }
    }

    onCategoryModelChanged: updateCount()

    Connections {
        target: categoryCard.categoryModel
        ignoreUnknownSignals: true
        function onModelReset() { categoryCard.updateCount(); }
        function onRowsInserted() { categoryCard.updateCount(); }
        function onRowsRemoved() { categoryCard.updateCount(); }
        function onCountChanged() { categoryCard.updateCount(); }
        function onLayoutChanged() { categoryCard.updateCount(); }
    }

    implicitWidth: 176
    implicitHeight: 204
    radius: Kirigami.Units.cornerRadius * 2
    color: Kirigami.Theme.alternateBackgroundColor
    border.width: 1
    border.color: cardFocused ? Kirigami.Theme.focusColor : categoryCard.frameBorderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            PlasmaComponents.Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: categoryCard.title
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            PlasmaComponents.Label {
                visible: categoryCard.totalCount > 4
                text: String(categoryCard.totalCount)
                font.pixelSize: 10
                font.weight: Font.Medium
                color: Kirigami.Theme.disabledTextColor
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 2
            rows: 2
            rowSpacing: 6
            columnSpacing: 6
            uniformCellWidths: true
            uniformCellHeights: true

            Loader {
                id: slot0Loader
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                Layout.preferredHeight: 1
                sourceComponent: (categoryCard.totalCount > 0) ? appSlotComponent : emptySlotComponent
                property int slotIndex: 0
            }

            Loader {
                id: slot1Loader
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                Layout.preferredHeight: 1
                sourceComponent: (categoryCard.totalCount > 1) ? appSlotComponent : emptySlotComponent
                property int slotIndex: 1
            }

            Loader {
                id: slot2Loader
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                Layout.preferredHeight: 1
                sourceComponent: (categoryCard.totalCount > 2) ? appSlotComponent : emptySlotComponent
                property int slotIndex: 2
            }

            Loader {
                id: slot3Loader
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                Layout.preferredHeight: 1
                sourceComponent: {
                    if (categoryCard.totalCount <= 0) {
                        return emptySlotComponent;
                    }
                    if (categoryCard.totalCount <= 4) {
                        return appSlotComponent;
                    }
                    return miniFolderComponent;
                }
                property int slotIndex: 3
            }
        }
    }

    Component {
        id: emptySlotComponent
        Item {}
    }

    Component {
        id: appSlotComponent

        Rectangle {
            id: slotRect

            readonly property int targetIndex: (parent && "slotIndex" in parent) ? Number(parent.slotIndex) : 0
            readonly property bool slotFocused: categoryCard.cardFocused && categoryCard.focusedSlot === targetIndex
            readonly property var itemData: (categoryCard.categoryModel && targetIndex < categoryCard.categoryModel.rowCount()) ? {
                display: categoryCard.categoryModel.data(categoryCard.categoryModel.index(targetIndex, 0), Qt.DisplayRole) || "",
                decoration: categoryCard.categoryModel.data(categoryCard.categoryModel.index(targetIndex, 0), Qt.DecorationRole) || "",
                url: categoryCard.categoryModel.data(categoryCard.categoryModel.index(targetIndex, 0), AppsModel.UrlRole) || "",
                appId: categoryCard.categoryModel.data(categoryCard.categoryModel.index(targetIndex, 0), AppsModel.AppIdRole) || ""
            } : null

            function activate() {
                if (categoryCard.categoryModel && categoryCard.categoryModel.trigger) {
                    if (categoryCard.categoryModel.trigger(slotRect.targetIndex, "", null)) {
                        categoryCard.closeRequested();
                    }
                }
            }

            function openMenu(posX, posY) {
                if (!slotRect.itemData) {
                    return;
                }
                var appUrl = slotRect.itemData.url || slotRect.itemData.appId || "";
                var rawActions = [];
                if (categoryCard.categoryModel) {
                    const actData = categoryCard.categoryModel.data(
                        categoryCard.categoryModel.index(slotRect.targetIndex, 0),
                        AppsModel.ActionListRole
                    );
                    if (actData && Array.isArray(actData)) {
                        rawActions = actData;
                    }
                }
                var l = categoryCard.launcher;
                Tools.fillActionMenu(slotActionMenu, {
                    isApplication: true,
                    hasLocalFile: Boolean(l && l.isLocalFileUrl && l.isLocalFileUrl(appUrl)),
                    appUrl: appUrl,
                    isPinned: Boolean(l && l.isPanelPinned && l.isPanelPinned(appUrl)),
                    pinAvailable: Boolean(l && l.panelPinAvailable),
                    canEditApplications: Boolean(l && l.canEditApplications),
                    desktopActions: rawActions,
                    runnerActions: []
                });
                slotActionMenu.visualParent = slotRect;
                slotActionMenu.open(posX, posY);
            }

            radius: Kirigami.Units.cornerRadius
            color: (slotHover.hovered || slotFocused)
                ? Qt.alpha(Kirigami.Theme.highlightColor, 0.22)
                : "transparent"
            border.width: slotFocused ? 1 : 0
            border.color: slotFocused ? Kirigami.Theme.focusColor : categoryCard.frameBorderColor

            Behavior on color {
                ColorAnimation { duration: Kirigami.Units.shortDuration }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 8
                spacing: 4

                Item {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 36

                    Kirigami.Icon {
                        id: slotIcon
                        anchors.centerIn: parent
                        width: 32
                        height: 32
                        source: slotRect.itemData ? slotRect.itemData.decoration : ""
                        scale: (slotHover.hovered || slotRect.slotFocused) ? 1.06 : 1.0

                        Behavior on scale {
                            NumberAnimation { duration: Kirigami.Units.shortDuration; easing.type: Easing.OutCubic }
                        }
                    }

                    Rectangle {
                        visible: Boolean(categoryCard.launcher && categoryCard.launcher.isAppRunning
                            && slotRect.itemData
                            && categoryCard.launcher.isAppRunning(slotRect.itemData.appId, slotRect.itemData.url))
                        width: 4
                        height: 4
                        radius: 2
                        anchors.top: slotIcon.bottom
                        anchors.topMargin: 1
                        anchors.horizontalCenter: parent.horizontalCenter
                        color: Kirigami.Theme.highlightColor
                    }

                    Rectangle {
                        readonly property string badgeText: (categoryCard.launcher && categoryCard.launcher.getAppBadge && slotRect.itemData)
                            ? categoryCard.launcher.getAppBadge(slotRect.itemData.appId, slotRect.itemData.url)
                            : ""
                        visible: badgeText.length > 0
                        anchors.top: slotIcon.top
                        anchors.topMargin: -3
                        anchors.right: slotIcon.right
                        anchors.rightMargin: -4
                        height: 15
                        width: Math.max(15, badgeLabel.implicitWidth + 6)
                        radius: height / 2
                        color: Kirigami.Theme.highlightColor

                        PlasmaComponents.Label {
                            id: badgeLabel
                            anchors.centerIn: parent
                            text: parent.badgeText
                            font.pixelSize: 9
                            font.bold: true
                            color: Kirigami.Theme.highlightedTextColor
                        }
                    }
                }

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: slotRect.itemData ? slotRect.itemData.display : ""
                    font.pixelSize: 10
                    font.weight: (slotHover.hovered || slotRect.slotFocused) ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    maximumLineCount: 1
                }
            }

            HoverHandler {
                id: slotHover
                cursorShape: Qt.PointingHandCursor
                onHoveredChanged: {
                    if (hovered) {
                        categoryCard.slotSelected(slotRect.targetIndex);
                    }
                }
            }

            TapHandler {
                acceptedButtons: Qt.LeftButton
                onTapped: slotRect.activate()
            }

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: eventPoint => slotRect.openMenu(eventPoint.position.x, eventPoint.position.y)
            }

            ActionMenu {
                id: slotActionMenu
                onActionClicked: (actionId, actionArgument) => {
                    if (Tools.triggerAction(categoryCard.categoryModel, slotRect.targetIndex, actionId, actionArgument, categoryCard.launcher)) {
                        categoryCard.closeRequested();
                    }
                }
            }
        }
    }

    Component {
        id: miniFolderComponent

        Rectangle {
            id: folderSlot

            readonly property bool slotFocused: categoryCard.cardFocused && categoryCard.focusedSlot === 3

            function activate() {
                categoryCard.expandRequested();
            }

            radius: Kirigami.Units.cornerRadius
            color: (folderHover.hovered || slotFocused)
                ? Qt.alpha(Kirigami.Theme.highlightColor, 0.22)
                : "transparent"
            border.width: slotFocused ? 1 : 0
            border.color: slotFocused ? Kirigami.Theme.focusColor : categoryCard.frameBorderColor

            Behavior on color {
                ColorAnimation { duration: Kirigami.Units.shortDuration }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 8
                spacing: 4

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 36
                    radius: Kirigami.Units.cornerRadius
                    color: Kirigami.Theme.backgroundColor
                    border.width: 1
                    border.color: categoryCard.frameBorderColor

                    GridLayout {
                        anchors.centerIn: parent
                        width: 28
                        height: 28
                        columns: 2
                        rows: 2
                        rowSpacing: 2
                        columnSpacing: 2

                        Repeater {
                            model: Math.min(4, Math.max(0, categoryCard.totalCount - 3))

                            Kirigami.Icon {
                                required property int index
                                Layout.preferredWidth: 13
                                Layout.preferredHeight: 13
                                source: {
                                    var realIdx = index + 3;
                                    if (categoryCard.categoryModel && realIdx < categoryCard.totalCount) {
                                        return categoryCard.categoryModel.data(categoryCard.categoryModel.index(realIdx, 0), Qt.DecorationRole) || "";
                                    }
                                    return "";
                                }
                            }
                        }
                    }
                }

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: "+" + String(categoryCard.totalCount - 3)
                    font.pixelSize: 10
                    font.weight: (folderHover.hovered || slotFocused) ? Font.DemiBold : Font.Medium
                    color: Kirigami.Theme.highlightColor
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    maximumLineCount: 1
                }
            }

            HoverHandler {
                id: folderHover
                cursorShape: Qt.PointingHandCursor
                onHoveredChanged: {
                    if (hovered) {
                        categoryCard.slotSelected(3);
                    }
                }
            }

            TapHandler {
                acceptedButtons: Qt.LeftButton
                onTapped: folderSlot.activate()
            }
        }
    }
}
