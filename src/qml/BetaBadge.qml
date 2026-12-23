// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// "BETA", while the OpenGP here is a test build.
Rectangle {
    property alias size: label.font.pixelSize
    visible: Launcher.beta
    implicitWidth: label.implicitWidth + label.font.pixelSize
    implicitHeight: label.implicitHeight + 2
    radius: height / 2
    color: Theme.marquee
    Text {
        id: label
        anchors.centerIn: parent
        text: "BETA"
        color: Theme.inkOnMarquee
        font.pixelSize: Theme.small - 1
        font.weight: Font.ExtraBold
    }
}
