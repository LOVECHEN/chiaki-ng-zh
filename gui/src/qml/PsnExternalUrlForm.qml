import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

import "controls" as C

// 外部浏览器授权表单：复制 PSN 登录地址、粘贴回调地址。PSNLoginDialog 与 PSNTokenDialog 共用。
GridLayout {
    id: form

    property string psnurl: ""
    readonly property string redirectUrl: url.text.trim()
    // 可选的错误行（标题由调用方 qsTr() 后传入）
    property string errorHeaderText: ""
    property string errorText: ""
    property bool errorVisible: false

    function copyPsnUrl() {
        openurl.selectAll();
        openurl.copy();
    }

    function focusPaste() {
        pasteUrl.forceActiveFocus(Qt.TabFocusReason);
    }

    columns: 2
    rowSpacing: 10
    columnSpacing: 20

    Label {
        visible: form.errorVisible
        text: form.errorHeaderText
    }

    Label {
        visible: form.errorVisible
        text: form.errorText
    }

    Label {
        text: qsTr("Open Web Browser with copied URL")
        visible: form.psnurl
    }

    TextField {
        id: openurl
        text: form.psnurl
        echoMode: Chiaki.settings.streamerMode ? TextInput.Password : TextInput.Normal
        visible: false
        Layout.preferredWidth: 400
    }

    C.Button {
        id: copyUrl
        text: qsTr("Click to Re-Copy URL")
        onClicked: form.copyPsnUrl()
        KeyNavigation.priority: KeyNavigation.BeforeItem
        KeyNavigation.up: copyUrl
        KeyNavigation.down: url
        visible: form.psnurl
    }

    Label {
        text: qsTr("Redirect URL from Web Browser")
    }

    TextField {
        id: url
        echoMode: Chiaki.settings.streamerMode ? TextInput.Password : TextInput.Normal
        Layout.preferredWidth: 400
        KeyNavigation.priority: readOnly ? KeyNavigation.BeforeItem : KeyNavigation.AfterItem
        KeyNavigation.up: form.psnurl ? copyUrl : url
        KeyNavigation.down: url
        KeyNavigation.right: pasteUrl

        C.Button {
            id: pasteUrl
            text: qsTr("Click to Paste URL")
            anchors {
                left: parent.right
                verticalCenter: parent.verticalCenter
                leftMargin: 10
            }
            onClicked: url.paste()
            KeyNavigation.priority: KeyNavigation.BeforeItem
            KeyNavigation.left: url
            KeyNavigation.up: form.psnurl ? copyUrl : pasteUrl
            KeyNavigation.down: pasteUrl
            lastInFocusChain: true
        }
    }
}
