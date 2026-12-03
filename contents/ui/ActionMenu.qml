/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property var actionList: []
    property Item visualParent: null
    property bool opened: false

    signal actionClicked(string actionId, var actionArgument)
    signal closed()

    function _findContextMenuHost() {
        var p = visualParent || root.parent;
        while (p) {
            if (typeof p.showContextMenu === "function") {
                return p;
            }
            p = p.parent;
        }
        return null;
    }

    function open(x, y) {
        if (!actionList || actionList.length === 0) {
            return;
        }

        var target = visualParent || root.parent || root;
        var host = _findContextMenuHost();

        if (host && typeof host.showContextMenu === "function") {
            root.opened = true;
            host.showContextMenu(target, x, y, actionList, function(actionId, actionArgument) {
                root.opened = false;
                if (actionId !== undefined && actionId !== null) {
                    root.actionClicked(String(actionId), actionArgument);
                }
                root.closed();
            });
        } else {
            console.warn("[ActionMenu] No se encontró un contenedor con showContextMenu");
        }
    }
}
