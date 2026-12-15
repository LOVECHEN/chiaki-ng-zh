import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

MessageDialogBase {
    id: dialog
    property var callback
    property var rejectCallback

    onAccepted: {
        chained = true;
        restoreFocus();
        if (callback)
            callback();
    }
    onRejected: {
        if (rejectCallback) {
            chained = true;
            restoreFocus();
            rejectCallback();
        }
    }
    onClosed: {
        if (!chained)
            restoreFocus();
        chained = false;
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
        }
    ]
}
