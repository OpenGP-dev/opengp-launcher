// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts

// Home: the news (or what's new in this version) down the left, and each
// game down the right with the one thing to do next (a card opens the game's
// own page). Main.qml puts the update notice over every page, Home's too.
Item {
    id: home
    signal addImage()
    signal openGame(int index)

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 48
        anchors.rightMargin: 48
        anchors.topMargin: 36
        anchors.bottomMargin: 24
        spacing: 24

        Text {
            text: "OpenGP"
            color: Theme.chalk
            font.pixelSize: Theme.display + 6
            font.weight: Font.ExtraBold
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 24

            NewsPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
            ColumnLayout {
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: 380
                Layout.maximumWidth: 380
                spacing: 20
                Repeater {
                    model: Launcher.games
                    delegate: GameCard {}
                }
            }
        }
    }

    component GameCard: Rectangle {
        id: card
        required property int index
        required property string title
        required property string logo
        required property int activity
        required property string imageError

        Layout.fillWidth: true
        implicitHeight: 176
        radius: 14
        color: area.containsMouse ? Qt.rgba(0.153, 0.184, 0.255, 0.86) : Qt.rgba(0.082, 0.102, 0.145, 0.78)
        border.color: Theme.line

        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: home.openGame(card.index)
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 8

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 56
                Image {
                    id: logo
                    source: card.logo
                    visible: status === Image.Ready
                    height: parent.height
                    width: Math.min(implicitWidth * height / Math.max(1, implicitHeight), parent.width)
                    fillMode: Image.PreserveAspectFit
                    horizontalAlignment: Image.AlignLeft
                    smooth: true
                    mipmap: true
                }
                Text {
                    visible: !logo.visible
                    width: parent.width
                    anchors.verticalCenter: parent.verticalCenter
                    text: card.title
                    color: Theme.chalk
                    font.pixelSize: Theme.title
                    font.weight: Font.ExtraBold
                    elide: Text.ElideRight
                }
            }
            Text {
                Layout.fillWidth: true
                text: card.statusText()
                color: Theme.dim
                font.pixelSize: Theme.body
                elide: Text.ElideRight
            }
            Item { Layout.fillHeight: true }
            Row {
                spacing: 10
                GameButton {
                    width: 180
                    height: 44
                    font.pixelSize: 18
                    index: card.index
                    activity: card.activity
                    onAddImage: home.addImage()
                }
                PillButton {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: card.activity === Launcher.Building || card.activity === Launcher.Stopping
                    enabled: card.activity !== Launcher.Stopping
                    text: "Stop"
                    onClicked: Launcher.cancelBuild()
                }
            }
        }

        function statusText() {
            switch (activity) {
            case Launcher.Stopping: return "Stopping"
            case Launcher.Building:
                return Launcher.progress >= 0 ? "Building: " + Math.round(Launcher.progress * 100) + "%" : "Building"
            case Launcher.Playing: return "Playing"
            case Launcher.Checking: return "Checking"
            case Launcher.NoImage: return imageError ? "That disc image can't be used" : "Needs its disc image"
            case Launcher.NotBuilt: return Launcher.isPackage ? "Not installed yet" : "Not built yet"
            case Launcher.OutOfDate: return "Built by another version of OpenGP"
            default: return "Ready to play"
            }
        }
    }
}
