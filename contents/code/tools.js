/*
    SPDX-FileCopyrightText: 2013 Aurélien Gâteau <agateau@kde.org>
    SPDX-FileCopyrightText: 2013-2015 Eike Hein <hein@kde.org>
    SPDX-FileCopyrightText: 2017 Ivan Cukic <ivan.cukic@kde.org>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

.pragma library

function appendSecondaryActions(actions, list, addedSeparator) {
    if (!list || !Array.isArray(list) || list.length === 0) {
        return addedSeparator;
    }

    var hasSep = addedSeparator;
    for (var i = 0; i < list.length; i++) {
        var item = list[i];
        if (!item || typeof item !== "object") {
            continue;
        }
        if (item.type === "separator") {
            actions.push({ type: "separator" });
            hasSep = true;
        } else if (item.text && String(item.text).trim().length > 0) {
            if (!hasSep) {
                actions.push({ type: "separator" });
                hasSep = true;
            }
            actions.push({
                text: String(item.text),
                icon: item.icon ? String(item.icon) : "",
                actionId: item.actionId ? String(item.actionId) : "",
                actionArgument: item.actionArgument !== undefined ? item.actionArgument : null
            });
        }
    }
    return hasSep;
}

function fillActionMenu(actionMenu, opts) {
    if (!actionMenu || !opts) {
        return;
    }

    var isApp = Boolean(opts.isApplication);
    var hasLocalFile = Boolean(opts.hasLocalFile);
    var appUrl = opts.appUrl ? String(opts.appUrl) : "";
    var pinAvailable = Boolean(opts.pinAvailable);
    var isPinned = Boolean(opts.isPinned);
    var canEditApps = Boolean(opts.canEditApplications);

    var actions = [];

    // 1. Acción principal adaptada
    actions.push({
        text: (isApp || hasLocalFile) ? "Abrir" : "Ejecutar",
        icon: "system-run",
        actionId: "_app_open",
        actionArgument: null
    });

    // 2. Fijar / Desfijar en el gestor de tareas del panel (solo apps y si hay gestor compatible)
    if (isApp && pinAvailable && appUrl.length > 0) {
        actions.push({
            text: isPinned ? "Desfijar del panel" : "Fijar en el panel",
            icon: isPinned ? "window-unpin" : "window-pin",
            actionId: "_panel_pin_toggle",
            actionArgument: { url: appUrl, isPinned: isPinned }
        });
    }

    // 3. Mostrar en el gestor de archivos (solo si hay archivo/ruta local válida)
    if (hasLocalFile && appUrl.length > 0) {
        actions.push({
            text: "Mostrar en el gestor de archivos",
            icon: "system-file-manager",
            actionId: "_show_in_folder",
            actionArgument: { url: appUrl }
        });
    }

    // 4. Acciones rápidas (.desktop Jump Lists si es app) y acciones secundarias de KRunner
    var hasSep = false;
    if (isApp) {
        hasSep = appendSecondaryActions(actions, opts.desktopActions, hasSep);
    }
    appendSecondaryActions(actions, opts.runnerActions, hasSep);

    // 5. Editar aplicaciones (solo apps y si kmenuedit está disponible)
    if (isApp && canEditApps) {
        actions.push({ type: "separator" });
        actions.push({
            text: "Editar aplicaciones…",
            icon: "kmenuedit",
            actionId: "_menu_edit",
            actionArgument: null
        });
    }

    actionMenu.actionList = actions;
}

function triggerAction(model, index, actionId, actionArgument, launcher) {
    if (actionId === "_app_open") {
        if (model && model.trigger) {
            return Boolean(model.trigger(index, "", null));
        }
        return false;
    }

    if (actionId === "_panel_pin_toggle") {
        if (launcher && launcher.togglePanelPin && actionArgument && actionArgument.url) {
            launcher.togglePanelPin(actionArgument.url);
        }
        return false;
    }

    if (actionId === "_show_in_folder") {
        if (launcher && launcher.showInFileManager && actionArgument && actionArgument.url) {
            return Boolean(launcher.showInFileManager(actionArgument.url));
        }
        return false;
    }

    if (actionId === "_menu_edit") {
        if (launcher && launcher.runMenuEditor) {
            return Boolean(launcher.runMenuEditor());
        }
        return false;
    }

    if (model && model.trigger) {
        return Boolean(model.trigger(index, actionId || "", actionArgument !== undefined ? actionArgument : null));
    }

    return false;
}
