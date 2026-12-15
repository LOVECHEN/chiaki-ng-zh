import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

import "controls" as C

// PSN 网页授权视图：工具栏（重新加载 / 外部浏览器 / 进度）+ 内嵌 WebEngineView + 可选错误面板。
// PSNLoginDialog 与 PSNTokenDialog 共用。
Item {
    id: authView

    property bool allowLocalRemoteUrls: false
    // 为 true 时，缓存清理完成后关闭对话框而不是重新加载页面
    property bool closing: false
    readonly property Item web: webView.web

    // 网页跳转到 PSN 回调地址时发出（导航已被拦截）
    signal redirectReceived(var redirectUrl)
    // 用户选择外部浏览器（或 WebEngine 不可用）时发出，视图已自行隐藏
    signal externalBrowserRequested()

    function reload() {
        reloadTimer.start();
    }

    function useExternalBrowser() {
        authView.visible = false;
        toolbar.visible = false;
        nativeErrorGrid.visible = false;
        webView.visible = false;
        authView.externalBrowserRequested();
    }

    // 关闭对话框前清理缓存（clearCookies 为 true 时同时清 cookies），清理完成后关闭
    function closeAndClearCache(clearCookies) {
        authView.closing = true;
        if (clearCookies)
            reloadTimer.start();
        else
            cacheClearTimer.start();
    }

    function showError(text) {
        webView.visible = false;
        nativeErrorLabel.text = text;
        nativeErrorLabel.visible = true;
        nativeErrorGrid.visible = true;
    }

    Keys.onPressed: (event) => {
        if (event.modifiers)
            return;
        switch (event.key) {
        case Qt.Key_PageUp:
            reloadButton.clicked();
            event.accepted = true;
            break;
        case Qt.Key_PageDown:
            extBrowserButton.clicked();
            event.accepted = true;
            break;
        }
    }

    ToolBar {
        id: toolbar
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
        height: 80

        RowLayout {
            anchors {
                fill: parent
                leftMargin: 10
                rightMargin: 10
            }

            HintButton {
                id: reloadButton
                Layout.fillHeight: true
                Layout.preferredWidth: 350
                text: qsTr("reload + clear cookies")
                hintSource: "qrc:/icons/l1.svg"
                leftPadding: undefined
                onClicked: authView.reload()
                focusPolicy: Qt.NoFocus
            }

            ProgressBar {
                id: browserProgresss
                Layout.fillHeight: true
                Layout.preferredWidth: 300
                from: 0
                to: 100
                value: webView.web ? webView.web.loadProgress : 0
                Material.roundedScale: Material.SmallScale
                focusPolicy: Qt.NoFocus
            }

            HintButton {
                id: extBrowserButton
                Layout.fillHeight: true
                Layout.preferredWidth: 300
                hintSource: "qrc:/icons/r1.svg"
                leftPadding: undefined
                focusPolicy: Qt.NoFocus
                text: qsTr("Use external browser")
                onClicked: authView.useExternalBrowser()
            }
        }
    }

    Timer {
        id: reloadTimer
        interval: 0
        running: false
        onTriggered: {
            Chiaki.clearCookies(webView.web.profile);
            webView.web.profile.clearHttpCache();
        }
    }

    Timer {
        id: cacheClearTimer
        interval: 0
        running: false
        onTriggered: {
            webView.web.profile.clearHttpCache();
        }
    }

    GridLayout {
        id: nativeErrorGrid
        visible: false
        anchors {
            top: toolbar.bottom
            left: parent.left
            right: parent.right
            topMargin: 50
        }
        columns: 2
        rowSpacing: 10
        columnSpacing: 20

        Label {
            id: nativeErrorHeader
            text: qsTr("Retrieving PSN account ID failed with error: ")
            Layout.fillHeight: true
            Layout.preferredWidth: 400
            Layout.leftMargin: 20
        }

        Label {
            id: nativeErrorLabel
            Layout.fillHeight: true
            Layout.preferredWidth: 400
            Layout.leftMargin: 20
        }

        Label {
            text: qsTr("Retry process")
            Layout.fillHeight: true
            Layout.preferredWidth: 300
            Layout.leftMargin: 20
        }

        C.Button {
            firstInFocusChain: true
            lastInFocusChain: true
            text: qsTr("Retry")
            onClicked: {
                nativeErrorGrid.visible = false;
                nativeErrorLabel.text = "";
                nativeErrorLabel.visible = false;
                webView.visible = true;
                webView.web.url = Chiaki.psnLoginUrl();
            }
            Layout.preferredWidth: 200
            Layout.fillHeight: true
            Layout.leftMargin: 20
        }
    }

    Item {
        id: webView
        property Item web: null
        anchors {
            top: toolbar.bottom
            bottom: parent.bottom
            left: parent.left
            right: parent.right
            leftMargin: 10
            rightMargin: 10
        }
        Component.onCompleted: {
            try {
                web = Qt.createQmlObject("
                import QtWebEngine
                import org.streetpea.chiaking
                WebEngineView {
                    profile {
                        offTheRecord: false
                        storageName: 'psn-token'
                        onClearHttpCacheCompleted: {
                            if(authView.closing)
                                root.closeDialog();
                            else
                                webView.web.reload();
                        }
                    }
                    settings {
                        // Load larger touch icons
                        touchIconsEnabled: true
                    }

                    onContextMenuRequested: (request) => request.accepted = true;
                    onNavigationRequested: (request) => {
                        if (Chiaki.checkPsnRedirectURL(request.url)) {
                            authView.redirectReceived(request.url);
                            request.reject();
                        }
                        else
                            request.accept();
                    }
                    onCertificateError: console.error(error.description);
                }", webView, "webView");
                if (authView.allowLocalRemoteUrls)
                    web.settings.localContentCanAccessRemoteUrls = true;
                Chiaki.setWebEngineHints(web.profile);
                web.url = Chiaki.psnLoginUrl();
                web.anchors.fill = webView;
            } catch (error) {
                console.error('Create webengine view failed with error:' + error);
                authView.useExternalBrowser();
            }
        }
    }
}
