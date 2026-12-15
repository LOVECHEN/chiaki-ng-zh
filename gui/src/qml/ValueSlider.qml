import QtQuick
import QtQuick.Controls

import "controls" as C

// 设置页滑块：右侧显示数值文本；valueText 由调用方提供（含 qsTr 的格式在调用方文件中翻译）
C.Slider {
    id: slider
    property string valueText: value

    Label {
        anchors {
            left: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: 10
        }
        text: slider.valueText
    }
}
