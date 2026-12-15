import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.streetpea.chiaking

import "controls" as C

DialogView {
    id: dialog
    property string options_url: ""
    // 页面级可见性中间量：同一行三个单元共用，减少重复绑定
    readonly property bool showCustomPeakDetection: Chiaki.settings.placeboPeakDetectionEnabled && (Chiaki.settings.placeboPeakDetectionPreset == 0)
    readonly property bool showCustomColorAdjustment: Chiaki.settings.placeboColorAdjustmentEnabled && (Chiaki.settings.placeboColorAdjustmentPreset == 0)
    readonly property bool showCustomDeband: Chiaki.settings.placeboDebandEnabled && (Chiaki.settings.placeboDebandPreset == 0)
    readonly property bool showCustomSigmoid: Chiaki.settings.placeboSigmoidEnabled && (Chiaki.settings.placeboSigmoidPreset == 0)
    title: qsTr("Placebo Renderer Settings")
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
                text: qsTr("Config")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Scaling")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Deinterlace")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Debanding")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Sigmoidization")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Color")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Peak Detection")
                focusPolicy: Qt.NoFocus
            }

            TabButton {
                text: qsTr("Color Mapping")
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
                // Config
                GridLayout {
                    anchors {
                        top: parent.top
                        horizontalCenter: parent.horizontalCenter
                        topMargin: 20
                    }
                    columns: 2
                    rowSpacing: 10
                    columnSpacing: 20

                    Label {
                        text: qsTr("Libplacebo Renderer Options Details")
                        visible: !options_url
                    }

                    C.Button {
                        id: openwebpage
                        text: qsTr("Open Documentation")
                        onClicked: {
                            options_url = Chiaki.openPlaceboOptionsLink()
                        }
                        visible: !options_url
                    }

                    Label {
                        text: qsTr("Open Documentation in Web Browser with copied URL")
                        visible: options_url
                    }

                    TextField {
                        id: openurl
                        echoMode: Chiaki.settings.streamerMode ? TextInput.Password : TextInput.Normal
                        text: options_url
                        visible: false
                        Layout.preferredWidth: 400
                    }

                    C.Button {
                        id: copyUrl
                        text: qsTr("Click to Re-Copy URL")
                        onClicked: {
                            openurl.selectAll()
                            openurl.copy()
                        }
                        visible: options_url
                    }

                    Label {
                        text: qsTr("Export Render Settings to File")
                    }

                    C.Button {
                        id: exportButton
                        text: qsTr("Export")
                        onClicked: {
                            Chiaki.settings.exportPlaceboSettings();
                        }
                        Material.roundedScale: Material.SmallScale
                        KeyNavigation.down: importButton
                        KeyNavigation.right: importButton
                    }

                    Label {
                        text: qsTr("Import Render Settings from File")
                    }

                    C.Button {
                        id: importButton
                        lastInFocusChain: true
                        text: qsTr("Import")
                        onClicked: {
                            Chiaki.settings.importPlaceboSettings();
                        }
                        Material.roundedScale: Material.SmallScale
                        KeyNavigation.up: exportButton
                        KeyNavigation.left: exportButton
                    }
                }
            }

            Item {
                // Scaling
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
                        text: qsTr("Upscaler:")
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        firstInFocusChain: true
                        model: [qsTr("Custom"), qsTr("Nearest"), qsTr("Bilinear"), qsTr("Oversample"), qsTr("Bicubic"), qsTr("Gaussian"), qsTr("Catmull Rom"), qsTr("Lanczos"), qsTr("EwaLanczos"), qsTr("EwaLanczosSharp"), qsTr("EwaLanczosSharpest"), qsTr("FSR"), qsTr("FSRCNNX x2 8-0-4-1"), qsTr("FSRCNNX x2 16-0-4-1")]
                        currentIndex: Chiaki.settings.placeboUpscaler
                        onActivated: index => Chiaki.settings.placeboUpscaler = index
                    }

                    DefaultHint {
                        text: qsTr("(EwaLanczos)")
                    }

                    SettingLabel {
                        text: qsTr("Plane Upscaler:")
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Chosen Upscaler"), qsTr("Nearest"), qsTr("Bilinear"), qsTr("Oversample"), qsTr("Bicubic"), qsTr("Gaussian"), qsTr("Catmull Rom"), qsTr("Lanczos"), qsTr("EwaLanczos"), qsTr("EwaLanczosSharp"), qsTr("EwaLanczosSharpest")]
                        currentIndex: Chiaki.settings.placeboPlaneUpscaler
                        onActivated: index => Chiaki.settings.placeboPlaneUpscaler = index
                    }

                    DefaultHint {
                        text: qsTr("(Chosen Upscaler)")
                    }

                    SettingLabel {
                        text: qsTr("Downscaler:")
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Custom"), qsTr("Box"), qsTr("Hermite"), qsTr("Bilinear"), qsTr("Bicubic"), qsTr("Gaussian"), qsTr("Catmull Rom"), qsTr("Mitchell"), qsTr("Lanczos")]
                        currentIndex: Chiaki.settings.placeboDownscaler
                        onActivated: index => Chiaki.settings.placeboDownscaler = index
                    }

                    DefaultHint {
                        text: qsTr("(Hermite)")
                    }

                    SettingLabel {
                        text: qsTr("Plane Downscaler:")
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Chosen Downscaler"), qsTr("Box"), qsTr("Hermite"), qsTr("Bilinear"), qsTr("Bicubic"), qsTr("Gaussian"), qsTr("Catmull Rom"), qsTr("Mitchell"), qsTr("Lanczos")]
                        currentIndex: Chiaki.settings.placeboPlaneDownscaler
                        onActivated: index => Chiaki.settings.placeboPlaneDownscaler = index
                    }

                    DefaultHint {
                        text: qsTr("(Chosen Downscaler)")
                    }

                    SettingLabel {
                        text: qsTr("Anti-ringing Strength:")
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboAntiringingStrength
                        onMoved: Chiaki.settings.placeboAntiringingStrength = value
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.00)")
                    }
                }
            }

            Item {
                // Deinterlace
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
                        text: qsTr("Enable Deinterlace:")
                    }

                    C.CheckBox {
                        checked: Chiaki.settings.placeboDeinterlaceEnabled
                        onToggled: Chiaki.settings.placeboDeinterlaceEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(no)")
                    }

                    SettingLabel {
                        text: qsTr("Preset:")
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Default")]
                        currentIndex: Chiaki.settings.placeboDeinterlacePreset
                        enabled: Chiaki.settings.placeboDeinterlaceEnabled
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                        onActivated: index => Chiaki.settings.placeboDeinterlacePreset = index
                    }

                    DefaultHint {
                        text: qsTr("(Default)")
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                    }

                    SettingLabel {
                        text: qsTr("Algorithm:")
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Weave"), qsTr("Bob"), qsTr("Yadif"), qsTr("Bwdif")]
                        currentIndex: Chiaki.settings.placeboDeinterlaceAlgorithm
                        enabled: Chiaki.settings.placeboDeinterlaceEnabled
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                        onActivated: index => Chiaki.settings.placeboDeinterlaceAlgorithm = index
                    }

                    DefaultHint {
                        text: qsTr("(Yadif)")
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                    }

                    SettingLabel {
                        text: qsTr("Skip spatial check:")
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                    }

                    C.CheckBox {
                        checked: Chiaki.settings.placeboDeinterlaceSkipSpatial
                        enabled: Chiaki.settings.placeboDeinterlaceEnabled
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                        onToggled: Chiaki.settings.placeboDeinterlaceSkipSpatial = checked
                        Material.roundedScale: Material.SmallScale
                    }

                    DefaultHint {
                        text: qsTr("(no)")
                        visible: Chiaki.settings.placeboDeinterlaceEnabled
                    }
                }
            }

            Item {
                // Debanding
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
                        text: qsTr("Deband Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Enable Debanding")
                        checked: Chiaki.settings.placeboDebandEnabled
                        onToggled: Chiaki.settings.placeboDebandEnabled = checked
                    }


                    DefaultHint {
                        text: qsTr("(Checked)")
                    }

                    SettingLabel {
                        text: qsTr("Deband Preset:")
                        visible: Chiaki.settings.placeboDebandEnabled
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Custom"), qsTr("Default")]
                        currentIndex: Chiaki.settings.placeboDebandPreset
                        onActivated: index => Chiaki.settings.placeboDebandPreset = index
                        visible: Chiaki.settings.placeboDebandEnabled
                    }

                    DefaultHint {
                        text: qsTr("(Custom)")
                        visible: Chiaki.settings.placeboDebandEnabled
                    }

                    SettingLabel {
                        text: qsTr("Deband Iterations:")
                        visible: dialog.showCustomDeband
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0
                        to: 16
                        stepSize: 1
                        value: Chiaki.settings.placeboDebandIterations
                        onMoved: Chiaki.settings.placeboDebandIterations = value
                        visible: dialog.showCustomDeband
                        valueText: qsTr("%1").arg(value)
                    }

                    DefaultHint {
                        text: qsTr("(1)")
                        visible: dialog.showCustomDeband
                    }

                    SettingLabel {
                        text: qsTr("Deband Threshold:")
                        visible: dialog.showCustomDeband
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 1000.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboDebandThreshold
                        onMoved: Chiaki.settings.placeboDebandThreshold = value
                        visible: dialog.showCustomDeband
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(3.0)")
                        visible: dialog.showCustomDeband
                    }

                    SettingLabel {
                        text: qsTr("Deband Radius:")
                        visible: dialog.showCustomDeband
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 1000.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboDebandRadius
                        onMoved: Chiaki.settings.placeboDebandRadius = value
                        visible: dialog.showCustomDeband
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(16.0)")
                        visible: dialog.showCustomDeband
                    }

                    SettingLabel {
                        text: qsTr("Deband Grain:")
                        visible: dialog.showCustomDeband
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 1000.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboDebandGrain
                        onMoved: Chiaki.settings.placeboDebandGrain = value
                        visible: dialog.showCustomDeband
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(4.0)")
                        visible: dialog.showCustomDeband
                    }
                }
            }

            Item {
                // Sigmoidization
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
                        text: qsTr("Sigmoidization Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Enable Sigmoidization")
                        checked: Chiaki.settings.placeboSigmoidEnabled
                        onToggled: Chiaki.settings.placeboSigmoidEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(Checked)")
                    }

                    SettingLabel {
                        text: qsTr("Sigmoid Preset:")
                        visible: Chiaki.settings.placeboSigmoidEnabled
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Custom"), qsTr("Default")]
                        currentIndex: Chiaki.settings.placeboSigmoidPreset
                        onActivated: index => Chiaki.settings.placeboSigmoidPreset = index
                        visible: Chiaki.settings.placeboSigmoidEnabled
                    }

                    DefaultHint {
                        text: qsTr("(Custom)")
                        visible: Chiaki.settings.placeboSigmoidEnabled
                    }

                    SettingLabel {
                        text: qsTr("Sigmoid Center:")
                        visible: dialog.showCustomSigmoid
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboSigmoidCenter
                        onMoved: Chiaki.settings.placeboSigmoidCenter = value
                        visible: dialog.showCustomSigmoid
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.75)")
                        visible: dialog.showCustomSigmoid
                    }

                    SettingLabel {
                        text: qsTr("Sigmoid Slope:")
                        visible: dialog.showCustomSigmoid
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 1.0
                        to: 20.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboSigmoidSlope
                        onMoved: Chiaki.settings.placeboSigmoidSlope = value
                        visible: dialog.showCustomSigmoid
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(6.5)")
                        visible: dialog.showCustomSigmoid
                    }
                }
            }

            Item {
                // Color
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
                        text: qsTr("Color Adjustment Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Enable Color Adjustment")
                        checked: Chiaki.settings.placeboColorAdjustmentEnabled
                        onToggled: Chiaki.settings.placeboColorAdjustmentEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(Checked)")
                    }

                    SettingLabel {
                        text: qsTr("Color Adjustment Preset:")
                        visible: Chiaki.settings.placeboColorAdjustmentEnabled
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Custom"), qsTr("Neutral")]
                        currentIndex: Chiaki.settings.placeboColorAdjustmentPreset
                        onActivated: index => Chiaki.settings.placeboColorAdjustmentPreset = index
                        visible: Chiaki.settings.placeboColorAdjustmentEnabled
                    }

                    DefaultHint {
                        text: qsTr("(Custom)")
                        visible: Chiaki.settings.placeboColorAdjustmentEnabled
                    }

                    SettingLabel {
                        text: qsTr("Brightness:")
                        visible: dialog.showCustomColorAdjustment
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: -1.00
                        to: 1.00
                        stepSize: 0.01
                        value: Chiaki.settings.placeboColorAdjustmentBrightness
                        onMoved: Chiaki.settings.placeboColorAdjustmentBrightness = value
                        visible: dialog.showCustomColorAdjustment
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.00)")
                        visible: dialog.showCustomColorAdjustment
                    }

                    SettingLabel {
                        text: qsTr("Contrast:")
                        visible: dialog.showCustomColorAdjustment
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 100.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboColorAdjustmentContrast
                        onMoved: Chiaki.settings.placeboColorAdjustmentContrast = value
                        visible: dialog.showCustomColorAdjustment
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(1.0)")
                        visible: dialog.showCustomColorAdjustment
                    }

                    SettingLabel {
                        text: qsTr("Saturation:")
                        visible: dialog.showCustomColorAdjustment
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 100.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboColorAdjustmentSaturation
                        onMoved: Chiaki.settings.placeboColorAdjustmentSaturation = value
                        visible: dialog.showCustomColorAdjustment
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(1.0)")
                        visible: dialog.showCustomColorAdjustment
                    }

                    SettingLabel {
                        text: qsTr("Hue:")
                        visible: dialog.showCustomColorAdjustment
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.00
                        to: 6.28
                        stepSize: 0.01
                        value: Chiaki.settings.placeboColorAdjustmentHue
                        onMoved: Chiaki.settings.placeboColorAdjustmentHue = value
                        visible: dialog.showCustomColorAdjustment
                        valueText: value.toFixed(2)
                    }

                    DefaultHint {
                        text: qsTr("(0.00)")
                        visible: dialog.showCustomColorAdjustment
                    }

                    SettingLabel {
                        text: qsTr("Gamma:")
                        visible: dialog.showCustomColorAdjustment
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 100.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboColorAdjustmentGamma
                        onMoved: Chiaki.settings.placeboColorAdjustmentGamma = value
                        visible: dialog.showCustomColorAdjustment
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(1.0)")
                        visible: dialog.showCustomColorAdjustment
                    }

                    SettingLabel {
                        text: qsTr("Temperature:")
                        visible: dialog.showCustomColorAdjustment
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: -1.143
                        to: 5.286
                        stepSize: 0.001
                        value: Chiaki.settings.placeboColorAdjustmentTemperature
                        onMoved: Chiaki.settings.placeboColorAdjustmentTemperature = value
                        visible: dialog.showCustomColorAdjustment
                        valueText: value.toFixed(3)
                    }

                    DefaultHint {
                        text: qsTr("(0.000)")
                        visible: dialog.showCustomColorAdjustment
                    }
                }
            }

            Item {
                // Peak Detection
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
                        text: qsTr("HDR Peak Detection Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Enable HDR Peak Detection")
                        checked: Chiaki.settings.placeboPeakDetectionEnabled
                        onToggled: Chiaki.settings.placeboPeakDetectionEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(Checked)")
                    }

                    SettingLabel {
                        text: qsTr("Peak Detection Preset:")
                        visible: Chiaki.settings.placeboPeakDetectionEnabled
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Custom"), qsTr("Default"), qsTr("High Quality")]
                        currentIndex: Chiaki.settings.placeboPeakDetectionPreset
                        onActivated: index => Chiaki.settings.placeboPeakDetectionPreset = index
                        visible: Chiaki.settings.placeboPeakDetectionEnabled
                    }

                    DefaultHint {
                        text: qsTr("(High Quality)")
                        visible: Chiaki.settings.placeboPeakDetectionEnabled
                    }

                    SettingLabel {
                        text: qsTr("Peak Smoothing Period:")
                        visible: dialog.showCustomPeakDetection
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 1000.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboPeakDetectionPeakSmoothingPeriod
                        onMoved: Chiaki.settings.placeboPeakDetectionPeakSmoothingPeriod = value
                        visible: dialog.showCustomPeakDetection
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(20.0)")
                        visible: dialog.showCustomPeakDetection
                    }

                    SettingLabel {
                        text: qsTr("Scene Threshold Low:")
                        visible: dialog.showCustomPeakDetection
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 100.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboPeakDetectionSceneThresholdLow
                        onMoved: Chiaki.settings.placeboPeakDetectionSceneThresholdLow = value
                        visible: dialog.showCustomPeakDetection
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(1.0)")
                        visible: dialog.showCustomPeakDetection
                    }

                    SettingLabel {
                        text: qsTr("Scene Threshold High:")
                        visible: dialog.showCustomPeakDetection
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 100.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboPeakDetectionSceneThresholdHigh
                        onMoved: Chiaki.settings.placeboPeakDetectionSceneThresholdHigh = value
                        visible: dialog.showCustomPeakDetection
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(3.0)")
                        visible: dialog.showCustomPeakDetection
                    }

                    SettingLabel {
                        text: qsTr("Peak Percentile:")
                        visible: dialog.showCustomPeakDetection
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 100.0
                        stepSize: 0.001
                        value: Chiaki.settings.placeboPeakDetectionPeakPercentile
                        onMoved: Chiaki.settings.placeboPeakDetectionPeakPercentile = value
                        visible: dialog.showCustomPeakDetection
                        valueText: value.toFixed(3)
                    }

                    DefaultHint {
                        text: qsTr("(99.995)")
                        visible: dialog.showCustomPeakDetection
                    }

                    SettingLabel {
                        text: qsTr("Black Cutoff:")
                        visible: dialog.showCustomPeakDetection
                    }

                    ValueSlider {
                        Layout.preferredWidth: 250
                        from: 0.0
                        to: 100.0
                        stepSize: 0.1
                        value: Chiaki.settings.placeboPeakDetectionBlackCutoff
                        onMoved: Chiaki.settings.placeboPeakDetectionBlackCutoff = value
                        visible: dialog.showCustomPeakDetection
                        valueText: value.toFixed(1)
                    }

                    DefaultHint {
                        text: qsTr("(1.0)")
                        visible: dialog.showCustomPeakDetection
                    }

                    Label {
                    Layout.alignment: Qt.AlignRight
                    text: qsTr("Allow Delayed Peak:")
                    visible: dialog.showCustomPeakDetection
                    }   

                    C.CheckBox {
                        text: qsTr("Enable 1-Frame Delayed Peak")
                        checked: Chiaki.settings.placeboPeakDetectionAllowDelayedPeak
                        onToggled: Chiaki.settings.placeboPeakDetectionAllowDelayedPeak = checked
                        visible: dialog.showCustomPeakDetection
                    }

                    DefaultHint {
                        text: qsTr("(Unchecked)")
                        visible: dialog.showCustomPeakDetection
                    }
                }
            }

            Item {
                // Color Mapping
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
                        text: qsTr("Color Mapping Enabled:")
                    }

                    C.CheckBox {
                        text: qsTr("Use Color Mapping Settings")
                        checked: Chiaki.settings.placeboColorMappingEnabled
                        onToggled: Chiaki.settings.placeboColorMappingEnabled = checked
                    }

                    DefaultHint {
                        text: qsTr("(Checked)")
                    }

                    SettingLabel {
                        text: qsTr("Color Mapping Preset:")
                        visible: Chiaki.settings.placeboColorMappingEnabled
                    }

                    C.ComboBox {
                        Layout.preferredWidth: 400
                        model: [qsTr("Custom"), qsTr("Default"), qsTr("High Quality")]
                        currentIndex: Chiaki.settings.placeboColorMappingPreset
                        onActivated: index => Chiaki.settings.placeboColorMappingPreset = index
                        visible: Chiaki.settings.placeboColorMappingEnabled
                    }

                    DefaultHint {
                        text: qsTr("(High Quality)")
                        visible: Chiaki.settings.placeboColorMappingEnabled
                    }

                    SettingLabel {
                        text: qsTr("Color Mapping Settings:")
                        visible: Chiaki.settings.placeboColorMappingEnabled && Chiaki.settings.placeboColorMappingPreset == 0
                    }

                    C.Button {
                        text: qsTr("Open")
                        onClicked: root.showPlaceboColorMappingDialog()
                        visible: Chiaki.settings.placeboColorMappingEnabled && Chiaki.settings.placeboColorMappingPreset == 0
                        Material.roundedScale: Material.SmallScale
                    }
                }
            }
        }
    }
}
