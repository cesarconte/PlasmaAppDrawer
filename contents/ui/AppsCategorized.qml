import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import CachyOS.UI

Item {
    id: appsCategorized

    property var categoriesList: []
    property var expandedCategoryModel: null
    property string expandedCategoryTitle: ""
    property bool isExpanded: expandedCategoryModel !== null
    property int refreshKey: 0

    Timer {
        id: debounceRefreshTimer
        interval: 60
        repeat: false
        onTriggered: appsCategorized.refreshCategories()
    }

    function refreshCategories() {
        if (typeof rootModel === "undefined" || !rootModel || rootModel.count === 0) return;
        var list = [];
        for (var i = 0; i < rootModel.count; i++) {
            var name = rootModel.data(rootModel.index(i, 0), Qt.DisplayRole);
            if (!name || String(name).trim() === "" || name === "Inicio y apagado") continue;
            var sub = rootModel.modelForRow(i);
            if (!sub || sub.count === 0) continue;
            list.push({
                name: name,
                modelIndex: i,
                icon: rootModel.data(rootModel.index(i, 0), Qt.DecorationRole)
            });
        }
        refreshKey++;
        categoriesList = list;
    }

    Component.onCompleted: refreshCategories()

    Connections {
        target: (typeof rootModel !== "undefined") ? rootModel : null
        function onCountChanged() { debounceRefreshTimer.restart(); }
        function onRefreshed() { debounceRefreshTimer.restart(); }
    }

    // Overview state: Grid of Category Cards (macOS Tahoe App Library)
    ScrollView {
        id: overviewScroll
        anchors.fill: parent
        visible: !appsCategorized.isExpanded
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        Flow {
            id: overviewFlow
            width: overviewScroll.availableWidth > 0 ? overviewScroll.availableWidth : overviewScroll.width
            spacing: 12
            padding: 8

            readonly property real cardWidth: Math.max(160, Math.floor((width - 28) / 2))

            // Categories from system (sorted alphabetically)
            Repeater {
                model: appsCategorized.categoriesList

                CategoryCard {
                    required property var modelData
                    title: modelData.name || ""
                    categoryModel: (appsCategorized.refreshKey >= 0 && typeof rootModel !== "undefined" && rootModel && modelData) ? rootModel.modelForRow(modelData.modelIndex) : null
                    width: overviewFlow.cardWidth
                    onExpandRequested: {
                        appsCategorized.expandedCategoryModel = categoryModel;
                        appsCategorized.expandedCategoryTitle = modelData.name || "";
                    }
                }
            }
        }
    }

    // Expanded state: Full view of a selected category
    ColumnLayout {
        id: expandedView
        anchors.fill: parent
        visible: appsCategorized.isExpanded
        spacing: 8
        anchors.margins: 6

        // Expanded Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Back button (← Biblioteca)
            CachyButton {
                pillStyle: true
                iconName: "go-previous"
                text: i18n("Biblioteca")
                onClicked: {
                    appsCategorized.expandedCategoryModel = null;
                    appsCategorized.expandedCategoryTitle = "";
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: appsCategorized.expandedCategoryTitle
                font.pixelSize: 15
                font.weight: Font.Bold
                color: CachyPalette.text
                elide: Text.ElideRight
            }

            Text {
                text: (appsCategorized.expandedCategoryModel ? appsCategorized.expandedCategoryModel.count : 0) + " " + i18n("apps")
                font.pixelSize: 11
                color: CachyPalette.textMuted
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: CachyPalette.hardDividerColor
        }

        // Full grid of apps in the expanded category
        GridView {
            id: expandedGrid
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            cellWidth: (typeof root !== "undefined" && root && root.cellSizeWidth) ? root.cellSizeWidth : 64
            cellHeight: (typeof root !== "undefined" && root && root.cellSizeHeight) ? root.cellSizeHeight : 72
            model: appsCategorized.expandedCategoryModel

            delegate: AppGridViewDelegate {
                triggerModel: expandedGrid.model
            }
        }
    }

    function reset() {
        expandedCategoryModel = null;
        expandedCategoryTitle = "";
    }
}
