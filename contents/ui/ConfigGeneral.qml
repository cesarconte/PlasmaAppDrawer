/*
    SPDX-FileCopyrightText: 2013-2014 Eike Hein <hein@kde.org>
    SPDX-FileCopyrightText: 2021 Prateek SU <pankajsunal123@gmail.com>
    SPDX-FileCopyrightText: 2022 Friedrich Schriewer <friedrich.schriewer@gmx.net>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2

import org.kde.draganddrop as DragDrop
import org.kde.iconthemes as KIconThemes
import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

KCM.SimpleKCM {
    id: configGeneral

    property string cfg_icon: "applications-all-symbolic"
    property bool cfg_useCustomButtonImage: false
    property string cfg_customButtonImage: ""

    property alias cfg_launcherPosition: launcherPosition.currentIndex
    property alias cfg_floating: floating.checked
    property alias cfg_offsetX: screenOffset.value
    property alias cfg_offsetY: panelOffset.value

    property alias cfg_appsIconSize: appsIconSize.currentIndex
    property alias cfg_numberColumns: numberColumns.value
    property alias cfg_numberOfRows: numberOfRows.value

    Kirigami.FormLayout {
        anchors.left: parent.left
        anchors.right: parent.right

        QQC2.Button {
            id: iconButton

            Kirigami.FormData.label: "Icono:"
            Accessible.name: "Configurar icono del lanzador"

            implicitWidth: previewFrame.width + Kirigami.Units.smallSpacing * 2
            implicitHeight: previewFrame.height + Kirigami.Units.smallSpacing * 2

            checkable: true
            checked: dropArea.containsAcceptableDrag || iconMenu.opened

            onClicked: iconMenu.opened ? iconMenu.close() : iconMenu.open()

            DragDrop.DropArea {
                id: dropArea

                property bool containsAcceptableDrag: false

                anchors.fill: parent

                onDragEnter: event => {
                    const urlString = event.mimeData.url.toString();
                    const extensions = [".png", ".xpm", ".svg", ".svgz"];
                    containsAcceptableDrag = urlString.startsWith("file:///") && extensions.some(ext => urlString.endsWith(ext));
                    if (!containsAcceptableDrag) {
                        event.ignore();
                    }
                }

                onDragLeave: containsAcceptableDrag = false

                onDrop: event => {
                    if (containsAcceptableDrag) {
                        iconDialog.setCustomButtonImage(decodeURIComponent(event.mimeData.url.toString().substring("file://".length)));
                    }
                    containsAcceptableDrag = false;
                }
            }

            KIconThemes.IconDialog {
                id: iconDialog

                function setCustomButtonImage(image) {
                    configGeneral.cfg_customButtonImage = image || configGeneral.cfg_icon || "applications-all-symbolic";
                    configGeneral.cfg_useCustomButtonImage = true;
                }

                onIconNameChanged: setCustomButtonImage(iconName)
            }

            KSvg.FrameSvgItem {
                id: previewFrame
                anchors.centerIn: parent
                imagePath: Plasmoid.location === PlasmaCore.Types.Vertical || Plasmoid.location === PlasmaCore.Types.Horizontal
                    ? "widgets/panel-background"
                    : "widgets/background"
                width: Kirigami.Units.iconSizes.large + fixedMargins.left + fixedMargins.right
                height: Kirigami.Units.iconSizes.large + fixedMargins.top + fixedMargins.bottom

                Kirigami.Icon {
                    anchors.centerIn: parent
                    width: Kirigami.Units.iconSizes.large
                    height: width
                    source: configGeneral.cfg_useCustomButtonImage
                        ? configGeneral.cfg_customButtonImage
                        : (configGeneral.cfg_icon || "applications-all-symbolic")
                }
            }

            QQC2.Menu {
                id: iconMenu
                y: parent.height + 4

                onClosed: iconButton.checked = false

                QQC2.MenuItem {
                    text: "Elegir icono…"
                    icon.name: "document-open-folder"
                    onTriggered: iconDialog.open()
                }
                QQC2.MenuItem {
                    text: "Restablecer icono predeterminado"
                    icon.name: "edit-clear"
                    onTriggered: {
                        configGeneral.cfg_icon = "applications-all-symbolic";
                        configGeneral.cfg_customButtonImage = "";
                        configGeneral.cfg_useCustomButtonImage = false;
                    }
                }
            }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: "Posición del cajón"
        }

        QQC2.ComboBox {
            id: launcherPosition
            Kirigami.FormData.label: "Posición:"
            model: [
                "Predeterminado",
                "Centro horizontal",
                "Centro de la pantalla"
            ]
            onCurrentIndexChanged: {
                if (currentIndex === 2) {
                    floating.checked = true;
                }
            }
        }

        QQC2.Switch {
            id: floating
            Kirigami.FormData.label: "Modo flotante:"
            text: "Separar el cajón del panel"
            enabled: launcherPosition.currentIndex !== 2
        }

        QQC2.Slider {
            id: screenOffset
            visible: floating.checked
            Kirigami.FormData.label: "Desplazamiento lateral (0 = automático):"
            from: 0
            to: 100
            stepSize: 1
        }

        QQC2.Slider {
            id: panelOffset
            visible: floating.checked
            Kirigami.FormData.label: "Desplazamiento respecto al panel (0 = automático):"
            from: 0
            to: 100
            stepSize: 1
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: "Rejilla y tamaño"
        }

        QQC2.ComboBox {
            id: appsIconSize
            Kirigami.FormData.label: "Tamaño de iconos:"
            model: ["Pequeño", "Mediano", "Grande", "Enorme"]
        }

        QQC2.SpinBox {
            id: numberColumns
            Kirigami.FormData.label: "Columnas en vista expandida:"
            from: 4
            to: 8
            stepSize: 1
        }

        QQC2.SpinBox {
            id: numberOfRows
            Kirigami.FormData.label: "Filas visibles en vista expandida:"
            from: 4
            to: 8
            stepSize: 1
        }
    }
}
