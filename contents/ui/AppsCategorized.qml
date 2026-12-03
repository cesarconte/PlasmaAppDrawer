/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components 3.0 as PlasmaComponents

Item {
    id: appsCategorized

    property var launcher: null
    property var appCatalogModel: null
    property var searchBarRef: null
    property int configuredColumns: 5
    property int cellSizeWidth: 96
    property int cellSizeHeight: 96
    property int iconSize: 64

    property var categoriesList: []
    property var expandedCategoryModel: null
    property string expandedCategoryTitle: ""
    readonly property bool isExpanded: expandedCategoryModel !== null
    property int refreshKey: 0

    property int focusedCardIndex: 0
    property int focusedSlotIndex: 0

    signal closeRequested()

    Timer {
        id: debounceRefreshTimer
        interval: 40
        repeat: false
        onTriggered: appsCategorized.refreshCategories()
    }

    function refreshCategories() {
        const model = appsCategorized.appCatalogModel;
        if (!model || model.rowCount() === 0) {
            categoriesList = [];
            reset();
            return;
        }
        const list = [];
        for (let i = 0; i < model.rowCount(); i++) {
            const name = model.data(model.index(i, 0), Qt.DisplayRole);
            if (!name || String(name).trim() === "") {
                continue;
            }
            const sub = model.modelForRow(i);
            if (!sub || sub.rowCount() === 0) {
                continue;
            }
            list.push({
                name: String(name),
                modelIndex: i,
                icon: model.data(model.index(i, 0), Qt.DecorationRole)
            });
        }
        refreshKey++;
        categoriesList = list;
        if (focusedCardIndex >= categoriesList.length) {
            focusedCardIndex = Math.max(0, categoriesList.length - 1);
        }
        focusedSlotIndex = Math.min(focusedSlotIndex, _maxSlotForCard(focusedCardIndex));

        if (expandedCategoryTitle.length > 0) {
            let foundModel = null;
            for (let j = 0; j < categoriesList.length; j++) {
                if (categoriesList[j].name === expandedCategoryTitle) {
                    foundModel = model.modelForRow(categoriesList[j].modelIndex);
                    break;
                }
            }
            if (foundModel) {
                expandedCategoryModel = foundModel;
            } else {
                reset();
            }
        }
    }

    function _maxSlotForCard(cardIdx) {
        if (!appsCategorized.appCatalogModel || cardIdx < 0 || cardIdx >= categoriesList.length) {
            return 0;
        }
        const entry = categoriesList[cardIdx];
        const sub = appsCategorized.appCatalogModel.modelForRow(entry.modelIndex);
        const total = sub ? sub.rowCount() : 0;
        if (total >= 5) {
            return 3;
        }
        return Math.max(0, total - 1);
    }

    function reset() {
        expandedCategoryModel = null;
        expandedCategoryTitle = "";
    }

    function focusDefault() {
        if (isExpanded) {
            expandedGrid.forceActiveFocus();
        } else {
            overviewFocus.forceActiveFocus();
        }
    }

    function _moveCardFocus(dx, dy) {
        if (categoriesList.length === 0) {
            return;
        }
        var cols = Math.max(1, Math.floor((overviewFlow.width + overviewFlow.spacing) / (overviewFlow.cardWidth + overviewFlow.spacing)));
        var slotCol = focusedSlotIndex % 2;
        var slotRow = Math.floor(focusedSlotIndex / 2);

        if (dx !== 0) {
            const nextCol = slotCol + dx;
            const maxSlot = _maxSlotForCard(focusedCardIndex);
            if (nextCol >= 0 && nextCol <= 1 && (slotRow * 2 + nextCol) <= maxSlot) {
                focusedSlotIndex = slotRow * 2 + nextCol;
            } else if (dx > 0 && focusedCardIndex + 1 < categoriesList.length) {
                focusedCardIndex++;
                focusedSlotIndex = Math.min(slotRow * 2, _maxSlotForCard(focusedCardIndex));
            } else if (dx < 0 && focusedCardIndex - 1 >= 0) {
                focusedCardIndex--;
                focusedSlotIndex = Math.min(slotRow * 2 + 1, _maxSlotForCard(focusedCardIndex));
            }
        } else if (dy !== 0) {
            const nextRow = slotRow + dy;
            const maxSlot = _maxSlotForCard(focusedCardIndex);
            if (nextRow >= 0 && nextRow <= 1 && (nextRow * 2 + slotCol) <= maxSlot) {
                focusedSlotIndex = nextRow * 2 + slotCol;
            } else if (dy > 0 && focusedCardIndex + cols < categoriesList.length) {
                focusedCardIndex += cols;
                focusedSlotIndex = Math.min(slotCol, _maxSlotForCard(focusedCardIndex));
            } else if (dy < 0 && focusedCardIndex - cols >= 0) {
                focusedCardIndex -= cols;
                focusedSlotIndex = Math.min(2 + slotCol, _maxSlotForCard(focusedCardIndex));
            } else if (dy < 0 && focusedCardIndex < cols && searchBarRef) {
                searchBarRef.forceActiveFocus();
            }
        }
        focusedSlotIndex = Math.min(focusedSlotIndex, _maxSlotForCard(focusedCardIndex));
    }

    function _cardAt(idx) {
        if (idx < 0 || idx >= cardsRepeater.count) {
            return null;
        }
        return cardsRepeater.itemAt(idx);
    }

    onAppCatalogModelChanged: refreshCategories()
    Component.onCompleted: refreshCategories()

    Connections {
        target: appsCategorized.appCatalogModel
        ignoreUnknownSignals: true
        function onModelAboutToBeReset() { appsCategorized.expandedCategoryModel = null; }
        function onCountChanged() { debounceRefreshTimer.restart(); }
        function onRefreshed() { debounceRefreshTimer.restart(); }
    }

    // Vista general: cuadrícula fluida de tarjetas por categoría
    FocusScope {
        id: overviewFocus
        anchors.fill: parent
        visible: !appsCategorized.isExpanded
        activeFocusOnTab: !appsCategorized.isExpanded

        Keys.onLeftPressed: event => { event.accepted = true; appsCategorized._moveCardFocus(-1, 0); }
        Keys.onRightPressed: event => { event.accepted = true; appsCategorized._moveCardFocus(1, 0); }
        Keys.onUpPressed: event => { event.accepted = true; appsCategorized._moveCardFocus(0, -1); }
        Keys.onDownPressed: event => { event.accepted = true; appsCategorized._moveCardFocus(0, 1); }
        Keys.onReturnPressed: event => {
            event.accepted = true;
            const card = appsCategorized._cardAt(appsCategorized.focusedCardIndex);
            if (card) {
                card.activateSlot(appsCategorized.focusedSlotIndex);
            }
        }
        Keys.onEnterPressed: event => {
            event.accepted = true;
            const card = appsCategorized._cardAt(appsCategorized.focusedCardIndex);
            if (card) {
                card.activateSlot(appsCategorized.focusedSlotIndex);
            }
        }
        Keys.onSpacePressed: event => {
            event.accepted = true;
            const card = appsCategorized._cardAt(appsCategorized.focusedCardIndex);
            if (card) {
                card.activateSlot(appsCategorized.focusedSlotIndex);
            }
        }
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
                event.accepted = true;
                const card = appsCategorized._cardAt(appsCategorized.focusedCardIndex);
                if (card) {
                    card.openSlotContextMenu(appsCategorized.focusedSlotIndex);
                }
            }
        }

        PlasmaComponents.ScrollView {
            id: overviewScroll
            anchors.fill: parent
            clip: true
            QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff
            QQC2.ScrollBar.vertical.policy: QQC2.ScrollBar.AsNeeded

            Flow {
                id: overviewFlow
                width: overviewScroll.availableWidth > 0 ? overviewScroll.availableWidth : overviewScroll.width
                spacing: 12
                topPadding: 2
                bottomPadding: 8
                leftPadding: 0
                rightPadding: 0

                readonly property real cardWidth: Math.max(160, Math.floor((width - spacing) / 2))

                Repeater {
                    id: cardsRepeater
                    model: appsCategorized.categoriesList

                    CategoryCard {
                        required property var modelData
                        required property int index

                        launcher: appsCategorized.launcher
                        title: modelData.name || ""
                        categoryModel: (appsCategorized.refreshKey >= 0 && appsCategorized.appCatalogModel && modelData)
                            ? appsCategorized.appCatalogModel.modelForRow(modelData.modelIndex)
                            : null
                        width: overviewFlow.cardWidth
                        cardFocused: overviewFocus.activeFocus && appsCategorized.focusedCardIndex === index
                        focusedSlot: cardFocused ? appsCategorized.focusedSlotIndex : -1

                        onSlotSelected: slot => {
                            appsCategorized.focusedCardIndex = index;
                            appsCategorized.focusedSlotIndex = slot;
                        }
                        onExpandRequested: {
                            appsCategorized.expandedCategoryModel = categoryModel;
                            appsCategorized.expandedCategoryTitle = modelData.name || "";
                            expandedGrid.currentIndex = 0;
                            expandedGrid.forceActiveFocus();
                        }
                        onCloseRequested: appsCategorized.closeRequested()
                    }
                }
            }
        }
    }

    // Vista expandida: rejilla completa de la categoría seleccionada
    ColumnLayout {
        id: expandedView
        anchors.fill: parent
        visible: appsCategorized.isExpanded
        spacing: Kirigami.Units.mediumSpacing

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.mediumSpacing

            PlasmaComponents.Button {
                id: backButton
                Layout.alignment: Qt.AlignVCenter
                icon.name: "go-previous"
                text: "Biblioteca"
                Accessible.name: "Volver a la biblioteca de categorías"
                activeFocusOnTab: true
                onClicked: appsCategorized.reset()
            }

            PlasmaComponents.Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.alignment: Qt.AlignVCenter
                text: appsCategorized.expandedCategoryTitle
                font.pixelSize: 15
                font.weight: Font.Bold
                elide: Text.ElideRight
            }

            PlasmaComponents.Label {
                Layout.alignment: Qt.AlignVCenter
                readonly property int appCount: appsCategorized.expandedCategoryModel
                    ? appsCategorized.expandedCategoryModel.rowCount()
                    : 0
                text: appCount + (appCount === 1 ? " aplicación" : " aplicaciones")
                font.pixelSize: 12
                color: Kirigami.Theme.textColor
                opacity: 0.72
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        PlasmaComponents.ScrollView {
            id: expandedScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff
            QQC2.ScrollBar.vertical.policy: QQC2.ScrollBar.AsNeeded

            GridView {
                id: expandedGrid
                clip: true
                focus: true
                activeFocusOnTab: appsCategorized.isExpanded
                keyNavigationEnabled: true
                readonly property int gridAvailWidth: Math.max(
                    appsCategorized.cellSizeWidth,
                    Math.floor(expandedScroll.availableWidth > 0 ? expandedScroll.availableWidth : expandedScroll.width)
                )
                readonly property int effectiveCols: Math.max(1, Math.min(
                    appsCategorized.configuredColumns,
                    Math.floor(gridAvailWidth / Math.max(96, appsCategorized.cellSizeWidth))
                ))
                cellWidth: Math.floor(gridAvailWidth / effectiveCols)
                cellHeight: appsCategorized.cellSizeHeight
                model: appsCategorized.expandedCategoryModel

                property bool movedWithKeyboard: false
                property bool movedWithWheel: false

                delegate: AppGridViewDelegate {
                    launcher: appsCategorized.launcher
                    triggerModel: expandedGrid.model
                    gridView: expandedGrid
                    cellSizeWidth: expandedGrid.cellWidth
                    cellSizeHeight: appsCategorized.cellSizeHeight
                    iconSize: appsCategorized.iconSize
                    onCloseRequested: appsCategorized.closeRequested()
                }

                Keys.onReturnPressed: event => {
                    event.accepted = true;
                    if (currentItem && typeof currentItem.trigger === "function") {
                        currentItem.trigger();
                    }
                }
                Keys.onEnterPressed: event => {
                    event.accepted = true;
                    if (currentItem && typeof currentItem.trigger === "function") {
                        currentItem.trigger();
                    }
                }
                Keys.onSpacePressed: event => {
                    event.accepted = true;
                    if (currentItem && typeof currentItem.trigger === "function") {
                        currentItem.trigger();
                    }
                }
                Keys.onPressed: event => {
                    movedWithKeyboard = true;
                    if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
                        event.accepted = true;
                        if (currentItem && typeof currentItem.openContextMenuFromKeyboard === "function") {
                            currentItem.openContextMenuFromKeyboard();
                        }
                    }
                }
            }
        }
    }
}
