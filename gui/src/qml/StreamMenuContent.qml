import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

// 串流菜单内容：StreamView 的内嵌菜单与 StreamMenuWindow 独立窗口共用
FocusScope {
    id: menuContent

    // true：底部渐变背景（内嵌菜单）；false：纯色背景（独立窗口）
    property bool gradientBackground: true
    readonly property Item initialFocusItem: closeButton

    signal closeRequested()
    signal displaySettingsRequested()
    signal placeboSettingsRequested()
    signal mainViewRequested()

    Keys.onMenuPressed: menuContent.closeRequested()
    Keys.onEscapePressed: menuContent.closeRequested()

    Canvas {
        anchors.fill: parent
        visible: menuContent.gradientBackground
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            let ctx = getContext("2d");
            let gradient = ctx.createLinearGradient(0, 0, 0, height);
            gradient.addColorStop(0.0, Qt.rgba(0.0, 0.0, 0.0, 0.0));
            gradient.addColorStop(0.7, Qt.rgba(0.5, 0.5, 0.5, 0.7));
            gradient.addColorStop(1.0, Qt.rgba(0.5, 0.5, 0.5, 0.9));
            ctx.fillStyle = gradient;
            ctx.fillRect(0, 0, width, height);
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: !menuContent.gradientBackground
        color: "#2b2b2b"
    }

    // 画质预设互斥：点击已选中的预设不会把它取消勾选
    ButtonGroup {
        id: presetGroup
        exclusive: true
    }

    RowLayout {
        anchors {
            left: parent.left
            bottom: parent.bottom
            leftMargin: 30
            bottomMargin: 40
        }
        spacing: 0

        ToolButton {
            id: closeButton
            Layout.rightMargin: 20
            text: "×"
            padding: 10
            font.pixelSize: 50
            down: activeFocus
            activeFocusOnTab: true
            focus: true
            onClicked: {
                if (Chiaki.session)
                    Chiaki.window.close();
                else
                    menuContent.mainViewRequested();
            }
            KeyNavigation.right: volumeSlider
            Keys.onReturnPressed: clicked()
        }

        ToolSeparator {
            Layout.leftMargin: -10
            Layout.rightMargin: 10
        }

        Slider {
            id: volumeSlider
            Layout.rightMargin: 20
            orientation: Qt.Vertical
            from: 0
            to: 128
            Layout.preferredHeight: 100
            padding: 10
            stepSize: 1
            value: Chiaki.settings.audioVolume
            onMoved: Chiaki.settings.audioVolume = value
            KeyNavigation.left: closeButton
            KeyNavigation.right: muteButton

            Label {
                anchors {
                    top: parent.bottom
                    horizontalCenter: parent.horizontalCenter
                    leftMargin: 10
                }
                text: qsTr("%1% Volume").arg(((parent.value / 128.0) * 100).toFixed(0))
            }
        }

        ToolSeparator {
            Layout.leftMargin: -10
            Layout.rightMargin: -10
        }

        ToolButton {
            id: muteButton
            Layout.rightMargin: 20
            text: qsTr("Mic")
            padding: 10
            checkable: true
            enabled: Chiaki.session && Chiaki.session.connected
            checked: Chiaki.session && !Chiaki.session.muted
            onToggled: Chiaki.session.muted = !Chiaki.session.muted
            KeyNavigation.left: volumeSlider
            KeyNavigation.right: zoomButton
            Keys.onReturnPressed: toggled()
        }

        ToolButton {
            id: zoomButton
            text: qsTr("Zoom")
            padding: 10
            checkable: true
            checked: Chiaki.window.videoMode == ChiakiWindow.VideoMode.Zoom
            onToggled: Chiaki.window.videoMode = Chiaki.window.videoMode == ChiakiWindow.VideoMode.Zoom ? ChiakiWindow.VideoMode.Normal : ChiakiWindow.VideoMode.Zoom
            KeyNavigation.left: muteButton
            KeyNavigation.right: Chiaki.window.videoMode == ChiakiWindow.VideoMode.Zoom ? zoomFactor : stretchButton
            Keys.onReturnPressed: toggled()
        }

        Slider {
            id: zoomFactor
            orientation: Qt.Vertical
            from: -1
            to: 4
            Layout.preferredHeight: 100
            stepSize: 0.01
            visible: Chiaki.window.videoMode == ChiakiWindow.VideoMode.Zoom
            value: Chiaki.window.ZoomFactor
            onMoved: {
                Chiaki.window.ZoomFactor = value
                Chiaki.settings.sZoomFactor = value
            }
            // 纵向 Slider 只处理上下键，左右键需显式导航，否则进入后无法离开
            KeyNavigation.left: zoomButton
            KeyNavigation.right: stretchButton

            Label {
                anchors {
                    top: parent.bottom
                    horizontalCenter: parent.horizontalCenter
                    leftMargin: 10
                }
                text: {
                    if (parent.value === -1)
                        return qsTr("No Black Bars");
                    if (parent.value >= 0)
                        return qsTr("%1 x").arg((parent.value + 1).toFixed(2));
                    return qsTr("%1 x").arg(parent.value.toFixed(2));
                }
            }
        }

        ToolSeparator {
            Layout.leftMargin: -10
            Layout.rightMargin: -10
        }

        ToolButton {
            id: stretchButton
            Layout.rightMargin: 50
            text: qsTr("Stretch")
            padding: 10
            checkable: true
            checked: Chiaki.window.videoMode == ChiakiWindow.VideoMode.Stretch
            onToggled: Chiaki.window.videoMode = Chiaki.window.videoMode == ChiakiWindow.VideoMode.Stretch ? ChiakiWindow.VideoMode.Normal : ChiakiWindow.VideoMode.Stretch
            KeyNavigation.left: Chiaki.window.videoMode == ChiakiWindow.VideoMode.Zoom ? zoomFactor : zoomButton
            KeyNavigation.right: defaultButton
            Keys.onReturnPressed: toggled()
        }

        ToolButton {
            id: defaultButton
            text: qsTr("Default")
            padding: 10
            checkable: true
            ButtonGroup.group: presetGroup
            checked: Chiaki.window.videoPreset == ChiakiWindow.VideoPreset.Default
            onToggled: {
                Chiaki.window.videoPreset = ChiakiWindow.VideoPreset.Default
                Chiaki.settings.videoPreset = ChiakiWindow.VideoPreset.Default
            }
            KeyNavigation.left: stretchButton
            KeyNavigation.right: highQualityButton
            Keys.onReturnPressed: toggled()
        }

        ToolSeparator {
            Layout.leftMargin: -10
            Layout.rightMargin: -10
        }

        ToolButton {
            id: highQualityButton
            text: qsTr("High Quality")
            padding: 10
            checkable: true
            ButtonGroup.group: presetGroup
            checked: Chiaki.window.videoPreset == ChiakiWindow.VideoPreset.HighQuality
            onToggled: {
                Chiaki.window.videoPreset = ChiakiWindow.VideoPreset.HighQuality
                Chiaki.settings.videoPreset = ChiakiWindow.VideoPreset.HighQuality
            }
            KeyNavigation.left: defaultButton
            KeyNavigation.right: highQualitySpatialButton
            Keys.onReturnPressed: toggled()
        }

        ToolButton {
            id: highQualitySpatialButton
            text: qsTr("HQ + Spatial")
            padding: 10
            checkable: true
            ButtonGroup.group: presetGroup
            checked: Chiaki.window.videoPreset == ChiakiWindow.VideoPreset.HighQualitySpatial
            onToggled: {
                Chiaki.window.videoPreset = ChiakiWindow.VideoPreset.HighQualitySpatial
                Chiaki.settings.videoPreset = ChiakiWindow.VideoPreset.HighQualitySpatial
            }
            KeyNavigation.left: highQualityButton
            KeyNavigation.right: highQualityAdvancedSpatialButton
            Keys.onReturnPressed: toggled()
        }

        ToolButton {
            id: highQualityAdvancedSpatialButton
            text: qsTr("HQ + Adv Spatial")
            padding: 10
            checkable: true
            ButtonGroup.group: presetGroup
            checked: Chiaki.window.videoPreset == ChiakiWindow.VideoPreset.HighQualityAdvancedSpatial
            onToggled: {
                Chiaki.window.videoPreset = ChiakiWindow.VideoPreset.HighQualityAdvancedSpatial
                Chiaki.settings.videoPreset = ChiakiWindow.VideoPreset.HighQualityAdvancedSpatial
            }
            KeyNavigation.left: highQualitySpatialButton
            KeyNavigation.right: customButton
            Keys.onReturnPressed: toggled()
        }

        ToolSeparator {
            Layout.leftMargin: -10
            Layout.rightMargin: -10
        }

        ToolButton {
            id: customButton
            text: qsTr("Custom")
            Layout.rightMargin: 40
            padding: 10
            checkable: true
            ButtonGroup.group: presetGroup
            checked: Chiaki.window.videoPreset == ChiakiWindow.VideoPreset.Custom
            onToggled: {
                Chiaki.window.videoPreset = ChiakiWindow.VideoPreset.Custom
                Chiaki.settings.videoPreset = ChiakiWindow.VideoPreset.Custom
            }
            KeyNavigation.left: highQualityAdvancedSpatialButton
            KeyNavigation.right: displaySettingsButton
            Keys.onReturnPressed: toggled()
        }

        ToolButton {
            id: displaySettingsButton
            text: qsTr("Display")
            padding: 10
            checkable: false
            icon.source: "qrc:/icons/settings-20px.svg"
            onClicked: menuContent.displaySettingsRequested()
            KeyNavigation.left: customButton
            KeyNavigation.right: Chiaki.window.videoPreset == ChiakiWindow.VideoPreset.Custom ? placeboSettingsButton : displaySettingsButton
            Keys.onReturnPressed: clicked()
        }

        ToolButton {
            id: placeboSettingsButton
            text: qsTr("Placebo")
            icon.source: "qrc:/icons/settings-20px.svg"
            padding: 10
            checkable: false
            visible: Chiaki.window.videoPreset == ChiakiWindow.VideoPreset.Custom
            onClicked: menuContent.placeboSettingsRequested()
            KeyNavigation.left: displaySettingsButton
            Keys.onReturnPressed: clicked()
        }
    }

    Label {
        anchors {
            right: consoleNameLabel.right
            bottom: consoleNameLabel.top
            bottomMargin: 5
        }
        text: "Mbps"
        font.pixelSize: 18
        visible: Chiaki.session

        Label {
            anchors {
                right: parent.left
                baseline: parent.baseline
                rightMargin: 5
            }
            text: visible && Chiaki.session ? Chiaki.session.measuredBitrate.toFixed(1) : ""
            color: Material.accent
            font.bold: true
            font.pixelSize: 28
        }
    }

    Label {
        id: consoleNameLabel
        anchors {
            right: parent.right
            verticalCenter: parent.verticalCenter
            rightMargin: 30
        }
        text: {
            if (!Chiaki.session)
                return "";
            const host = Chiaki.settings.streamerMode ? qsTr("hidden") : Chiaki.session.host;
            if (Chiaki.session.connected)
                return qsTr("Connected to <b>%1</b>").arg(host);
            return qsTr("Connecting to <b>%1</b>").arg(host);
        }

        RowLayout {
            anchors {
                right: parent.right
                top: parent.bottom
                topMargin: 12
            }

            Label {
                text: qsTr("packet loss")
                font.pixelSize: 15
                opacity: parent.visible && Chiaki.session ? 1.0 : 0.0
                visible: opacity

                Behavior on opacity { NumberAnimation { duration: 250 } }

                Label {
                    anchors {
                        right: parent.left
                        baseline: parent.baseline
                        rightMargin: 5
                    }
                    text: visible ? "%1<font size=\"1\">%</font>".arg((((Chiaki.session && isFinite(Chiaki.session.averagePacketLoss)) ? Chiaki.session.averagePacketLoss : 0) * 100).toFixed(1)) : ""
                    color: "#ef9a9a" // Material.Red
                    font.bold: true
                    font.pixelSize: 18
                }
            }

            Label {
                Layout.leftMargin: droppedFramesLabel.width + 6
                text: qsTr("dropped frames")
                font.pixelSize: 15
                opacity: parent.visible && Chiaki.window.droppedFrames ? 1.0 : 0.0
                visible: opacity

                Behavior on opacity { NumberAnimation { duration: 250 } }

                Label {
                    id: droppedFramesLabel
                    anchors {
                        right: parent.left
                        baseline: parent.baseline
                        rightMargin: 5
                    }
                    text: visible ? Chiaki.window.droppedFrames : ""
                    color: "#ef9a9a" // Material.Red
                    font.bold: true
                    font.pixelSize: 18
                }
            }
        }
    }
}
