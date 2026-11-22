/*****************************************************************************
 *   Copyright (C) 2013-2014 by Eike Hein <hein@kde.org>                     *
 *   Copyright (C) 2021 by Prateek SU <pankajsunal123@gmail.com>             *
 *   Copyright (C) 2022 by Friedrich Schriewer <friedrich.schriewer@gmx.net> *
 *                                                                           *
 *   This program is free software; you can redistribute it and/or modify    *
 *   it under the terms of the GNU General Public License as published by    *
 *   the Free Software Foundation; either version 2 of the License, or       *
 *   (at your option) any later version.                                     *
 *                                                                           *
 *   This program is distributed in the hope that it will be useful,         *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of          *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the           *
 *   GNU General Public License for more details.                            *
 *                                                                           *
 *   You should have received a copy of the GNU General Public License       *
 *   along with this program; if not, write to the                           *
 *   Free Software Foundation, Inc.,                                         *
 *   51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA .          *
 ****************************************************************************/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts

import org.kde.plasma.components 3.0 as PlasmaComponents
import org.kde.plasma.core as PlasmaCore
import org.kde.draganddrop 2.0 as DragDrop
import org.kde.kirigami 2.3 as Kirigami

import org.kde.ksvg 1.0 as KSvg
import org.kde.plasma.plasmoid 2.0
import org.kde.kcmutils as KCM
import CachyOS.UI

import org.kde.iconthemes as KIconThemes
import org.kde.kquickcontrols as KQuickControls


KCM.SimpleKCM {
    id: configGeneral

    property bool isDash: (Plasmoid.pluginName === "org.kde.plasma.kickerdash")

    property string cfg_icon: Plasmoid.configuration.icon
    property bool cfg_useCustomButtonImage: Plasmoid.configuration.useCustomButtonImage
    property string cfg_customButtonImage: Plasmoid.configuration.customButtonImage

    property alias cfg_floating: floating.checked
    property alias cfg_launcherPosition: launcherPosition.currentIndex
    property alias cfg_offsetX: screenOffset.value
    property alias cfg_offsetY: panelOffset.value

    property alias cfg_useSystemFontSettings: useSystemFontSettings.checked

    property alias cfg_appsIconSize: appsIconSize.currentIndex
    property alias cfg_numberColumns: numberColumns.value
    property alias cfg_numberOfRows: numberOfRows.value

    property alias cfg_compactListItems: compactListItems.checked
    property alias cfg_showListItemDescription: showListItemDescription.checked



  Kirigami.FormLayout {

    anchors.left: parent.left
    anchors.right: parent.right

    CachyButton {
      id: iconButton

      Kirigami.FormData.label: i18n("Icon:")

      implicitWidth: previewFrame.width + Kirigami.Units.smallSpacing * 2
      implicitHeight: previewFrame.height + Kirigami.Units.smallSpacing * 2

      checkable: true
      checked: dropArea.containsAcceptableDrag || iconMenu.opened

      onClicked: iconMenu.opened ? iconMenu.close() : iconMenu.open()

      DragDrop.DropArea {
          id: dropArea

          property bool containsAcceptableDrag: false

          anchors.fill: parent

          onDragEnter: {
              var urlString = event.mimeData.url.toString();
              var extensions = [".png", ".xpm", ".svg", ".svgz"];
              containsAcceptableDrag = urlString.indexOf("file:///") === 0 && extensions.some(function (extension) {
                  return urlString.indexOf(extension) === urlString.length - extension.length;
              });

              if (!containsAcceptableDrag) {
                  event.ignore();
              }
          }
          onDragLeave: containsAcceptableDrag = false

          onDrop: {
              if (containsAcceptableDrag) {
                  iconDialog.setCustomButtonImage(event.mimeData.url.toString().substr("file://".length));
              }
              containsAcceptableDrag = false;
          }
      }

      KIconThemes.IconDialog {
          id: iconDialog

          function setCustomButtonImage(image) {
              configGeneral.cfg_customButtonImage = image || configGeneral.cfg_icon || "start-here-kde-symbolic"
              configGeneral.cfg_useCustomButtonImage = true;
          }

          onIconNameChanged: setCustomButtonImage(iconName);
      }

      KSvg.FrameSvgItem {
          id: previewFrame
          anchors.centerIn: parent
          imagePath: Plasmoid.location === PlasmaCore.Types.Vertical || Plasmoid.location === PlasmaCore.Types.Horizontal
                  ? "widgets/panel-background" : "widgets/background"
          width: Kirigami.Units.iconSizes.large + fixedMargins.left + fixedMargins.right
          height: Kirigami.Units.iconSizes.large + fixedMargins.top + fixedMargins.bottom

          Kirigami.Icon {
              anchors.centerIn: parent
              width: Kirigami.Units.iconSizes.large
              height: width
              source: configGeneral.cfg_useCustomButtonImage ? configGeneral.cfg_customButtonImage : configGeneral.cfg_icon
          }
      }

      CachyMenu {
          id: iconMenu
          y: parent.height + 4

          onClosed: iconButton.checked = false;

          CachyMenuItem {
              text: i18nc("@item:inmenu Open icon chooser dialog", "Choose…")
              iconName: "document-open-folder"
              onTriggered: iconDialog.open()
          }
          CachyMenuItem {
              text: i18nc("@item:inmenu Reset icon to default", "Clear Icon")
              iconName: "edit-clear"
              onTriggered: {
                  configGeneral.cfg_icon = "start-here-kde-symbolic"
                  configGeneral.cfg_useCustomButtonImage = false
              }
          }
      }
    }

    CachyComboBox {
        id: launcherPosition
        Kirigami.FormData.label: i18n("Launcher Positioning:")
        model: [
            i18n("Default"),
            i18n("Horizontal Center"),
            i18n("Screen Center")
        ]
        onCurrentIndexChanged: {
          if (currentIndex == 2) {
            floating.enabled = false
            floating.checked = true
          } else {
            floating.enabled = true
          }
        }
    }

    CachySwitch {
      id: floating
      Kirigami.FormData.label: i18n("Floating:")
      text: i18n("Enable floating drawer")
      onCheckedChanged: {
        screenOffset.visible = checked
        panelOffset.visible = checked
      }
    }

    CachySlider {
      id: screenOffset
      visible: Plasmoid.configuration.floating
      Kirigami.FormData.label: i18n("Offset Screen Edge (0 is Default):")
      from: 0
      value: 0
      to: 100
      stepSize: 1
    }

    CachySlider {
      id: panelOffset
      visible: Plasmoid.configuration.floating
      Kirigami.FormData.label: i18n("Offset Panel (0 is Default):")
      from: 0
      value: 0
      to: 100
      stepSize: 1
    }

    Kirigami.Separator {
      Kirigami.FormData.isSection: true
      Kirigami.FormData.label: i18n("Grids and lists")
    }

    CachyComboBox {
        id: appsIconSize
        Kirigami.FormData.label: i18n("Grid icon size:")
        model: [i18n("Small"), i18n("Medium"), i18n("Large"), i18n("Huge")]
    }

    CachySpinBox {
      id: numberColumns
      from: 4
      to: 8
      stepSize: 1
      Kirigami.FormData.label: i18n("Number of columns in grid")
    }

    CachySpinBox {
      id: numberOfRows
      from: 4
      to: 8
      stepSize: 1
      Kirigami.FormData.label: i18n("Number of rows in grid")
    }

    CachySwitch {
      id: compactListItems
      Kirigami.FormData.label: i18n("Lists:")
      text: i18n("Compact list items")
    }

    CachySwitch {
      id: showListItemDescription
      text: i18n("Show list item description")
    }

    Item {
        Kirigami.FormData.isSection: true
    }

    CachySwitch {
      id: useSystemFontSettings
      Kirigami.FormData.label: i18n("Use system font settings")
      text: i18n("Enabled")
      checked: Plasmoid.configuration.useSystemFontSettings
    }

    Kirigami.Separator {
      Kirigami.FormData.isSection: true
      Kirigami.FormData.label: i18n("Keyboard shortcut")
    }

    KQuickControls.KeySequenceItem {
      id: shortcutItem
      Kirigami.FormData.label: i18n("Global shortcut to open the drawer:")
      keySequence: Plasmoid.globalShortcut
      modifierlessAllowed: true
      onKeySequenceChanged: {
        Plasmoid.globalShortcut = keySequence
      }
      Component.onCompleted: {
        if (!Plasmoid.globalShortcut || Plasmoid.globalShortcut.toString() === "") {
          keySequence = "F4"
        }
      }
    }
  }
}
