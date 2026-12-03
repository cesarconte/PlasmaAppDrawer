/*
    SPDX-FileCopyrightText: 2014 Weng Xuetian <wengxt@gmail.com>
    SPDX-FileCopyrightText: 2013-2017 Eike Hein <hein@kde.org>
    SPDX-FileCopyrightText: 2021 Prateek SU <pankajsunal123@gmail.com>
    SPDX-FileCopyrightText: 2022 Friedrich Schriewer <friedrich.schriewer@gmx.net>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components 3.0 as PlasmaComponents
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

PlasmaCore.Dialog {
    id: root

    objectName: "popupWindow"

    property var launcher: null
    property var appCatalogModel: null
    property var searchRunnerModel: null
    property var highlightMargins: ({ top: 0, bottom: 0, left: 0, right: 0 })

    hideOnWindowDeactivate: true
    location: (Plasmoid.configuration.floating || Plasmoid.configuration.launcherPosition === 2)
        ? PlasmaCore.Types.Floating
        : Plasmoid.location

    readonly property int iconSize: {
        switch (Plasmoid.configuration.appsIconSize) {
        case 0: return Kirigami.Units.iconSizes.smallMedium;
        case 1: return Kirigami.Units.iconSizes.medium;
        case 2: return Kirigami.Units.iconSizes.large;
        case 3: return Kirigami.Units.iconSizes.huge;
        default: return Kirigami.Units.iconSizes.huge;
        }
    }

    readonly property int columns: Plasmoid.configuration.numberColumns
    readonly property int rows: Plasmoid.configuration.numberOfRows

    readonly property int marginPad: 2 * Math.max(
        (highlightMargins ? (highlightMargins.top + highlightMargins.bottom) : 0),
        (highlightMargins ? (highlightMargins.left + highlightMargins.right) : 0)
    )
    readonly property int cellSizeHeight: iconSize + Math.round(Kirigami.Units.gridUnit * 3.5) + 8
    readonly property int cellSizeWidth: Math.max(iconSize + Math.round(Kirigami.Units.gridUnit * 2.8), 108)

    readonly property rect availGlobalRect: {
        var screen = (launcher && launcher.screenGeometry && launcher.screenGeometry.width > 0 && launcher.screenGeometry.height > 0)
            ? launcher.screenGeometry
            : Qt.rect(0, 0, 1920, 1080);
        var avail = (launcher && launcher.availableScreenRect && launcher.availableScreenRect.width > 0 && launcher.availableScreenRect.height > 0)
            ? launcher.availableScreenRect
            : Qt.rect(0, 0, screen.width, screen.height);
        return Qt.rect(screen.x + avail.x, screen.y + avail.y, avail.width, avail.height);
    }

    function showContextMenu(target, xPos, yPos, actionList, cb) {
        contextMenuLayer.show(target, xPos, yPos, actionList, cb);
    }

    function toggle() {
        root.visible = false;
    }

    function reset() {
        contextMenuLayer.hide();
        main.reset();
    }

    function updatePosition(force) {
        if (!visible && !force) {
            return;
        }
        const winW = width > 0 ? width : fs.width;
        const winH = height > 0 ? height : fs.height;
        var pos = popupPosition(winW, winH);
        x = pos.x;
        y = pos.y;
    }

    function popupPosition(winW, winH) {
        var avail = availGlobalRect;
        var edgeMargin = Kirigami.Units.smallSpacing;
        var isFloating = Boolean(Plasmoid.configuration.floating);
        var posMode = Number(Plasmoid.configuration.launcherPosition);

        var extraX = isFloating ? (Number(Plasmoid.configuration.offsetX) > 0
            ? Number(Plasmoid.configuration.offsetX)
            : Kirigami.Units.largeSpacing) : 0;
        var extraY = isFloating ? (Number(Plasmoid.configuration.offsetY) > 0
            ? Number(Plasmoid.configuration.offsetY)
            : Kirigami.Units.largeSpacing) : 0;

        var launcherGlobal = launcher ? launcher.mapToGlobal(0, 0) : Qt.point(avail.x, avail.y + avail.height);
        var px = avail.x + edgeMargin;
        var py = avail.y + avail.height - winH - edgeMargin;

        if (posMode === 2) {
            px = avail.x + Math.round((avail.width - winW) / 2);
            py = avail.y + Math.round((avail.height - winH) / 2);
        } else {
            if (posMode === 1) {
                px = avail.x + Math.round((avail.width - winW) / 2);
            } else if (Plasmoid.location === PlasmaCore.Types.LeftEdge) {
                px = avail.x + extraX;
            } else if (Plasmoid.location === PlasmaCore.Types.RightEdge) {
                px = avail.x + avail.width - winW - extraX;
            } else {
                const horizMid = avail.x + (avail.width / 2);
                px = (launcherGlobal.x < horizMid)
                    ? Math.max(avail.x + extraX, launcherGlobal.x)
                    : Math.min(avail.x + avail.width - winW - extraX, launcherGlobal.x + (launcher ? launcher.width : 0) - winW);
            }

            if (Plasmoid.location === PlasmaCore.Types.TopEdge) {
                py = avail.y + extraY;
            } else if (Plasmoid.location === PlasmaCore.Types.BottomEdge) {
                py = avail.y + avail.height - winH - extraY;
            } else {
                py = Math.max(avail.y + edgeMargin, Math.min(launcherGlobal.y, avail.y + avail.height - winH - edgeMargin));
            }
        }

        px = Math.max(avail.x + edgeMargin, Math.min(px, avail.x + avail.width - winW - edgeMargin));
        py = Math.max(avail.y + edgeMargin, Math.min(py, avail.y + avail.height - winH - edgeMargin));
        return Qt.point(Math.round(px), Math.round(py));
    }

    onWindowDeactivated: {
        if (launcher && launcher.noteDrawerDeactivated) {
            launcher.noteDrawerDeactivated();
        }
    }

    onVisibleChanged: {
        if (!visible) {
            reset();
        } else {
            updatePosition(false);
            requestActivate();
            main.focusSearch();
            if (launcher && launcher.openRequestTimestampMs > 0) {
                launcher.logPerfMetric("drawer_open", Date.now() - launcher.openRequestTimestampMs);
            }
        }
    }

    onWidthChanged: updatePosition(false)
    onHeightChanged: updatePosition(false)

    FocusScope {
        id: fs
        focus: true

        readonly property real innerPadding: Kirigami.Units.largeSpacing
        readonly property int maxAvailWidth: Math.max(360, Math.floor(root.availGlobalRect.width - Kirigami.Units.gridUnit * 2))
        readonly property int maxAvailHeight: Math.max(400, Math.floor(root.availGlobalRect.height - Kirigami.Units.gridUnit * 2))

        width: Math.min(maxAvailWidth, Math.max(520, (root.cellSizeWidth * root.columns) + innerPadding * 2 + 16))
        height: Math.min(maxAvailHeight, Math.max(560, 96 + (root.cellSizeHeight * root.rows) + innerPadding * 2))

        function showContextMenu(target, xPos, yPos, actionList, cb) {
            contextMenuLayer.show(target, xPos, yPos, actionList, cb);
        }

        Item {
            id: mainItem
            anchors.fill: parent

            function showContextMenu(target, xPos, yPos, actionList, cb) {
                fs.showContextMenu(target, xPos, yPos, actionList, cb);
            }

            MainView {
                id: main
                anchors.fill: parent
                anchors.margins: fs.innerPadding
                launcher: root.launcher
                appCatalogModel: root.appCatalogModel
                searchRunnerModel: root.searchRunnerModel
                configuredColumns: root.columns
                cellSizeWidth: root.cellSizeWidth
                cellSizeHeight: root.cellSizeHeight
                iconSize: root.iconSize
                onCloseRequested: root.toggle()
            }
        }

        // Menú contextual inline adaptado a Wayland (navegable por ratón y teclado)
        FocusScope {
            id: contextMenuLayer
            anchors.fill: parent
            z: 99999
            visible: false

            property var actions: []
            property var callback: null
            property int activeIndex: -1
            property Item previousFocusItem: null

            function _moveSelection(step) {
                if (!actions || actions.length === 0) {
                    return;
                }
                var idx = activeIndex;
                for (let attempts = 0; attempts < actions.length; attempts++) {
                    idx = (idx + step + actions.length) % actions.length;
                    const item = actions[idx];
                    if (item && item.type !== "separator" && item.type !== "title" && (item.enabled === undefined || item.enabled)) {
                        activeIndex = idx;
                        return;
                    }
                }
            }

            function _triggerActive() {
                if (activeIndex < 0 || activeIndex >= actions.length) {
                    return;
                }
                const item = actions[activeIndex];
                if (!item || item.type === "separator") {
                    return;
                }
                const cb = callback;
                const aId = item.actionId;
                const aArg = item.actionArgument;
                hide(false);
                if (cb) {
                    cb(aId, aArg);
                }
            }

            function show(target, xPos, yPos, actionList, cb) {
                previousFocusItem = root.activeFocusItem;
                actions = actionList || [];
                callback = cb || null;
                activeIndex = -1;

                const relX = (xPos !== undefined && xPos !== null) ? Number(xPos) : (target ? target.width / 2 : 0);
                const relY = (yPos !== undefined && yPos !== null) ? Number(yPos) : (target ? target.height : 0);
                const pt = target ? target.mapToItem(contextMenuLayer, relX, relY) : Qt.point(relX, relY);

                const menuW = 248;
                let estimatedH = 14;
                for (let i = 0; i < actions.length; i++) {
                    estimatedH += (actions[i].type === "separator" ? 9 : 32);
                }

                let posX = pt.x + 2;
                if (posX + menuW > contextMenuLayer.width - 12) {
                    posX = Math.max(12, pt.x - menuW - 2);
                }

                let posY = pt.y + 4;
                if (posY + estimatedH > contextMenuLayer.height - 12) {
                    posY = Math.max(12, pt.y - estimatedH - 4);
                }

                menuBox.x = Math.round(posX);
                menuBox.y = Math.round(posY);
                contextMenuLayer.visible = true;
                contextMenuLayer.forceActiveFocus();
                _moveSelection(1);
            }

            function hide(notifyDismiss) {
                if (!contextMenuLayer.visible) {
                    return;
                }
                const shouldNotify = (notifyDismiss === undefined) ? true : Boolean(notifyDismiss);
                const cb = callback;
                const prev = previousFocusItem;
                contextMenuLayer.visible = false;
                actions = [];
                callback = null;
                previousFocusItem = null;
                activeIndex = -1;
                if (shouldNotify && cb) {
                    cb(null, null);
                }
                if (prev && prev.visible) {
                    prev.forceActiveFocus();
                } else if (root.visible) {
                    main.focusSearch();
                }
            }

            Keys.onDownPressed: event => {
                event.accepted = true;
                _moveSelection(1);
            }
            Keys.onUpPressed: event => {
                event.accepted = true;
                _moveSelection(-1);
            }
            Keys.onReturnPressed: event => {
                event.accepted = true;
                _triggerActive();
            }
            Keys.onEnterPressed: event => {
                event.accepted = true;
                _triggerActive();
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                onPressed: mouse => {
                    var posInBox = menuBox.mapFromItem(contextMenuLayer, mouse.x, mouse.y);
                    if (posInBox.x < 0 || posInBox.x > menuBox.width || posInBox.y < 0 || posInBox.y > menuBox.height) {
                        contextMenuLayer.hide();
                    } else {
                        mouse.accepted = false;
                    }
                }
            }

            Rectangle {
                id: menuBox
                width: 248
                implicitHeight: menuCol.implicitHeight + 12
                height: implicitHeight
                radius: Kirigami.Units.cornerRadius
                color: Kirigami.Theme.backgroundColor
                border.width: 1
                border.color: Kirigami.ColorUtils.linearInterpolation(
                    Kirigami.Theme.backgroundColor,
                    Kirigami.Theme.textColor,
                    Kirigami.Theme.frameContrast
                )

                Column {
                    id: menuCol
                    width: parent.width - 12
                    x: 6
                    y: 6
                    spacing: 2

                    Repeater {
                        model: contextMenuLayer.actions

                        Loader {
                            id: menuLoader
                            required property var modelData
                            required property int index

                            width: menuCol.width
                            height: item ? item.implicitHeight : ((modelData.type === "separator") ? 9 : 32)
                            sourceComponent: (modelData.type === "separator") ? menuSepComp : menuItemComp

                            property var itemData: modelData
                            property int itemIndex: index
                        }
                    }
                }
            }

            Component {
                id: menuSepComp
                Kirigami.Separator {
                    width: menuCol.width
                }
            }

            Component {
                id: menuItemComp
                Rectangle {
                    id: menuRow
                    width: menuCol.width
                    implicitHeight: 32
                    radius: Kirigami.Units.cornerRadius

                    readonly property var rowData: (parent && "itemData" in parent) ? parent.itemData : ({})
                    readonly property int rowIndex: (parent && "itemIndex" in parent) ? Number(parent.itemIndex) : -1
                    readonly property bool rowEnabled: rowData.type !== "title" && ("enabled" in rowData ? rowData.enabled : true)
                    readonly property bool isDestructive: Boolean(rowData.actionId === "_panel_pin_toggle"
                        && rowData.actionArgument && rowData.actionArgument.isPinned)
                    readonly property bool isActive: contextMenuLayer.activeIndex === rowIndex || rowMouse.containsMouse

                    color: isActive && rowEnabled ? Qt.alpha(Kirigami.Theme.highlightColor, 0.22) : "transparent"

                    Accessible.role: Accessible.MenuItem
                    Accessible.name: rowData.text || ""

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 8

                        Kirigami.Icon {
                            Layout.preferredWidth: Kirigami.Units.iconSizes.small
                            Layout.preferredHeight: Kirigami.Units.iconSizes.small
                            visible: Boolean(menuRow.rowData.icon && String(menuRow.rowData.icon).length > 0)
                            source: menuRow.rowData.icon || ""
                            color: menuRow.isDestructive ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
                        }

                        PlasmaComponents.Label {
                            Layout.fillWidth: true
                            text: menuRow.rowData.text || ""
                            elide: Text.ElideRight
                            color: !menuRow.rowEnabled
                                ? Kirigami.Theme.disabledTextColor
                                : (menuRow.isDestructive ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor)
                        }
                    }

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: menuRow.rowEnabled
                        cursorShape: Qt.PointingHandCursor
                        onEntered: contextMenuLayer.activeIndex = menuRow.rowIndex
                        onClicked: {
                            const cb = contextMenuLayer.callback;
                            const aId = menuRow.rowData.actionId;
                            const aArg = menuRow.rowData.actionArgument;
                            contextMenuLayer.hide(false);
                            if (cb) {
                                cb(aId, aArg);
                            }
                        }
                    }
                }
            }
        }

        // Precedencia exacta de Esc (RF-02):
        // 1) Menú contextual -> 2) Búsqueda activa -> 3) Categoría expandida -> 4) Cerrar Drawer
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                event.accepted = true;
                if (contextMenuLayer.visible) {
                    contextMenuLayer.hide();
                } else if (main.searching) {
                    main.clearSearch();
                } else if (main.isExpanded) {
                    main.collapseCategory();
                } else {
                    root.visible = false;
                }
            }
        }
    }
}
