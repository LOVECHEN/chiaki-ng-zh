import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

import "controls" as C

DialogView {
    id: dialog
    property var callback: null
    property bool login
    property bool submitting: false
    title: qsTr("PSN Login")
    buttonVisible: false
    buttonText: qsTr("Get Account ID")
    buttonEnabled: !submitting && urlForm.redirectUrl
    onAccepted: {
        submitting = true;
        Chiaki.handlePsnLoginRedirect(urlForm.redirectUrl);
    }
    StackView.onActivated: {
        if(login)
        {
            authView.visible = true;
            authView.forceActiveFocus(Qt.TabFocusReason);
            if(Qt.platform.os == "linux" || Qt.platform.os == "osx")
                authView.useExternalBrowser();
        }
        else
        {
            accountForm.visible = true
            usernameField.forceActiveFocus(Qt.TabFocusReason)
            usernameField.readOnly = false;
            Qt.inputMethod.show();
        }
    }
    function close() {
        if(authView.web)
            authView.closeAndClearCache(Chiaki.settings.remotePlayAsk);
        else
            root.closeDialog();
    }

    Item {
        PsnWebAuthView {
            id: authView
            anchors.fill: parent
            visible: false
            onRedirectReceived: (redirectUrl) => Chiaki.handlePsnLoginRedirect(redirectUrl)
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
            anchors {
                top: parent.top
                horizontalCenter: parent.horizontalCenter
                topMargin: 50
            }
            visible: false
            errorHeaderText: qsTr("Retrieving PSN account ID failed with error")
        }

        ColumnLayout {
            id: accountForm
            anchors {
                top: parent.top
                horizontalCenter: parent.horizontalCenter
                topMargin: parent.height / 10
            }
            visible: false

            Label {
                id: formLabel
                Layout.alignment: Qt.AlignCenter
                Layout.bottomMargin: 50
                text: qsTr("This requires your PSN privacy settings to allow anyone to find you in your search")
            }

            C.TextField {
                id: usernameField
                echoMode: Chiaki.settings.streamerMode ? TextInput.Password : TextInput.Normal
                Layout.preferredWidth: 400
                Layout.alignment: Qt.AlignCenter
                firstInFocusChain: true
                placeholderText: qsTr("Username")
                onAccepted: submitButton.clicked()
            }

            C.Button {
                id: submitButton
                Layout.preferredWidth: 400
                Layout.alignment: Qt.AlignCenter
                lastInFocusChain: true
                text: qsTr("Submit")
                onClicked: {
                    const username = usernameField.text.trim();
                    if (!username.length || !enabled)
                        return;
                    const request = new XMLHttpRequest();
                    request.onreadystatechange = function() {
                        if (request.readyState !== XMLHttpRequest.DONE)
                            return;
                        let response = null;
                        try {
                            response = JSON.parse(request.response);
                        } catch (e) {
                            response = null;
                        }
                        const accountId = response ? response["encoded_id"] : null;
                        if (accountId) {
                            dialog.callback(accountId);
                            dialog.close();
                        } else {
                            // 网络错误或非 JSON 响应时也要恢复按钮并提示
                            submitButton.enabled = true;
                            const error = response && response["error"] ? response["error"] : (request.statusText || request.status);
                            formLabel.text = qsTr("Error: %1!").arg(error);
                        }
                    }
                    request.open("GET", "https://psn.flipscreen.games/search.php?username=%1".arg(encodeURIComponent(username)));
                    request.send();
                    submitButton.enabled = false;
                }
            }
        }

        Connections {
            target: Chiaki

            function onPsnLoginAccountIdDone(accountId) {
                dialog.callback(accountId);
                submitting = false;
                dialog.close();
            }

            function onPsnLoginAccountIdError(error) {
                if(authView.visible)
                    authView.showError(error);
                else
                {
                    urlForm.errorText = error;
                    urlForm.errorVisible = true;
                    submitting = false;
                }
            }
        }
    }
}
