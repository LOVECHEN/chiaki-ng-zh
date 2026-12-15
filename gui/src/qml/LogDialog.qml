import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// 进度日志对话框（注册主机 / PSN Token / Steam 快捷方式共用）；title 由调用方 qsTr() 后传入
Dialog {
    id: logDialog
    property bool finished: false

    parent: Overlay.overlay
    x: Math.round((root.width - width) / 2)
    y: Math.round((root.height - height) / 2)
    modal: true
    closePolicy: Popup.NoAutoClose
    standardButtons: Dialog.Cancel
    Material.roundedScale: Material.MediumScale
    onOpened: logArea.forceActiveFocus(Qt.TabFocusReason)

    // 清空上次内容并恢复为“取消”按钮后打开
    function start() {
        logArea.text = "";
        finished = false;
        standardButtons = Dialog.Cancel;
        open();
    }

    function append(msg) {
        logArea.text += msg + "\n";
    }

    function finish() {
        finished = true;
        standardButtons = Dialog.Close;
    }

    Flickable {
        id: logFlick
        implicitWidth: 600
        implicitHeight: 400
        clip: true
        contentWidth: logArea.contentWidth
        contentHeight: logArea.contentHeight
        flickableDirection: Flickable.AutoFlickIfNeeded
        ScrollBar.vertical: ScrollBar {
            id: logScrollbar
            policy: ScrollBar.AlwaysOn
            visible: logFlick.contentHeight > logFlick.implicitHeight
        }

        Label {
            id: logArea
            width: logFlick.width
            wrapMode: Text.Wrap
            Keys.onReturnPressed: if (logDialog.finished) logDialog.close()
            Keys.onEscapePressed: logDialog.close()
            Keys.onPressed: (event) => {
                switch (event.key) {
                case Qt.Key_Up:
                    if (logScrollbar.position > 0.001)
                        logFlick.flick(0, 500);
                    event.accepted = true;
                    break;
                case Qt.Key_Down:
                    if (logScrollbar.position < 1.0 - logScrollbar.size - 0.001)
                        logFlick.flick(0, -500);
                    event.accepted = true;
                    break;
                }
            }
        }
    }
}
