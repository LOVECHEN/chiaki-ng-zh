import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

// 串流中的设置浮层：内嵌（Rectangle+Loader）与独立窗口（Window+Loader）两种容器。
// 两个 Loader 都按需激活，首次 show() 前不会创建对话框实例。
Item {
    id: overlay

    property Component dialogComponent
    // 内嵌浮层高度
    property int inlineHeight: 600
    // 是否使用独立窗口（由 Main 绑定 useSeparateStreamSettingsWindows）
    property bool separate: false
    // 独立窗口高度，调用方可覆盖
    property int separateWindowHeight: Math.min(Math.round(overlay.height), inlineHeight)

    readonly property bool shown: inlineRect.opacity > 0
    readonly property Item separateItem: separateLoader.item
    readonly property Item dialogItem: separate ? separateLoader.item : inlineLoader.item
    readonly property Loader activeLoader: separate ? separateLoader : inlineLoader

    signal closeRequested()

    anchors.fill: parent

    // 激活当前模式对应的 Loader（同步加载），返回是否就绪
    function ensureLoaded() {
        const loader = activeLoader;
        loader.active = true;
        return loader.status === Loader.Ready;
    }

    // 显示浮层、抓取输入并恢复上次焦点；调用前需 ensureLoaded() 返回 true
    function show() {
        if (separate)
            updateWindowPosition();
        inlineRect.opacity = 0.8;
        root.grabInput(activeLoader);
        const item = dialogItem;
        if (!item)
            return;
        if (!item.restoreFocusItem) {
            let next = item.mainItem ? item.mainItem.nextItemInFocusChain() : null;
            if (next)
                next.forceActiveFocus(Qt.TabFocusReason);
        } else {
            item.restoreFocusItem.forceActiveFocus(Qt.TabFocusReason);
            item.restoreFocusItem = null;
        }
    }

    // 隐藏浮层并记录当前焦点，供下次 show() 恢复；releaseInput 由调用方负责
    function hide() {
        const item = dialogItem;
        if (item) {
            const w = separate ? separateWindow : overlay.Window.window;
            item.restoreFocusItem = w ? w.activeFocusItem : null;
        }
        inlineRect.opacity = 0.0;
    }

    // 独立窗口跟随主窗口位置（mapToGlobal 不会自动触发绑定更新）
    function updateWindowPosition() {
        const p = overlay.mapToGlobal(0, 0);
        separateWindow.x = Math.round(p.x);
        separateWindow.y = Math.round(p.y);
    }

    Connections {
        target: overlay.Window.window
        enabled: separateWindow.visible
        function onXChanged() { overlay.updateWindowPosition(); }
        function onYChanged() { overlay.updateWindowPosition(); }
    }

    Rectangle {
        id: inlineRect
        opacity: 0.0
        visible: opacity && !overlay.separate
        height: overlay.inlineHeight
        width: 1200
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        color: Material.background

        Loader {
            id: inlineLoader
            anchors.fill: parent
            active: false
            sourceComponent: overlay.dialogComponent
        }
    }

    Window {
        id: separateWindow
        visible: overlay.separate && overlay.shown
        transientParent: Chiaki.window
        flags: Qt.Dialog | Qt.FramelessWindowHint
        color: Material.background
        modality: Qt.NonModal
        width: Math.round(overlay.width)
        height: overlay.separateWindowHeight
        onVisibleChanged: {
            if (visible) {
                overlay.updateWindowPosition();
                requestActivate();
            }
        }

        Shortcut {
            sequence: "Ctrl+O"
            onActivated: overlay.closeRequested()
        }

        Shortcut {
            sequence: StandardKey.Cancel
            onActivated: overlay.closeRequested()
        }

        Loader {
            id: separateLoader
            anchors.fill: parent
            active: false
            sourceComponent: overlay.dialogComponent
        }
    }
}
