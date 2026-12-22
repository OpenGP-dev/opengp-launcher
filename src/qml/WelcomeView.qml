// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// The page a new install opens with, over the whole window (Settings >
// Launcher opens it again): what OpenGP needs, and the few settings worth a
// look before the first race, side by side. All of it is elsewhere too: the
// disc images on each game's Play tab, the rest in Settings.
Item {
    id: welcome
    property var game: ({})  // behind it, the chosen game's pictures, as on Home
    // Opened by itself (a new install), else from Settings.
    property bool firstTime: false
    readonly property bool locked: GameSettings.locked
    signal addImage()
    signal done()

    onVisibleChanged: {
        if (!visible) return
        firstTime = !Launcher.welcomed
        forceActiveFocus()
    }
    Keys.onEscapePressed: done()

    // Nothing underneath takes the mouse while it is up. A disc image dropped
    // on it still goes to Main's DropArea.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        onWheel: wheel => wheel.accepted = true
    }

    HeroPane {
        anchors.fill: parent
        game: welcome.game
        dim: 0.35
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 48
        anchors.rightMargin: 48
        anchors.topMargin: 32
        anchors.bottomMargin: 28
        spacing: 20

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Text {
                text: "Welcome to OpenGP"
                color: Theme.chalk
                font.pixelSize: Theme.display + 6
                font.weight: Font.ExtraBold
            }
            Text {
                Layout.fillWidth: true
                Layout.maximumWidth: 760
                text: "Play Mario Kart Arcade GP 2 and GP 1 on your PC using your own disc images."
                color: Theme.dim
                font.pixelSize: Theme.lead
                wrapMode: Text.WordWrap
                lineHeight: 1.2
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 20

            Card {
                title: "Disc images"
                note: "Add an image from your own disc (.iso, .gcm or .chd), or drop it on this window. Either game works alone."
                Repeater {
                    model: Launcher.games
                    delegate: DiscRow {}
                }
                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    text: "On Home, press " + (Launcher.isPackage ? "Install" : "Build") + " for each game."
                    color: Theme.faint
                    font.pixelSize: Theme.small
                    wrapMode: Text.WordWrap
                }
            }

            Card {
                title: "Video"
                note: welcome.locked ? "A game is running. Close it to change these." : "Auto works well on most PCs."
                ToggleField {
                    enabled: !welcome.locked
                    label: "Full screen"
                    help: "Press F11 or Alt+Enter to switch in the game."
                    checked: GameSettings.fullscreen
                    onToggled: GameSettings.fullscreen = checked
                }
                Field {
                    enabled: !welcome.locked
                    label: "Resolution"
                    Choice {
                        Layout.fillWidth: true
                        model: ["Auto", "1× (Original)", "2× (720p)", "3× (1080p)", "4× (1440p)", "5×", "6× (4K)", "7×", "8× (5K)"]
                        currentIndex: GameSettings.internalResolution
                        onActivated: i => GameSettings.internalResolution = i
                    }
                }
                Field {
                    enabled: !welcome.locked
                    label: "Aspect ratio"
                    Choice {
                        Layout.fillWidth: true
                        model: ["Auto", "4:3 (Original)", "16:9 (Widescreen)", "16:10", "21:9 (Ultrawide)"]
                        currentIndex: GameSettings.aspect
                        onActivated: i => GameSettings.aspect = i
                    }
                }
                // Only Windows has a choice: Vulkan, or Direct3D 12 where Vulkan doesn't work.
                Field {
                    visible: Qt.platform.os === "windows"
                    enabled: !welcome.locked
                    label: "Graphics API"
                    Choice {
                        Layout.fillWidth: true
                        model: ["Auto", "Vulkan", "Direct3D 12"]
                        currentIndex: GameSettings.graphicsApi
                        onActivated: i => GameSettings.graphicsApi = i
                    }
                }
            }

            Card {
                visible: Online.available
                title: "Internet Ranking"
                note: "OpenGP's optional online leaderboard for Time Attack. Anyone can view the Rankings tab. "
                      + "Sending times needs Discord and a Mario Card (your save card)."
                Text {
                    Layout.fillWidth: true
                    text: Online.state === 0 ? "Not signed in."
                        : Online.state === 1 ? "Check your browser to finish signing in."
                        : "Signed in as " + Online.name + "."
                    color: Theme.chalk
                    font.pixelSize: Theme.body
                    wrapMode: Text.WordWrap
                }
                PillButton {
                    // Optional, so not in the marquee yellow of what to do first.
                    text: Online.state === 0 ? "Sign in with Discord" : Online.state === 1 ? "Cancel" : "Sign out"
                    onClicked: {
                        if (Online.state === 0) Online.signIn()
                        else if (Online.state === 1) Online.cancelSignIn()
                        else Online.signOut()
                    }
                }
                ToggleField {
                    visible: Online.state === 2
                    enabled: !welcome.locked
                    label: "Send Time Attack times"
                    help: "Send your runs to the leaderboard automatically."
                    checked: GameSettings.sendTimes
                    onToggled: GameSettings.sendTimes = checked
                }
                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    visible: Online.state !== 2
                    text: "You can sign in later in Settings > Game."
                    color: Theme.faint
                    font.pixelSize: Theme.small
                    wrapMode: Text.WordWrap
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            Text {
                Layout.fillWidth: true
                text: "You can change all of this later, and find more options in Settings."
                color: Theme.faint
                font.pixelSize: Theme.body
                elide: Text.ElideRight
            }
            PillButton {
                text: welcome.firstTime ? "Get started" : "Done"
                kind: "primary"
                font.pixelSize: Theme.lead
                implicitWidth: Math.max(160, implicitContentWidth + leftPadding + rightPadding)
                implicitHeight: 44
                onClicked: welcome.done()
            }
        }
    }

    // One column: a heading, what it is for, then its rows (top down).
    component Card: Rectangle {
        id: card
        property string title
        property string note
        default property alias content: column.data
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1  // the columns share the width equally
        radius: 14
        color: Qt.rgba(0.082, 0.102, 0.145, 0.78)
        border.color: Theme.line

        // Fits at the smallest window; scrolls only if something long (an
        // error about a disc image) makes it taller.
        ScrollView {
            id: scroll
            anchors.fill: parent
            anchors.margins: 20
            anchors.rightMargin: 12  // room for the scroll bar
            anchors.bottomMargin: 12  // the disc images' last line, at the smallest window
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                id: column
                width: scroll.availableWidth - 8
                spacing: 10
                Text {
                    Layout.fillWidth: true
                    text: card.title
                    color: Theme.chalk
                    font.pixelSize: Theme.title
                    font.weight: Font.ExtraBold
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    Layout.bottomMargin: 2
                    visible: text.length > 0
                    text: card.note
                    color: Theme.dim
                    font.pixelSize: Theme.small + 1
                    wrapMode: Text.WordWrap
                    lineHeight: 1.2
                }
            }
        }
    }

    // A setting whose control goes under its name, the column's width.
    component Field: ColumnLayout {
        id: field
        property string label
        property string help
        Layout.fillWidth: true
        spacing: 4
        Text {
            Layout.fillWidth: true
            text: field.label
            color: Theme.chalk
            font.pixelSize: Theme.lead
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            Layout.bottomMargin: 2
            visible: text.length > 0
            text: field.help
            color: Theme.dim
            font.pixelSize: Theme.small + 1
            wrapMode: Text.WordWrap
        }
    }

    // A switch, beside its name.
    component ToggleField: RowLayout {
        id: toggleField
        property string label
        property string help
        property alias checked: toggle.checked
        signal toggled()
        Layout.fillWidth: true
        spacing: 16
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: toggleField.label
                color: Theme.chalk
                font.pixelSize: Theme.lead
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: toggleField.help
                color: Theme.dim
                font.pixelSize: Theme.small + 1
                wrapMode: Text.WordWrap
            }
        }
        Toggle {
            id: toggle
            Layout.alignment: Qt.AlignVCenter
            onToggled: toggleField.toggled()
        }
    }

    // A game, its disc image and what the check of it found.
    component DiscRow: ColumnLayout {
        id: disc
        required property string gameId
        required property string title
        required property string image
        required property int gameState
        required property int dumpCheck
        required property string imageError
        readonly property bool verifying: Launcher.verifyingId.length > 0 && Launcher.verifyingId === gameId
        Layout.fillWidth: true
        spacing: 6

        Rectangle { Layout.fillWidth: true; Layout.bottomMargin: 4; height: 1; color: Theme.line }
        Text {
            Layout.fillWidth: true
            text: disc.title
            color: Theme.chalk
            font.pixelSize: Theme.lead
            font.weight: Font.ExtraBold
            elide: Text.ElideRight
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Rectangle {
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 6
                width: 8; height: 8; radius: 4
                color: disc.statusColor()
            }
            Text {
                Layout.fillWidth: true
                text: disc.statusText()
                color: Theme.dim
                font.pixelSize: Theme.body
                wrapMode: Text.WordWrap
            }
        }
        Text {
            Layout.fillWidth: true
            visible: !disc.image && disc.imageError.length > 0
            text: disc.imageError
            color: Theme.faint
            font.pixelSize: Theme.small
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }
        PillButton {
            Layout.topMargin: 2
            text: disc.image ? "Change" : "Add disc image"
            kind: disc.image ? "quiet" : "primary"
            enabled: Launcher.runningId.length === 0 && Launcher.buildingId.length === 0
            onClicked: welcome.addImage()
        }

        function statusText() {
            if (disc.gameState === Launcher.Checking) return "Checking"
            if (!disc.image) return disc.imageError ? "That disc image can't be used" : "No disc image yet"
            if (disc.verifying) return "Checking it against the known good dump: " + Math.round(Launcher.verifyProgress * 100) + "%"
            switch (disc.dumpCheck) {
            case Launcher.DumpGood: return "Known good dump"
            case Launcher.DumpKnownBad: return "Known bad dump"
            case Launcher.DumpUnknown: return "Unknown dump"
            default: return "Added, not checked yet"
            }
        }
        function statusColor() {
            if (!disc.image) return disc.imageError ? Theme.red : Theme.faint
            if (disc.verifying) return Theme.blue
            switch (disc.dumpCheck) {
            case Launcher.DumpGood: return Theme.green
            case Launcher.DumpKnownBad: return Theme.red
            case Launcher.DumpUnknown: return Theme.marquee
            default: return Theme.faint
            }
        }
    }
}
