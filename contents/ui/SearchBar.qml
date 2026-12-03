/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.plasma.extras as PlasmaExtras

PlasmaExtras.SearchField {
    id: searchField

    property var searchRunnerModel: null
    property bool isSearching: false
    property var searchListRef: null
    property var libraryViewRef: null

    signal closeRequested()

    implicitHeight: 38
    placeholderText: "Buscar aplicaciones, archivos, cálculos…"
    Accessible.name: "Buscar aplicaciones, archivos o acciones"

    function clearSearch() {
        queryDebounce.stop();
        searchField.clear();
        if (searchRunnerModel) {
            searchRunnerModel.query = "";
        }
    }

    Timer {
        id: queryDebounce
        interval: 60
        repeat: false
        onTriggered: {
            if (searchField.searchRunnerModel) {
                searchField.searchRunnerModel.query = searchField.text;
            }
        }
    }

    onTextChanged: {
        if (text.trim().length === 0) {
            queryDebounce.stop();
            if (searchRunnerModel) {
                searchRunnerModel.query = "";
            }
        } else {
            queryDebounce.restart();
        }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && isSearching) {
            event.accepted = true;
            clearSearch();
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            event.accepted = true;
            if (isSearching && searchListRef) {
                if (queryDebounce.running && searchRunnerModel) {
                    queryDebounce.stop();
                    searchRunnerModel.query = searchField.text;
                }
                searchListRef.requestTriggerCurrent();
            }
        } else if (event.key === Qt.Key_Down) {
            event.accepted = true;
            if (isSearching && searchListRef) {
                searchListRef.focusResults();
            } else if (!isSearching && libraryViewRef) {
                libraryViewRef.focusDefault();
            }
        } else if (event.key === Qt.Key_Up) {
            event.accepted = true;
            if (isSearching && searchListRef && searchListRef.currentIndex > 0) {
                searchListRef.currentIndex--;
            }
        }
    }
}
