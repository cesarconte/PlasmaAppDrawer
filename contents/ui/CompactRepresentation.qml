/*
    SPDX-FileCopyrightText: 2013-2014 Eike Hein <hein@kde.org>
    SPDX-FileCopyrightText: 2021 Prateek SU <pankajsunal123@gmail.com>
    SPDX-FileCopyrightText: 2022 Friedrich Schriewer <friedrich.schriewer@gmx.net>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

Item {
    id: compactRoot

    property var launcher: null

    readonly property bool inPanel: Plasmoid.formFactor === PlasmaCore.Types.Horizontal
        || Plasmoid.formFactor === PlasmaCore.Types.Vertical
    readonly property bool useCustomButtonImage: Plasmoid.configuration.useCustomButtonImage
        && String(Plasmoid.configuration.customButtonImage).length > 0
    readonly property bool drawerOpen: Boolean(launcher && launcher.drawerOpen)

    visible: true
    Layout.minimumWidth: Kirigami.Units.iconSizes.small
    Layout.minimumHeight: Kirigami.Units.iconSizes.small
    Layout.fillHeight: inPanel && Plasmoid.formFactor === PlasmaCore.Types.Horizontal
    Layout.fillWidth: inPanel && Plasmoid.formFactor === PlasmaCore.Types.Vertical
    Layout.preferredWidth: (inPanel && Plasmoid.formFactor === PlasmaCore.Types.Horizontal)
        ? compactRoot.height
        : Kirigami.Units.iconSizes.large
    Layout.preferredHeight: (inPanel && Plasmoid.formFactor === PlasmaCore.Types.Vertical)
        ? compactRoot.width
        : Kirigami.Units.iconSizes.large

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: "App Drawer"
    Accessible.description: "Abrir o cerrar el cajón de aplicaciones"
    Accessible.onPressAction: {
        if (compactRoot.launcher) {
            compactRoot.launcher.toggleDrawer(false);
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: Kirigami.Units.cornerRadius
        color: {
            if (compactRoot.drawerOpen) {
                return Qt.alpha(Kirigami.Theme.highlightColor, 0.22);
            }
            if (hoverHandler.hovered || compactRoot.activeFocus) {
                return Qt.alpha(Kirigami.Theme.highlightColor, 0.16);
            }
            return "transparent";
        }
        border.width: compactRoot.activeFocus ? 1 : 0
        border.color: Kirigami.Theme.focusColor

        Behavior on color {
            ColorAnimation { duration: Kirigami.Units.shortDuration }
        }
    }

    Kirigami.Icon {
        id: buttonIcon
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height)
        height: width
        source: compactRoot.useCustomButtonImage
            ? Plasmoid.configuration.customButtonImage
            : (Plasmoid.configuration.icon || "applications-all-symbolic")
        active: hoverHandler.hovered || compactRoot.drawerOpen
        smooth: true
    }

    HoverHandler {
        id: hoverHandler
        cursorShape: Qt.PointingHandCursor
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton
        onTapped: {
            if (compactRoot.launcher) {
                compactRoot.launcher.toggleDrawer(true);
            }
        }
    }

    Keys.onReturnPressed: event => {
        event.accepted = true;
        if (compactRoot.launcher) {
            compactRoot.launcher.toggleDrawer(false);
        }
    }

    Keys.onSpacePressed: event => {
        event.accepted = true;
        if (compactRoot.launcher) {
            compactRoot.launcher.toggleDrawer(false);
        }
    }
}
