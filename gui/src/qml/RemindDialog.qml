import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

MessageDialogBase {
    id: dialog
    property var remotePlay
    property var callback
    yesKeyCloses: true

    onAccepted: {
        chained = true;
        restoreFocus();
        if (callback)
            callback();
    }
    onRejected: {
        if (dialog.remotePlay)
            Chiaki.settings.remotePlayAsk = false;
        else
            Chiaki.settings.addSteamShortcutAsk = false;
    }
    onClosed: {
        if (chained) {
            chained = false;
            return;
        }
        restoreFocus();
        // Steam 快捷方式提醒关闭后，串联询问是否连接 PSN
        if (!remotePlay)
            root.askRemotePlayIfNeeded();
    }

    buttons: [
        HintButton {
            text: qsTr("Yes")
            Material.background: Material.accent
            hintSource: root.controllerButton("cross")
            onClicked: dialog.accept()
        },
        HintButton {
            text: qsTr("No")
            Material.background: Material.accent
            hintSource: root.controllerButton("moon")
            onClicked: dialog.reject()
        },
        HintButton {
            text: qsTr("Remind Me Later")
            Material.background: Material.accent
            hintSource: root.controllerButton("pyramid")
            onClicked: dialog.close()
        }
    ]
}
