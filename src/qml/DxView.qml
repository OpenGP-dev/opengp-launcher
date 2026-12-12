import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

// Mario Kart Arcade GP DX: not OpenGP's (it is not a Triforce game), so why,
// and how people play it otherwise: Arcade GDX, which the launcher starts when
// the player has it (ArcadeGdx), and TeknoParrot. Nothing here downloads or
// adds anything.
Item {
    id: dx
    property real noticeSpace  // the update notice's, at the top right (Main.qml)

    ScrollView {
        id: scroll
        anchors.fill: parent
        anchors.topMargin: 36
        anchors.bottomMargin: 24
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            id: column
            x: 48
            width: Math.min(scroll.availableWidth - 96, 860)
            spacing: 20

            Text {
                Layout.fillWidth: true
                // Clear of the update notice, where the page is too narrow for both.
                Layout.rightMargin: Math.max(0, column.width + 96 + dx.noticeSpace - scroll.availableWidth)
                text: "Mario Kart Arcade GP DX"
                color: Theme.chalk
                font.pixelSize: Theme.display + 6
                font.weight: Font.ExtraBold
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: "OpenGP doesn't play GP DX. GP 1 and GP 2 are Triforce games; GP DX runs on a "
                      + "Windows PC (Namco System ES3), so it needs a loader, not a port."
                color: Theme.chalk
                font.pixelSize: Theme.lead + 1
                lineHeight: 1.25
                wrapMode: Text.WordWrap
            }

            Card {
                title: "Play it with Arcade GDX"
                tag: "Linux tested, Windows experimental"
                byline: "Arcade GDX by MrPinguimBr"
                body: "A loader that runs the game's own program and stands in for the cabinet's hardware, "
                      + "with offline Banapass cards that keep your progress, controls in a window and the "
                      + "English fan translation. It needs version **1.18.16** of the game (Japan, 2018-12-18).\n\n"
                      + "On Linux it runs the game with Wine: install **Wine**, **winetricks** and **cabextract** "
                      + "first. Without Wine it uses a Proton from Steam, but it still needs cabextract, which "
                      + "SteamOS doesn't have."
                links: [
                    { label: "Arcade GDX releases", url: "https://github.com/MrPinguimBr/Arcade-GDX/releases" },
                    { label: "Arcade GDX on RecompLauncher", url: "https://recomplauncher.com/game/arcade-gdx" }
                ]

                // The player's copy. Arcade GDX has no Mac version.
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    visible: Qt.platform.os !== "osx"
                    spacing: 10

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 1
                        color: Theme.line
                    }

                    // Not pointed at it yet.
                    RowLayout {
                        Layout.fillWidth: true
                        visible: ArcadeGdx.state === ArcadeGdx.None
                        spacing: 14
                        PillButton {
                            text: "I have Arcade GDX"
                            onClicked: programDialog.open()
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "Download and unpack it first, then choose "
                                  + (Qt.platform.os === "windows" ? "ArcadeGDX.exe." : "ArcadeGDX.sh or the .AppImage.")
                            color: Theme.dim
                            font.pixelSize: Theme.small
                            wrapMode: Text.WordWrap
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: ArcadeGdx.state === ArcadeGdx.Checking
                        text: "Checking " + dx.fileName(ArcadeGdx.program) + "…"
                        color: Theme.dim
                        font.pixelSize: Theme.body
                        wrapMode: Text.WordWrap
                    }

                    // Found: play it, or set it up.
                    ColumnLayout {
                        Layout.fillWidth: true
                        visible: ArcadeGdx.state === ArcadeGdx.Ready
                        spacing: 10
                        Text {
                            Layout.fillWidth: true
                            text: "Arcade GDX " + ArcadeGdx.version
                                  + (ArcadeGdx.running ? " is running." : "")
                            color: ArcadeGdx.running ? Theme.marquee : Theme.chalk
                            font.pixelSize: Theme.body
                            font.weight: Font.ExtraBold
                        }
                        Text {
                            Layout.fillWidth: true
                            text: ArcadeGdx.program
                            color: Theme.faint
                            font.pixelSize: Theme.small
                            elide: Text.ElideMiddle
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: 10
                            PillButton {
                                kind: "primary"
                                text: "Play"
                                enabled: !ArcadeGdx.running && Launcher.runningId.length === 0
                                onClicked: ArcadeGdx.play()
                            }
                            PillButton {
                                text: "Controls & Banapass"
                                enabled: !ArcadeGdx.running && Launcher.runningId.length === 0
                                onClicked: ArcadeGdx.configure()
                            }
                            PillButton {
                                text: "Choose another"
                                enabled: !ArcadeGdx.running
                                onClicked: programDialog.open()
                            }
                            PillButton {
                                text: "Forget it"
                                enabled: !ArcadeGdx.running
                                onClicked: ArcadeGdx.forget()
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "The first time, Play opens Arcade GDX's own window, where you choose your copy "
                                  + "of the game and it builds its game folder from it."
                            color: Theme.dim
                            font.pixelSize: Theme.small
                            wrapMode: Text.WordWrap
                        }
                    }

                    // Kept from before, but it no longer answers.
                    ColumnLayout {
                        Layout.fillWidth: true
                        visible: ArcadeGdx.state === ArcadeGdx.Problem
                        spacing: 10
                        Text {
                            Layout.fillWidth: true
                            text: ArcadeGdx.problem
                            color: Theme.red
                            font.pixelSize: Theme.body
                            wrapMode: Text.WordWrap
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: 10
                            PillButton {
                                text: "Choose it again"
                                onClicked: programDialog.open()
                            }
                            PillButton {
                                text: "Forget it"
                                onClicked: ArcadeGdx.forget()
                            }
                        }
                    }
                }
            }

            Card {
                title: "Play it with TeknoParrot"
                tag: "Windows only"
                body: "1. Install TeknoParrot, with the DirectX (June 2010) and Visual C++ runtimes.\n"
                      + "2. Add the GP DX profile for your version and choose `MK_AGP3_FINAL.exe`.\n"
                      + "3. Set up your controls.\n"
                      + "4. For Mario Cards, make a card ID in your TeknoParrot online profile. "
                      + "Press **F2** in the game to use it."
                links: [
                    { label: "TeknoParrot", url: "https://teknoparrot.com/en" },
                    { label: "GP DX on TeknoParrot", url: "https://teknoparrot.com/en/Compatibility/GameDetail/MKDX" },
                    { label: "FFBArcadePlugin", url: "https://github.com/Boomslangnz/FFBArcadePlugin" }
                ]
            }

            Card {
                title: "If it goes wrong with TeknoParrot"
                body: "- **Graphics error or a tiny window**: install the DirectX runtimes.\n"
                      + "- **Camera picture turned**: turn the camera itself."
            }

            Card {
                title: "Mac, Linux or a cabinet"
                body: "On Linux, Arcade GDX plays it (see above). There's nothing for a Mac yet: neither "
                      + "Arcade GDX nor TeknoParrot has a Mac version. Otherwise, GP DX cabinets do come up "
                      + "second-hand."
            }

            Text {
                Layout.fillWidth: true
                text: "Use a copy of a cabinet drive you own: neither OpenGP, Arcade GDX nor TeknoParrot "
                      + "includes the game."
                color: Theme.dim
                font.pixelSize: Theme.small
                wrapMode: Text.WordWrap
            }

            Item { implicitHeight: 4 }
        }
    }

    // The last part of a path, for messages.
    function fileName(path) {
        const parts = path.split(/[\\/]/)
        return parts[parts.length - 1]
    }

    FileDialog {
        id: programDialog
        title: "Choose Arcade GDX"
        nameFilters: Qt.platform.os === "windows"
                     ? ["Arcade GDX (ArcadeGDX*.exe)", "All files (*)"]
                     : ["Arcade GDX (ArcadeGDX*.sh ArcadeGDX*.AppImage)", "All files (*)"]
        onAccepted: ArcadeGdx.choose(selectedFile)
    }

    // A heading (with who made it), Markdown, the links that go with it, and
    // anything else inside it.
    component Card: Rectangle {
        id: card
        property string title
        property string tag
        property string byline
        property string body
        property var links: []
        default property alias extra: extraArea.data

        Layout.fillWidth: true
        implicitHeight: content.implicitHeight + 44
        radius: 14
        color: Qt.rgba(0.082, 0.102, 0.145, 0.78)
        border.color: Theme.line

        ColumnLayout {
            id: content
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 22
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Text {
                    Layout.fillWidth: true
                    text: card.title
                    color: Theme.chalk
                    font.pixelSize: Theme.title
                    font.weight: Font.ExtraBold
                    wrapMode: Text.WordWrap
                }
                Text {
                    visible: card.tag.length > 0
                    text: card.tag
                    color: Theme.marquee
                    font.pixelSize: Theme.small
                    font.weight: Font.ExtraBold
                }
            }
            Text {
                Layout.fillWidth: true
                Layout.topMargin: -6
                visible: card.byline.length > 0
                text: card.byline
                color: Theme.dim
                font.pixelSize: Theme.small
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: card.body
                textFormat: Text.MarkdownText
                wrapMode: Text.WordWrap
                color: "#C9D0DC"
                linkColor: Theme.blue
                font.pixelSize: Theme.body
                lineHeight: 1.25
                onLinkActivated: link => Launcher.openLink(link)
            }
            Flow {
                Layout.fillWidth: true
                Layout.topMargin: 4
                visible: card.links.length > 0
                spacing: 10
                Repeater {
                    model: card.links
                    delegate: PillButton {
                        required property var modelData
                        text: modelData.label
                        onClicked: Launcher.openLink(modelData.url)
                    }
                }
            }
            ColumnLayout {
                id: extraArea
                Layout.fillWidth: true
                visible: children.length > 0
                spacing: 10
            }
        }
    }
}
