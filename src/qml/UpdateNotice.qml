// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts

// When an update is out: a notice at the top of every page that installs it
// (or, when it can't, links to its page), and says how installing it is
// going. The cross hides it until the launcher is opened again.
Rectangle {
    id: root
    property string dismissed  // the update whose notice was closed
    readonly property bool busy: Updater.state !== Updater.Idle

    visible: Updater.name.length > 0 && (busy || Updater.name !== dismissed)
    implicitWidth: notice.implicitWidth + 40
    implicitHeight: notice.implicitHeight + 14
    radius: height / 2
    color: Qt.rgba(0.082, 0.102, 0.145, 0.92)
    border.color: Theme.line

    function text() {
        switch (Updater.state) {
        case Updater.Downloading: return "Downloading " + Updater.name + ": " + Math.floor(Updater.progress * 100) + "%"
        case Updater.Unpacking: return "Unpacking " + Updater.name
        case Updater.Waiting:
            return Updater.name + (Launcher.buildingId.length > 0 ? " installs when the build ends."
                                                                  : " installs when the game closes.")
        case Updater.Installing: return "Installing " + Updater.name
        default: return Updater.goingBack ? "Go back to " + Updater.name + "?" : Updater.name + " is out."
        }
    }

    // The games' own paragraph: until each is built again, its button says
    // Update, not Play.
    function confirmInstall() {
        confirm.ask((Updater.goingBack ? "Go back to " : "Update to ") + Updater.name + "?",
                    (Updater.beta ? "This is a test build, so some things may not work on every PC. To go back to the "
                                    + "normal release, turn off Beta builds in Settings > Launcher.\n\n" : "")
                    + "OpenGP will download it (" + Updater.sizeMB + " MB), replace "
                    + (Updater.goingBack ? "this beta" : "this version")
                    + " and restart. Your saves, settings and disc images are kept."
                    + (Updater.rebuilds ? "\n\nAfter the restart, press Update on each installed game before playing. "
                                          + "Building each one takes a few minutes." : ""),
                    Updater.goingBack ? "Go back" : "Update", false, () => Updater.install())
    }

    // Asked for again: a notice closed before shows again.
    Connections {
        target: Updater
        function onBetasChanged() { root.dismissed = "" }
    }

    RowLayout {
        id: notice
        anchors.centerIn: parent
        spacing: 12
        Rectangle {
            width: 8; height: 8; radius: 4
            color: Theme.blue
        }
        Text {
            text: root.text()
            color: Theme.chalk
            font.pixelSize: Theme.lead
        }
        PillButton {
            visible: !root.busy && Updater.canInstall
            kind: "primary"
            text: Updater.goingBack ? "Go back" : "Update"
            onClicked: root.confirmInstall()
        }
        PillButton {
            visible: !root.busy
            text: Updater.canInstall ? "What's new" : "Download"
            onClicked: Launcher.openLink(Updater.page)
        }
        PillButton {
            visible: Updater.state === Updater.Downloading || Updater.state === Updater.Unpacking
                     || Updater.state === Updater.Waiting
            text: "Stop"
            onClicked: Updater.cancel()
        }
        Icon {
            visible: !root.busy
            implicitWidth: 12
            implicitHeight: 12
            name: "cross"
            color: closeArea.containsMouse ? Theme.chalk : Theme.faint
            MouseArea {
                id: closeArea
                anchors.fill: parent
                anchors.margins: -6
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.dismissed = Updater.name
            }
        }
    }

    ConfirmDialog { id: confirm }
}
