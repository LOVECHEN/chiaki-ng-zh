import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

// “断开会话，是否让主机进入休眠”表单；Popup 与独立 Window 两种容器共用
ColumnLayout {
    id: form
    readonly property Item initialFocusItem: sleepButton

    signal sleepChosen()
    signal noChosen()
    signal dismissed()

    Label {
        Layout.alignment: Qt.AlignCenter
        text: qsTr("Disconnect Session")
        font.bold: true
        font.pixelSize: 24
    }

    Label {
        Layout.topMargin: 10
        Layout.alignment: Qt.AlignCenter
        text: qsTr("Do you want the Console to go into sleep mode?")
        font.pixelSize: 20
    }

    RowLayout {
        Layout.topMargin: 30
        Layout.alignment: Qt.AlignCenter
        spacing: 30

        Button {
            id: sleepButton
            Layout.preferredWidth: 200
            Layout.minimumHeight: 80
            Layout.maximumHeight: 80
            text: qsTr("Sleep")
            font.pixelSize: 24
            Material.roundedScale: Material.SmallScale
            Material.background: activeFocus ? parent.Material.accent : undefined
            KeyNavigation.right: noButton
            Keys.onReturnPressed: clicked()
            Keys.onEscapePressed: form.dismissed()
            onClicked: form.sleepChosen()
        }

        Button {
            id: noButton
            Layout.preferredWidth: 200
            Layout.minimumHeight: 80
            Layout.maximumHeight: 80
            text: qsTr("No")
            font.pixelSize: 24
            Material.roundedScale: Material.SmallScale
            Material.background: activeFocus ? parent.Material.accent : undefined
            KeyNavigation.left: sleepButton
            Keys.onReturnPressed: clicked()
            Keys.onEscapePressed: form.dismissed()
            onClicked: form.noChosen()
        }
    }
}
