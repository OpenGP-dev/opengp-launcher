// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// The game's Internet Ranking: each course's record by class and direction,
// and the chosen course's board, from OpenGP's services (qt/rankings.h). Read
// when the tab is shown.
Item {
    id: tab
    property string gameId  // GGPE02, GGPE01

    function show() {
        if (!visible || gameId.length === 0) return
        Rankings.game = gameId
        Rankings.open()
    }
    onVisibleChanged: show()
    onGameIdChanged: show()
    Component.onCompleted: show()

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 48
        anchors.rightMargin: 48
        anchors.bottomMargin: 16
        spacing: 36

        // Left: the class, the direction and the courses.
        ColumnLayout {
            Layout.preferredWidth: 300
            Layout.maximumWidth: 300
            Layout.fillHeight: true
            spacing: 14

            RowLayout {
                spacing: 10
                Segmented {
                    choices: Rankings.engines
                    current: Rankings.engine
                    onPicked: value => Rankings.engine = value
                }
                Segmented {
                    choices: [{ label: "Normal", value: "normal" }, { label: "Reverse", value: "reverse" }]
                    current: Rankings.direction
                    onPicked: value => Rankings.direction = value
                }
            }

            Text {
                Layout.fillWidth: true
                visible: Rankings.coursesState === Rankings.Failed
                text: "Couldn't load rankings."
                color: Theme.dim
                font.pixelSize: Theme.body
                wrapMode: Text.WordWrap
            }
            PillButton {
                visible: Rankings.coursesState === Rankings.Failed
                text: "Retry"
                onClicked: Rankings.refresh()
            }

            ListView {
                id: courseList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 2
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                model: Rankings.courses
                delegate: ColumnLayout {
                    id: entry
                    required property var modelData
                    readonly property bool chosen: Rankings.course === modelData.course
                    readonly property bool hasTimes: modelData.players > 0
                    width: courseList.width - 12
                    spacing: 2

                    Text {
                        visible: entry.modelData.firstOfCup
                        Layout.topMargin: entry.modelData.course === 0 ? 0 : 12
                        Layout.bottomMargin: 2
                        text: entry.modelData.cup.toUpperCase()
                        color: Theme.faint
                        font.pixelSize: Theme.small
                        font.weight: Font.ExtraBold
                        font.letterSpacing: 0.8
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 38
                        radius: 8
                        color: entry.chosen || courseArea.containsMouse ? Theme.panel : "transparent"
                        border.color: entry.chosen ? Theme.line : "transparent"
                        Rectangle {
                            visible: entry.chosen
                            width: 3
                            radius: 2
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            anchors.margins: 6
                            color: Theme.marquee
                        }
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 14
                            anchors.rightMargin: 12
                            spacing: 10
                            Text {
                                Layout.fillWidth: true
                                text: entry.modelData.name
                                color: entry.hasTimes || entry.chosen ? Theme.chalk : Theme.dim
                                font.pixelSize: Theme.body + 1
                                font.weight: entry.hasTimes ? Font.ExtraBold : Font.Normal
                                elide: Text.ElideRight
                            }
                            Text {
                                text: entry.hasTimes
                                      ? entry.modelData.record + " · " + entry.modelData.players
                                        + (entry.modelData.players === 1 ? " player" : " players")
                                      : Rankings.coursesState === Rankings.Ready ? "No times yet" : ""
                                color: entry.hasTimes ? Theme.dim : Theme.faint
                                font.pixelSize: Theme.small
                            }
                        }
                        MouseArea {
                            id: courseArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: Rankings.course = entry.modelData.course
                        }
                    }
                }
            }
        }

        // Right: the chosen course's board.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Text {
                        Layout.fillWidth: true
                        text: Rankings.course < 0 ? "Rankings" : Rankings.courseName
                        color: Theme.chalk
                        font.pixelSize: Theme.heading
                        font.weight: Font.ExtraBold
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        text: Rankings.chartLabel
                        visible: text.length > 0
                        color: Theme.dim
                        font.pixelSize: Theme.body
                    }
                }
                PillButton {
                    text: "Refresh"
                    enabled: Rankings.coursesState !== Rankings.Loading
                    onClicked: Rankings.refresh()
                }
                PillButton {
                    text: "Website"
                    onClicked: Launcher.openLink(Rankings.webPage())
                }
            }

            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: {
                    if (Rankings.course < 0)
                        return Rankings.coursesState === Rankings.Loading ? "Loading…" : ""
                    switch (Rankings.boardState) {
                    case Rankings.Loading: return "Loading…"
                    case Rankings.Failed: return "Couldn't load the times."
                    case Rankings.Ready:
                        return Rankings.entries.length === 0 ? "No times yet." : ""
                    default: return ""
                    }
                }
                color: Theme.dim
                font.pixelSize: Theme.body
                wrapMode: Text.WordWrap
                lineHeight: 1.2
            }

            // The board.
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: Rankings.entries.length > 0
                spacing: 0

                BoardRow {
                    Layout.fillWidth: true
                    heading: true
                    karts: Rankings.karts
                    rank: "#"
                    player: "Player"
                    character: "Character"
                    kart: "Kart"
                    time: "Time"
                    date: "Set"
                }
                ListView {
                    id: board
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    model: Rankings.entries
                    delegate: BoardRow {
                        required property var modelData
                        width: board.width - 12
                        karts: Rankings.karts
                        first: modelData.rank === 1
                        rank: String(modelData.rank)
                        player: modelData.player
                        card: modelData.card
                        character: modelData.character
                        kart: modelData.kart
                        time: modelData.time
                        date: modelData.date
                    }
                }
            }
        }
    }

    // A choice of two or three, the selected one in marquee yellow.
    component Segmented: Rectangle {
        id: seg
        property var choices: []
        property var current
        signal picked(var value)
        implicitWidth: segRow.implicitWidth + 8
        implicitHeight: 38
        radius: 10
        color: Theme.asphaltDeep
        border.color: Theme.line
        Row {
            id: segRow
            anchors.centerIn: parent
            spacing: 4
            Repeater {
                model: seg.choices
                delegate: Rectangle {
                    id: choice
                    required property var modelData
                    readonly property bool on: seg.current === modelData.value
                    width: choiceText.implicitWidth + 28
                    height: 30
                    radius: 7
                    color: on ? Theme.marquee : choiceArea.containsMouse ? Theme.panel : "transparent"
                    Text {
                        id: choiceText
                        anchors.centerIn: parent
                        text: choice.modelData.label
                        color: choice.on ? Theme.inkOnMarquee : Theme.dim
                        font.pixelSize: Theme.body
                        font.weight: Font.ExtraBold
                    }
                    MouseArea {
                        id: choiceArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: seg.picked(choice.modelData.value)
                    }
                }
            }
        }
    }

    // A line of the board, or its heading.
    component BoardRow: Item {
        id: row
        property bool heading: false
        property bool first: false
        property bool karts: true  // a Kart column (GP 1's times don't say)
        property string rank
        property string player
        property string card
        property string character
        property string kart
        property string time
        property string date
        implicitHeight: heading ? 30 : 42

        Rectangle {
            visible: !row.heading
            anchors.top: parent.top
            width: parent.width
            height: 1
            color: Theme.line
        }
        RowLayout {
            anchors.fill: parent
            spacing: 14
            Text {
                Layout.preferredWidth: 34
                text: row.rank
                color: row.heading ? Theme.faint : row.first ? Theme.marquee : Theme.dim
                font.pixelSize: row.heading ? Theme.small : Theme.body + 1
                font.weight: row.heading || row.first ? Font.ExtraBold : Font.Normal
            }
            Text {
                Layout.fillWidth: true
                text: row.player
                color: row.heading ? Theme.faint : Theme.chalk
                font.pixelSize: row.heading ? Theme.small : Theme.body + 1
                font.weight: Font.ExtraBold
                elide: Text.ElideRight
                ToolTip.visible: playerArea.containsMouse && row.card.length > 0
                ToolTip.text: "Mario Card: " + row.card
                MouseArea {
                    id: playerArea
                    anchors.fill: parent
                    hoverEnabled: !row.heading
                    acceptedButtons: Qt.NoButton
                }
            }
            Text {
                Layout.preferredWidth: 120
                text: row.character
                color: row.heading ? Theme.faint : Theme.dim
                font.pixelSize: row.heading ? Theme.small : Theme.body + 1
                font.weight: row.heading ? Font.ExtraBold : Font.Normal
                elide: Text.ElideRight
            }
            Text {
                visible: row.karts
                Layout.preferredWidth: 90
                text: row.kart
                color: row.heading ? Theme.faint : Theme.dim
                font.pixelSize: row.heading ? Theme.small : Theme.body + 1
                font.weight: row.heading ? Font.ExtraBold : Font.Normal
                elide: Text.ElideRight
            }
            Text {
                Layout.preferredWidth: 86
                horizontalAlignment: Text.AlignRight
                text: row.time
                color: row.heading ? Theme.faint : Theme.chalk
                font.pixelSize: row.heading ? Theme.small : Theme.body + 1
                font.weight: Font.ExtraBold
                font.features: { "tnum": 1 }
            }
            Text {
                Layout.preferredWidth: 100
                text: row.date
                color: row.heading ? Theme.faint : Theme.dim
                font.pixelSize: row.heading ? Theme.small : Theme.body
                font.weight: row.heading ? Font.ExtraBold : Font.Normal
            }
        }
    }
}
