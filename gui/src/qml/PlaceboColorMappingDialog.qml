import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

import "controls" as C

DialogView {
    enum GamutMappingFunction {
        Clip,
        Perceptual,
        SoftClip,
        Relative,
        Saturation,
        Absolute,
        Desaturate,
        Darken,
        Highlight,
        Linear
    }
    enum ToneMappingFunction {
        Clip,
        Spline,
        St209440,
        St209410,
        Bt2390,
        Bt2446a,
        Reinhard,
        Mobius,
        Hable,
        Gamma,
        Linear,
        LinearLight
    }
    id: dialog
    // 页面级可见性中间量：同一行三个单元共用，减少重复绑定
    readonly property bool showToneSpline: Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.Spline
    readonly property bool showGamutPerceptual: Chiaki.settings.placeboGamutMappingFunction == PlaceboColorMappingDialog.GamutMappingFunction.Perceptual
    readonly property bool showToneSplineOrSt2094: Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.Spline || Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.St209440 || Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.St209410
    readonly property bool showToneReinhard: Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.Reinhard
    readonly property bool showToneMobiusOrGamma: Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.Mobius || Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.Gamma
    readonly property bool showToneLinear: Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.Linear || Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.LinearLight
    readonly property bool showToneBt2390: Chiaki.settings.placeboToneMappingFunction == PlaceboColorMappingDialog.ToneMappingFunction.Bt2390
    readonly property bool showGamutSoftClip: Chiaki.settings.placeboGamutMappingFunction == PlaceboColorMappingDialog.GamutMappingFunction.SoftClip
    readonly property bool showGamutRelativeAbsoluteDarken: Chiaki.settings.placeboGamutMappingFunction == PlaceboColorMappingDialog.GamutMappingFunction.Relative || Chiaki.settings.placeboGamutMappingFunction == PlaceboColorMappingDialog.GamutMappingFunction.Absolute || Chiaki.settings.placeboGamutMappingFunction == PlaceboColorMappingDialog.GamutMappingFunction.Darken
    readonly property bool showGamutPerceptualOrSoftClip: Chiaki.settings.placeboGamutMappingFunction == PlaceboColorMappingDialog.GamutMappingFunction.Perceptual || Chiaki.settings.placeboGamutMappingFunction == PlaceboColorMappingDialog.GamutMappingFunction.SoftClip
    title: qsTr("Color Mapping Settings")
    header: qsTr("* Defaults in () to right of value or marked with (Default)")
    buttonVisible: false
    Keys.onPressed: (event) => {
        if (event.modifiers)
            return;
        switch (event.key) {
        case Qt.Key_PageUp:
            bar.decrementCurrentIndex();
            event.accepted = true;
            break;
        case Qt.Key_PageDown:
            bar.incrementCurrentIndex();
            event.accepted = true;
            break;
        }
    }

    Item {
        TabBar {
            id: bar
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
                topMargin: 5
            }

            TabButton {
                text: qsTr("Gamut Mapping 1")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Gamut Mapping 2")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Tone-mapping 1")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Tone-mapping 2")
                focusPolicy: Qt.NoFocus
            }

           TabButton {
                text: qsTr("Tone-mapping 3")
                focusPolicy: Qt.NoFocus
            }
        }

        StackLayout {
            anchors {
                top: bar.bottom
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            currentIndex: bar.currentIndex
            onCurrentIndexChanged: nextItemInFocusChain().forceActiveFocus(Qt.TabFocusReason)

            Item {
                // Gamut Mapping 1
                GridLayout {
                    anchors {
                        top: parent.top
                        horizontalCenter: parent.horizontalCenter
                        topMargin: 20
                    }
                    columns: 3
                    rowSpacing: 10
                    columnSpacing: 20

                    SettingLabel {
                        text: qsTr("Gamut Mapping Function:")
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        firstInFocusChain: true
                        model: [qsTr("Clip"), qsTr("Perceptual"), qsTr("Soft Clip"), qsTr("Relative"), qsTr("Saturation"), qsTr("Absolute"), qsTr("Desaturate"), qsTr("Darken"), qsTr("Highlight"), qsTr("Linear")]
                        currentIndex: Chiaki.settings.placeboGamutMappingFunction
                        onActivated: index => Chiaki.settings.placeboGamutMappingFunction = index
                    }

                    DefaultHint {
                        text: qsTr("(Perceptual)")
                    }

                    SettingLabel {
                        text: qsTr("Perceptual Deadzone:")
                        visible: dialog.showGamutPerceptual
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboGamutMappingPerceptualDeadzone
                        onMoved: Chiaki.settings.placeboGamutMappingPerceptualDeadzone = value

                        visible: dialog.showGamutPerceptual
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.30)")
                        visible: dialog.showGamutPerceptual
                    }

                    SettingLabel {
                        text: qsTr("Perceptual Strength:")
                        visible: dialog.showGamutPerceptual
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboGamutMappingPerceptualStrength
                        onMoved: Chiaki.settings.placeboGamutMappingPerceptualStrength = value

                        visible: dialog.showGamutPerceptual
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.80)")
                        visible: dialog.showGamutPerceptual
                    }

                    SettingLabel {
                        text: qsTr("Colorimetric Gamma:")
                        visible: dialog.showGamutRelativeAbsoluteDarken
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 10.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboGamutMappingColorimetricGamma
                        onMoved: Chiaki.settings.placeboGamutMappingColorimetricGamma = value
                        visible: dialog.showGamutRelativeAbsoluteDarken
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(1.80)")
                        visible: dialog.showGamutRelativeAbsoluteDarken
                    }

                    SettingLabel {
                        text: qsTr("Soft Clip Knee:")
                        visible: dialog.showGamutPerceptualOrSoftClip
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboGamutMappingSoftClipKnee
                        onMoved: Chiaki.settings.placeboGamutMappingSoftClipKnee = value
                        visible: dialog.showGamutPerceptualOrSoftClip
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.70)")
                        visible: dialog.showGamutPerceptualOrSoftClip
                    }

                    SettingLabel {
                        text: qsTr("Soft Clip Desaturation:")
                        visible: dialog.showGamutSoftClip
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboGamutMappingSoftClipDesat
                        onMoved: Chiaki.settings.placeboGamutMappingSoftClipDesat = value
                        visible: dialog.showGamutSoftClip
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.35)")
                        visible: dialog.showGamutSoftClip
                    }
                }
            }

            Item {
                // Gamut Mapping 2
                GridLayout {
                    anchors {
                        top: parent.top
                        horizontalCenter: parent.horizontalCenter
                        topMargin: 20
                    }
                    columns: 3
                    rowSpacing: 10
                    columnSpacing: 20

                    SettingLabel {
                        text: qsTr("LUT 3D Size I:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0
                        to: 1024
                        stepSize: 1
                        value: Chiaki.settings.placeboGamutMappingLut3dSizeI
                        onMoved: Chiaki.settings.placeboGamutMappingLut3dSizeI = value
                        valueText: qsTr("%1").arg(value)
                    }

                    DefaultHint {
                        text: qsTr("(48)")
                    }

                    SettingLabel {
                        text: qsTr("LUT 3D Size C:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0
                        to: 1024
                        stepSize: 1
                        value: Chiaki.settings.placeboGamutMappingLut3dSizeC
                        onMoved: Chiaki.settings.placeboGamutMappingLut3dSizeC = value
                        valueText: qsTr("%1").arg(value)
                    }

                    DefaultHint {
                        text: qsTr("(32)")
                    }

                    SettingLabel {
                        text: qsTr("LUT 3D Size h:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0
                        to: 1024
                        stepSize: 1
                        value: Chiaki.settings.placeboGamutMappingLut3dSizeH
                        onMoved: Chiaki.settings.placeboGamutMappingLut3dSizeH = value
                        valueText: qsTr("%1").arg(value)
                    }

                    DefaultHint {
                        text: qsTr("(256)")
                    }

                    SettingLabel {
                        text: qsTr("LUT 3D Tricubic Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Enable Tricubic Interpolation for 3DLUTs")
                        checked: Chiaki.settings.placeboGamutMappingLut3dTricubicEnabled
                        onToggled: Chiaki.settings.placeboGamutMappingLut3dTricubicEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(Unchecked)")
                    }

                    SettingLabel {
                        text: qsTr("Gamut Expansion Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Enable Gamut Expansion")
                        checked: Chiaki.settings.placeboGamutMappingGamutExpansionEnabled
                        onToggled: Chiaki.settings.placeboGamutMappingGamutExpansionEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(Unchecked)")
                    }
                }
            }

            Item {
                // Tone-mapping 1
                GridLayout {
                    anchors {
                        top: parent.top
                        horizontalCenter: parent.horizontalCenter
                        topMargin: 20
                    }
                    columns: 3
                    rowSpacing: 10
                    columnSpacing: 20

                    SettingLabel {
                        text: qsTr("Tone-mapping Function:")
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        firstInFocusChain: true
                        model: [qsTr("Clip"), qsTr("Spline"), qsTr("St2094-40"), qsTr("St-2094-10"), qsTr("Bt2390"), qsTr("Bt2446a"), qsTr("Reinhard"), qsTr("Mobius"), qsTr("Hable"), qsTr("Gamma"), qsTr("Linear"), qsTr("Linear Light")]
                        currentIndex: Chiaki.settings.placeboToneMappingFunction
                        onActivated: index => Chiaki.settings.placeboToneMappingFunction = index
                    }

                    DefaultHint {
                        text: qsTr("(Spline)")
                    }

                    SettingLabel {
                        text: qsTr("Knee Adaptation:")
                        visible: dialog.showToneSplineOrSt2094
                    }

                    ValueSlider {
                        id: kneeadaptation
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingKneeAdaptation
                        onMoved: Chiaki.settings.placeboToneMappingKneeAdaptation = value
                        visible: dialog.showToneSplineOrSt2094
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.40)")
                        visible: dialog.showToneSplineOrSt2094
                    }

                    SettingLabel {
                        text: qsTr("Knee Minimum:")
                        visible: kneeadaptation.visible
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 0.50
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingKneeMinimum
                        onMoved: Chiaki.settings.placeboToneMappingKneeMinimum = value
                        visible: kneeadaptation.visible
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.10)")
                        visible: kneeadaptation.visible
                    }

                    SettingLabel {
                        text: qsTr("Knee Maximum:")
                        visible: kneeadaptation.visible
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.50
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingKneeMaximum
                        onMoved: Chiaki.settings.placeboToneMappingKneeMaximum = value
                        visible: kneeadaptation.visible
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.80)")
                        visible: kneeadaptation.visible
                    }

                    SettingLabel {
                        text: qsTr("Knee Default:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingKneeDefault
                        onMoved: Chiaki.settings.placeboToneMappingKneeDefault = value
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.40)")
                    }

                    SettingLabel {
                        text: qsTr("Knee Offset:")
                        visible: dialog.showToneBt2390
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.50
                        to: 2.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingKneeOffset
                        onMoved: Chiaki.settings.placeboToneMappingKneeOffset = value
                        visible: dialog.showToneBt2390
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(1.00)")
                        visible: dialog.showToneBt2390
                    }
                }
            }

            Item {
                // Tone-mapping 2
                GridLayout {
                    anchors {
                        top: parent.top
                        horizontalCenter: parent.horizontalCenter
                        topMargin: 20
                    }
                    columns: 3
                    rowSpacing: 10
                    columnSpacing: 100

                    SettingLabel {
                        text: qsTr("Slope Tuning:")
                        visible: dialog.showToneSpline
                    }

                    C.Slider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 10.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboToneMappingSlopeTuning
                        onMoved: Chiaki.settings.placeboToneMappingSlopeTuning = value
                        visible: dialog.showToneSpline

                        Label {
                            id: slopeTuningLabel
                            anchors {
                                left: parent.right
                                verticalCenter: parent.verticalCenter
                                leftMargin: 10
                            }
                            text: parent.value.toFixed(1)
                        }
                    }

                    DefaultHint {
                        text: qsTr("(1.5)")
                        visible: dialog.showToneSpline
                    }

                    SettingLabel {
                        text: qsTr("Slope Offset:")
                        visible: dialog.showToneSpline
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingSlopeOffset
                        onMoved: Chiaki.settings.placeboToneMappingSlopeOffset = value
                        visible: dialog.showToneSpline
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.20)")
                        visible: dialog.showToneSpline
                    }

                    SettingLabel {
                        text: qsTr("Spline Contrast:")
                        visible: dialog.showToneSpline
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.50
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingSplineContrast
                        onMoved: Chiaki.settings.placeboToneMappingSplineContrast = value
                        visible: dialog.showToneSpline
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.50)")
                        visible: dialog.showToneSpline
                    }

                    SettingLabel {
                        text: qsTr("Reinhard Contrast:")
                        visible: dialog.showToneReinhard
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingReinhardContrast
                        onMoved: Chiaki.settings.placeboToneMappingReinhardContrast = value
                        visible: dialog.showToneReinhard
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.50)")
                        visible: dialog.showToneReinhard
                    }

                    SettingLabel {
                        text: qsTr("Linear Knee:")
                        visible: dialog.showToneMobiusOrGamma
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingLinearKnee
                        onMoved: Chiaki.settings.placeboToneMappingLinearKnee = value
                        visible: dialog.showToneMobiusOrGamma
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.3)")
                        visible: dialog.showToneMobiusOrGamma
                    }

                    SettingLabel {
                        text: qsTr("Exposure:")
                        visible: dialog.showToneLinear
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 10.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboToneMappingExposure
                        onMoved: Chiaki.settings.placeboToneMappingExposure = value
                        visible: dialog.showToneLinear
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(1.0)")
                        visible: dialog.showToneLinear
                    }
                }
            }
            
            Item {
                // Tone-mapping 3
                GridLayout {
                    anchors {
                        top: parent.top
                        horizontalCenter: parent.horizontalCenter
                        topMargin: 20
                    }
                    columns: 3
                    rowSpacing: 10
                    columnSpacing: 20

                   Label {
                        Layout.alignment: Qt.AlignRight
                        text: qsTr("Inverse Tone-mapping Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Enable Inverse Tone-mapping")
                        checked: Chiaki.settings.placeboToneMappingInverseToneMappingEnabled
                        onToggled: Chiaki.settings.placeboToneMappingInverseToneMappingEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(Unchecked)")
                    }

                    SettingLabel {
                        text: qsTr("Tone-mapping Metadata:")
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        firstInFocusChain: true
                        model: [qsTr("Any"), qsTr("None"), qsTr("HDR10"), qsTr("HDR10 Plus"), qsTr("Cie_y")]
                        currentIndex: Chiaki.settings.placeboToneMappingMetadata
                        onActivated: index => Chiaki.settings.placeboToneMappingMetadata = index
                    }

                    DefaultHint {
                        text: qsTr("(Any)")
                    }

                    SettingLabel {
                        text: qsTr("Tone LUT Size:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0
                        to: 4096
                        stepSize: 1
                        value: Chiaki.settings.placeboToneMappingToneLutSize
                        onMoved: Chiaki.settings.placeboToneMappingToneLutSize = value
                        valueText: qsTr("%1").arg(value)
                    }

                    DefaultHint {
                        text: qsTr("(256)")
                    }

                    SettingLabel {
                        text: qsTr("Contrast Recovery:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 2.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboToneMappingContrastRecovery
                        onMoved: Chiaki.settings.placeboToneMappingContrastRecovery = value
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.30)")
                    }

                    SettingLabel {
                        text: qsTr("Contrast Smoothness:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 1.0
                        to: 32.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboToneMappingContrastSmoothness
                        onMoved: Chiaki.settings.placeboToneMappingContrastSmoothness = value
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(3.5)")
                    }
                }
            }
        }
    }
}