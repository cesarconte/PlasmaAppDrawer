/*
    SPDX-FileCopyrightText: 2026 CachyOS UI contributors
    SPDX-License-Identifier: GPL-3.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import CachyOS.UI

CachySearchField {
    id: searchField

    property var textField: searchField

    pillStyle: true
    implicitHeight: 36
    font.pixelSize: 13
    placeholderText: i18n("Search applications, files, calculations…")

    onTextChanged: {
        searchField.forceActiveFocus(Qt.ShortcutFocusReason);
        if (typeof runnerModel !== "undefined" && runnerModel) {
            runnerModel.query = text;
        }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            event.accepted = true;
            if (typeof main !== "undefined" && main.searching) {
                searchField.clear();
            } else if (typeof root !== "undefined" && root && root.toggle) {
                root.toggle();
            }
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            event.accepted = true;
            if (typeof main !== "undefined" && main.searching && typeof searchListView !== "undefined") {
                searchListView.triggerCurrent();
            }
        } else if (event.key === Qt.Key_Down) {
            event.accepted = true;
            if (typeof main !== "undefined" && main.searching && typeof searchListView !== "undefined") {
                searchListView.forceActiveFocus();
                if (searchListView.currentIndex < searchListView.count - 1) {
                    searchListView.currentIndex++;
                }
            }
        } else if (event.key === Qt.Key_Up) {
            event.accepted = true;
            if (typeof main !== "undefined" && main.searching && typeof searchListView !== "undefined" && searchListView.currentIndex > 0) {
                searchListView.currentIndex--;
            }
        }
    }
}
