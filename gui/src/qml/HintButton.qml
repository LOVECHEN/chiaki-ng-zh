import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// 左侧（或右侧）带 28px 手柄按键提示图标的扁平按钮；text 由调用方 qsTr() 后传入
Button {
    id: button
    // 提示图标，例如 "qrc:/icons/l1.svg" 或 root.controllerButton("cross")
    property string hintSource: ""
    property bool hintOnRight: false
    property bool hintVisible: true
    readonly property bool hintShown: hintVisible && hintSource !== ""

    flat: true
    Material.roundedScale: Material.SmallScale
    leftPadding: hintShown && !hintOnRight ? 50 : undefined

    Image {
        anchors {
            verticalCenter: parent.verticalCenter
            left: button.hintOnRight ? undefined : parent.left
            right: button.hintOnRight ? parent.right : undefined
            leftMargin: 12
        }
        width: 28
        height: 28
        sourceSize: Qt.size(width, height)
        source: button.hintSource
        visible: button.hintShown
    }
}
