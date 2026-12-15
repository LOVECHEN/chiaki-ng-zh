import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

// 居中的模态提示对话框基类：一段文本 + 一行按钮（子类用 buttons: [ ... ] 声明按钮）
Dialog {
    id: dialog
    property alias text: label.text
    property Item restoreFocusItem
    // 接受/拒绝回调已接管焦点（例如打开了新对话框）时置 true，onClosed 据此跳过恢复焦点；每次打开时复位
    property bool chained: false
    // 手柄 Pyramid（Key_Yes）是否直接关闭对话框
    property bool yesKeyCloses: false
    property alias buttons: buttonRow.data

    parent: Overlay.overlay
    x: Math.round((root.width - width) / 2)
    y: Math.round((root.height - height) / 2)
    modal: true
    Material.roundedScale: Material.MediumScale
    onAboutToShow: chained = false
    onOpened: label.forceActiveFocus(Qt.TabFocusReason)

    function restoreFocus() {
        if (restoreFocusItem)
            restoreFocusItem.forceActiveFocus(Qt.TabFocusReason);
        label.focus = false;
    }

    Component.onCompleted: {
        header.horizontalAlignment = Text.AlignHCenter;
        // Qt 6.6: Workaround dialog background becoming immediately transparent during close animation
        header.background = null;
    }

    ColumnLayout {
        spacing: 20

        Label {
            id: label
            Keys.onEscapePressed: dialog.reject()
            Keys.onReturnPressed: dialog.accept()
            Keys.onYesPressed: (event) => {
                if (dialog.yesKeyCloses)
                    dialog.close();
                else
                    event.accepted = false;
            }
        }

        RowLayout {
            id: buttonRow
            Layout.alignment: Qt.AlignCenter
            spacing: 20
        }
    }
}
