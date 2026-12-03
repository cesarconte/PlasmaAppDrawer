/*
    SPDX-FileCopyrightText: 2022 Friedrich Schriewer <friedrich.schriewer@gmx.net>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

Item {
    id: main

    property var launcher: null
    property var appCatalogModel: null
    property var searchRunnerModel: null
    property int configuredColumns: 5
    property int cellSizeWidth: 96
    property int cellSizeHeight: 96
    property int iconSize: 64

    readonly property bool searching: searchBar.text.trim().length > 0
    readonly property alias isExpanded: appsCategorizedView.isExpanded

    signal closeRequested()

    function focusSearch() {
        searchBar.forceActiveFocus(Qt.ShortcutFocusReason);
    }

    function clearSearch() {
        searchBar.clearSearch();
    }

    function collapseCategory() {
        appsCategorizedView.reset();
    }

    function reset() {
        searchBar.clearSearch();
        appsCategorizedView.reset();
    }

    function showContextMenu(target, xPos, yPos, actionList, cb) {
        var p = main.parent;
        while (p) {
            if (typeof p.showContextMenu === "function") {
                p.showContextMenu(target, xPos, yPos, actionList, cb);
                return;
            }
            p = p.parent;
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Kirigami.Units.mediumSpacing

        SearchBar {
            id: searchBar
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            searchRunnerModel: main.searchRunnerModel
            isSearching: main.searching
            searchListRef: searchListView
            libraryViewRef: appsCategorizedView
            onCloseRequested: main.closeRequested()
        }

        Item {
            id: contentArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            AppsCategorized {
                id: appsCategorizedView
                anchors.fill: parent
                visible: !main.searching
                launcher: main.launcher
                appCatalogModel: main.appCatalogModel
                configuredColumns: main.configuredColumns
                cellSizeWidth: main.cellSizeWidth
                cellSizeHeight: main.cellSizeHeight
                iconSize: main.iconSize
                searchBarRef: searchBar
                onCloseRequested: main.closeRequested()
            }

            SearchList {
                id: searchListView
                anchors.fill: parent
                visible: main.searching
                launcher: main.launcher
                searchRunnerModel: main.searchRunnerModel
                searchBarRef: searchBar
                onCloseRequested: main.closeRequested()
            }
        }
    }
}
