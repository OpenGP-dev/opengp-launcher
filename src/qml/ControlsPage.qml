// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// What drives the cabinet's controls: keys, gamepad buttons and sticks, and
// wheels and pedals (other controllers). Every connected device works at once.
ScrollView {
    id: page
    contentWidth: availableWidth
    clip: true
    readonly property var devices: ["Keyboard", "Gamepad", "Wheel and other controllers"]
    readonly property bool editable: !Controls.locked && !Controls.loadFailed

    ColumnLayout {
        x: 36
        width: page.availableWidth - 72
        spacing: 14

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 8
            visible: !page.editable
            text: Controls.locked ? "Controls can't be changed while the game is running. Use the in-game menu for this."
                : "The controls file can't be read, so OpenGP's defaults are in use. "
                  + "Restoring defaults makes a new file and renames the old one to controls.toml.bad."
            color: Theme.dim
            font.family: Theme.family
            font.pixelSize: Theme.body
            wrapMode: Text.WordWrap
        }

        // Which device.
        Row {
            spacing: 6
            Repeater {
                model: page.devices
                delegate: Rectangle {
                    id: deviceTab
                    required property int index
                    required property string modelData
                    width: deviceLabel.implicitWidth + 32
                    height: 36
                    radius: 18
                    color: Controls.device === index ? Theme.chalk : deviceArea.containsMouse ? Theme.panelHover : Theme.panel
                    Text {
                        id: deviceLabel
                        anchors.centerIn: parent
                        text: deviceTab.modelData
                        color: Controls.device === deviceTab.index ? Theme.asphalt : Theme.chalk
                        font.family: Theme.family
                        font.pixelSize: Theme.body
                        font.weight: Controls.device === deviceTab.index ? Font.ExtraBold : Font.Normal
                    }
                    MouseArea {
                        id: deviceArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Controls.device = deviceTab.index
                    }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            visible: Controls.device > 0
            text: Controls.connected.length ? "Connected: " + Controls.connected.join(", ") : "No controllers connected."
            color: Theme.dim
            font.family: Theme.family
            font.pixelSize: Theme.small + 1
            wrapMode: Text.WordWrap
        }

        // The cabinet's controls and what is bound to each, then OpenGP's own.
        Repeater {
            model: Controls.rows
            delegate: ColumnLayout {
                id: row
                required property var modelData
                readonly property bool capturing: Controls.capturing === modelData.control
                Layout.fillWidth: true
                spacing: 14

                ColumnLayout {
                    visible: row.modelData.firstProfiler
                    Layout.fillWidth: true
                    spacing: 2
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.line; Layout.topMargin: 6; Layout.bottomMargin: 10 }
                    Text {
                        text: "Performance"
                        color: Theme.chalk
                        font.family: Theme.family
                        font.pixelSize: Theme.title
                        font.weight: Font.ExtraBold
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "OpenGP's own: they work while playing, not in the menu."
                        color: Theme.dim
                        font.family: Theme.family
                        font.pixelSize: Theme.body
                        wrapMode: Text.WordWrap
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 44
                    spacing: 16

                    Text {
                        Layout.preferredWidth: 150
                        text: row.modelData.label
                        color: Theme.chalk
                        font.family: Theme.family
                        font.pixelSize: Theme.lead
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6
                        Repeater {
                            model: row.modelData.bindings
                            delegate: Rectangle {
                                id: chip
                                required property int index
                                required property string modelData
                                height: 30
                                width: chipText.implicitWidth + remove.width + 26
                                radius: 15
                                color: Theme.panel
                                border.color: Theme.line
                                Text {
                                    id: chipText
                                    x: 12
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: chip.modelData
                                    color: Theme.chalk
                                    font.family: Theme.family
                                    font.pixelSize: Theme.body
                                }
                                Icon {
                                    id: remove
                                    anchors.right: parent.right
                                    anchors.rightMargin: 10
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 12
                                    height: 12
                                    name: "cross"
                                    color: removeArea.containsMouse ? Theme.red : Theme.faint
                                    MouseArea {
                                        id: removeArea
                                        anchors.fill: parent
                                        anchors.margins: -6
                                        enabled: page.editable
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: Controls.removeBinding(row.modelData.control, chip.index)
                                        ToolTip.visible: containsMouse
                                        ToolTip.delay: 500
                                        ToolTip.text: "Remove"
                                    }
                                }
                            }
                        }
                        Rectangle {
                            // Waiting for the input to bind.
                            visible: row.capturing
                            height: 30
                            width: waiting.implicitWidth + 24
                            radius: 15
                            color: "transparent"
                            border.color: Theme.marquee
                            Text {
                                id: waiting
                                anchors.centerIn: parent
                                text: Controls.device === 0 ? "Press a key"
                                    : row.modelData.axis ? "Move a stick or wheel"
                                    : "Press a button or move a stick"
                                color: Theme.marquee
                                font.family: Theme.family
                                font.pixelSize: Theme.body
                            }
                            SequentialAnimation on opacity {
                                running: row.capturing
                                loops: Animation.Infinite
                                NumberAnimation { to: 0.45; duration: 600 }
                                NumberAnimation { to: 1; duration: 600 }
                            }
                        }
                        Text {
                            visible: row.capturing
                            height: 30
                            verticalAlignment: Text.AlignVCenter
                            text: "Esc to cancel"
                            color: Theme.dim
                            font.family: Theme.family
                            font.pixelSize: Theme.small + 1
                        }
                        PillButton {
                            visible: !row.capturing
                            height: 30
                            text: "Add"
                            enabled: page.editable && Controls.capturing < 0
                            onClicked: Controls.startCapture(row.modelData.control)
                        }
                    }
                }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.line; Layout.topMargin: 6 }

        SettingRow {
            label: "Steering speed"
            help: "How fast keys turn the wheel. Simulates analogue steering."
            visible: Controls.device === 0
            enabled: page.editable
            ValueSlider {
                from: 0.5; to: 10; stepSize: 0.5
                value: Controls.steerSpeed
                format: v => v.toFixed(1)
                onMoved: v => Controls.steerSpeed = v
            }
        }
        SettingRow {
            label: "Dead zone"
            help: "How far a stick or wheel moves before the game reads the input."
            visible: Controls.device > 0
            enabled: page.editable
            ValueSlider {
                from: 0; to: 0.5; stepSize: 0.01
                value: Controls.deadzone
                format: v => Math.round(v * 100) + "%"
                onMoved: v => Controls.deadzone = v
            }
        }
        // As the game's menu has them: the sliders reach past their usual ends
        // to show a value set in controls.toml (a direct-drive wheel's 1440°).
        SettingRow {
            label: "Wheel rotation"
            help: "How far your wheel turns from lock to lock, as its driver sets it. Most turn 900°."
            visible: Controls.device === 2
            enabled: page.editable
            ValueSlider {
                from: Math.min(180, Controls.wheelRotation); to: Math.max(1080, Controls.wheelRotation); stepSize: 10
                value: Controls.wheelRotation
                format: v => Math.round(v) + "°"
                onMoved: v => Controls.wheelRotation = v
            }
        }
        SettingRow {
            label: "Steering range"
            help: "How far you turn your wheel for full lock. Arcade wheels turn about 270°."
            visible: Controls.device === 2
            enabled: page.editable
            ValueSlider {
                from: 90; to: Controls.wheelRotation; stepSize: 10
                value: Controls.wheelRange
                format: v => Math.round(v) + "°"
                onMoved: v => Controls.wheelRange = v
            }
        }
        SettingRow {
            label: "Force feedback"
            help: "Adjusts rumble intensity."
            visible: Controls.device > 0
            enabled: page.editable
            ValueSlider {
                from: 0; to: 2; stepSize: 0.05
                value: Controls.forceFeedback
                format: v => Math.round(v * 100) + "%"
                onMoved: v => Controls.forceFeedback = v
            }
        }
        SettingRow {
            label: "Background input"
            help: "Allows the game to be controlled while the window is not in focus."
            enabled: page.editable
            Toggle { checked: Controls.backgroundInput; onToggled: Controls.backgroundInput = checked }
        }
        Text {
            Layout.fillWidth: true
            visible: Controls.error.length > 0
            text: Controls.error
            color: Theme.red
            font.family: Theme.family
            font.pixelSize: Theme.body
            wrapMode: Text.WordWrap
        }
        SettingRow {
            label: "Bindings"
            help: "Reset all bindings back to OpenGP's defaults."
            enabled: !Controls.locked
            PillButton {
                text: "Restore defaults"
                onClicked: confirm.ask("Are you sure?", "This can't be undone.", "Restore defaults", true,
                                       () => Controls.restoreDefaults())
            }
        }
        SettingRow {
            label: "Controls file"
            help: "Bindings are stored in controls.toml."
            Layout.bottomMargin: 24
            PillButton { text: "Open folder"; onClicked: Launcher.openFolder("user") }
        }
    }

    ConfirmDialog { id: confirm }
}
