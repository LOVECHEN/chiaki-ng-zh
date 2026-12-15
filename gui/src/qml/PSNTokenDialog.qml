import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking


DialogView {
    id: dialog
    property bool expired: false
    title: {
        if(expired)
            qsTr("Credentials Expired: Refresh PSN Remote Connection")
        else
            qsTr("Setup Automatic PSN Remote Connection")
    }
    buttonText: qsTr("Setup")
    buttonEnabled: urlForm.redirectUrl
    buttonVisible: false
    onAccepted: startAuth(urlForm.redirectUrl)
    StackView.onActivated: {
        Chiaki.settings.remotePlayAsk = true;
        authView.visible = true;
        authView.forceActiveFocus(Qt.TabFocusReason);
        if(Qt.platform.os == "linux" || Qt.platform.os == "osx")
            authView.useExternalBrowser();
    }
    function close() {
        if(authView.web)
            authView.closeAndClearCache(Chiaki.settings.remotePlayAsk);
        else
            root.closeDialog();
    }

    // 外部浏览器与内置浏览器两条授权路径共用同一个回调
    function startAuth(redirectUrl) {
        logDialog.start();
        Chiaki.initPsnAuth(redirectUrl, function(msg, ok, done) {
            if(ok)
                Chiaki.settings.remotePlayAsk = false;
            logDialog.append(msg);
            if(done)
                logDialog.finish();
        });
    }

    Item {
        PsnWebAuthView {
            id: authView
            anchors.fill: parent
            visible: false
            allowLocalRemoteUrls: true
            onRedirectReceived: (redirectUrl) => dialog.startAuth(redirectUrl)
            onExternalBrowserRequested: {
                urlForm.visible = true;
                dialog.buttonVisible = true;
                urlForm.psnurl = Chiaki.openPsnLink();
                if(urlForm.psnurl)
                    urlForm.copyPsnUrl();
                urlForm.focusPaste();
            }
        }

        PsnExternalUrlForm {
            id: urlForm
            visible: false
            anchors {
                top: parent.top
                horizontalCenter: parent.horizontalCenter
                topMargin: 50
            }
        }

        Item {
            LogDialog {
                id: logDialog
                title: qsTr("Create PSN Automatic Remote Connection Token")
                onClosed: root.showMainView();
            }
        }
    }
}
