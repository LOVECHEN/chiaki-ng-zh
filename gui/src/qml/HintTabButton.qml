import QtQuick
import QtQuick.Controls

// 设置页标签按钮：相邻标签为当前页时显示 L1/R1 手柄切换提示；text 由调用方 qsTr() 后传入
TabButton {
    id: tab
    readonly property int currentTabIndex: tab.TabBar.tabBar ? tab.TabBar.tabBar.currentIndex : -1
    focusPolicy: Qt.NoFocus

    // 当前页在本标签左侧：本标签是“下一页”，显示 R1
    Image {
        anchors {
            right: tab.left
            verticalCenter: parent.verticalCenter
            rightMargin: -15
        }
        width: 28
        height: 28
        sourceSize: Qt.size(width, height)
        source: "qrc:/icons/r1.svg"
        visible: tab.currentTabIndex >= 0 && tab.currentTabIndex === tab.TabBar.index - 1
    }

    // 当前页在本标签右侧：本标签是“上一页”，显示 L1
    Image {
        anchors {
            left: tab.right
            verticalCenter: parent.verticalCenter
            leftMargin: -15
        }
        width: 28
        height: 28
        sourceSize: Qt.size(width, height)
        source: "qrc:/icons/l1.svg"
        visible: tab.currentTabIndex >= 0 && tab.currentTabIndex === tab.TabBar.index + 1
    }
}
