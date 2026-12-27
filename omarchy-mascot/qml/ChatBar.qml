import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import OmarchyMascot 1.0

Rectangle {
    id: root

    property bool open: false
    property int mascotIndex: -1
    property string mascotId: ""
    property string activeTab: "terminal" // "terminal" | "arena"
    property bool editingCwd: false

    signal closeRequested()
    signal geometryUpdated()

    readonly property int arenaRev: arenaEngine.revision
    readonly property int currentTeam: (arenaRev >= 0 && mascotIndex >= 0)
                                           ? arenaEngine.teamId(mascotIndex) : 0
    readonly property var currentAbilities: (arenaRev >= 0 && mascotIndex >= 0)
                                                ? arenaEngine.abilitiesFor(mascotIndex) : []
    readonly property string currentOrigin: (arenaRev >= 0 && mascotIndex >= 0)
                                                ? arenaEngine.originFor(mascotIndex) : ""

    width: 640
    height: 420
    radius: 12
    color: "#11111b"
    border.color: themeLoader.border
    border.width: 1
    visible: open
    clip: true

    function startEmbeddedCli() {
        const prog = cliRunner.activeLaunchProgram()
        if (prog.length === 0) {
            return
        }
        ptyTerm.startCommand(prog, cliRunner.activeLaunchArgs(), cliRunner.activeCwd,
                             cliRunner.loginPath())
        ptyTerm.forceActiveFocus()
    }

    function shortCwd(path) {
        if (!path || path.length === 0) return "~"
        const parts = path.split("/").filter(function (s) { return s.length > 0 })
        if (parts.length <= 2) return path
        return "…/" + parts.slice(-2).join("/")
    }

    // Flat minimal pill button helper.
    component FlatBtn: Rectangle {
        id: fb
        property string label: ""
        property bool active: false
        property bool enabledBtn: true
        property color accentBg: themeLoader.accent
        signal clicked()

        implicitHeight: 24
        implicitWidth: fbTxt.implicitWidth + 14
        radius: 6
        color: active ? Qt.rgba(accentBg.r, accentBg.g, accentBg.b, 0.22)
                      : (fbMa.containsMouse && enabledBtn ? "#26263a" : "transparent")
        border.color: active ? accentBg : "transparent"
        border.width: active ? 1 : 0
        opacity: enabledBtn ? 1.0 : 0.45

        Text {
            id: fbTxt
            anchors.centerIn: parent
            text: fb.label
            color: fb.active ? "#ffffff" : themeLoader.foreground
            font.family: "JetBrainsMono Nerd Font, monospace"
            font.pixelSize: 11
            font.bold: fb.active
        }

        MouseArea {
            id: fbMa
            anchors.fill: parent
            hoverEnabled: true
            enabled: fb.enabledBtn
            cursorShape: Qt.PointingHandCursor
            onClicked: fb.clicked()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Compact Omarchy terminal title bar (drag here to move window).
        Rectangle {
            id: headerBar
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            color: themeLoader.surface
            radius: 12

            // Square off bottom corners of header.
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 12
                color: parent.color
            }

            // Drag handle across header background.
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeAllCursor
                property real startX: 0
                property real startY: 0
                onPressed: function (m) { startX = m.x; startY = m.y }
                onPositionChanged: function (m) {
                    if (!pressed) return
                    root.x = Math.max(8, Math.min(root.parent.width - root.width - 8,
                                                  root.x + (m.x - startX)))
                    root.y = Math.max(8, Math.min(root.parent.height - root.height - 8,
                                                  root.y + (m.y - startY)))
                    root.geometryUpdated()
                }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 8
                spacing: 8

                Image {
                    source: root.mascotId.length > 0 ? ("image://mascot/" + root.mascotId) : ""
                    Layout.preferredWidth: 20
                    Layout.preferredHeight: 20
                    smooth: true
                }

                Text {
                    text: cliRunner.activeAgentName
                    color: themeLoader.foreground
                    font.family: "JetBrainsMono Nerd Font, monospace"
                    font.bold: true
                    font.pixelSize: 12
                }

                // Live status dot.
                Rectangle {
                    width: 7
                    height: 7
                    radius: 4
                    color: ptyTerm.running ? "#22C55E" : "#6c7086"
                }

                // Clickable cwd breadcrumb (inline edit on click).
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 24
                    radius: 6
                    color: root.editingCwd ? "#11111b" : "transparent"
                    border.color: root.editingCwd ? themeLoader.accent : "transparent"
                    border.width: 1

                    Text {
                        visible: !root.editingCwd
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 6
                        elide: Text.ElideMiddle
                        text: root.shortCwd(cliRunner.activeCwd)
                        color: "#9399b2"
                        font.family: "JetBrainsMono Nerd Font, monospace"
                        font.pixelSize: 11

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                cwdInput.text = cliRunner.activeCwd
                                root.editingCwd = true
                                cwdInput.forceActiveFocus()
                            }
                        }
                    }

                    TextInput {
                        id: cwdInput
                        visible: root.editingCwd
                        anchors.fill: parent
                        anchors.leftMargin: 6
                        anchors.rightMargin: 6
                        verticalAlignment: TextInput.AlignVCenter
                        color: themeLoader.foreground
                        font.family: "JetBrainsMono Nerd Font, monospace"
                        font.pixelSize: 11
                        clip: true
                        onAccepted: {
                            cliRunner.activeCwd = text
                            root.editingCwd = false
                            root.startEmbeddedCli()
                        }
                        Keys.onEscapePressed: root.editingCwd = false
                    }
                }

                // Segmented Terminal | Arena mode toggle.
                Rectangle {
                    radius: 7
                    color: "#11111b"
                    border.color: themeLoader.border
                    border.width: 1
                    implicitHeight: 26
                    implicitWidth: tabRow.implicitWidth + 4

                    Row {
                        id: tabRow
                        anchors.centerIn: parent
                        spacing: 2

                        FlatBtn {
                            label: "Terminal"
                            active: root.activeTab === "terminal"
                            onClicked: {
                                root.activeTab = "terminal"
                                ptyTerm.forceActiveFocus()
                            }
                        }
                        FlatBtn {
                            label: "Arena"
                            active: root.activeTab === "arena"
                            onClicked: root.activeTab = "arena"
                        }
                    }
                }

                FlatBtn {
                    label: "↗"
                    onClicked: {
                        ptyTerm.stop()
                        cliRunner.openInTerminal()
                    }
                }

                FlatBtn {
                    label: "✕"
                    onClicked: {
                        ptyTerm.stop()
                        root.closeRequested()
                    }
                }
            }
        }

        // Hairline divider.
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: themeLoader.border
            opacity: 0.6
        }

        // TAB 1: True Embedded Terminal (forkpty + libvterm).
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.activeTab === "terminal"

            PtyTerminal {
                id: ptyTerm
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: termFooter.top
                backgroundColor: "#11111b"
                foregroundColor: themeLoader.foreground
                accentColor: themeLoader.accent
            }

            // Minimal bottom micro-bar (terminal actions + dimensions).
            Rectangle {
                id: termFooter
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 28
                color: "#181825"

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    height: 1
                    color: themeLoader.border
                    opacity: 0.45
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 22
                    spacing: 6

                    Text {
                        text: ptyTerm.running
                                  ? ("PTY · " + ptyTerm.cols + "×" + ptyTerm.rows + " · Ctrl+Shift+C/V")
                                  : "Session ended"
                        color: "#7f849c"
                        font.family: "JetBrainsMono Nerd Font, monospace"
                        font.pixelSize: 10
                    }

                    Item { Layout.fillWidth: true }

                    FlatBtn {
                        label: "Paste"
                        enabledBtn: ptyTerm.running
                        onClicked: ptyTerm.pasteClipboard()
                    }
                    FlatBtn {
                        label: "Copy"
                        onClicked: ptyTerm.copyAllToClipboard()
                    }
                    FlatBtn {
                        label: ptyTerm.running ? "Stop" : "Restart"
                        onClicked: {
                            if (ptyTerm.running) {
                                ptyTerm.stop()
                            } else {
                                root.startEmbeddedCli()
                            }
                        }
                    }
                }
            }
        }

        // TAB 2: Clean Arena Controls (Lore, Team, Boss Raid, Zero-Token Abilities).
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.activeTab === "arena"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12

                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: root.currentOrigin.length > 0 ? root.currentOrigin
                                                        : "Zero-token local desktop fighter."
                    color: "#bac2de"
                    font.family: "JetBrainsMono Nerd Font, monospace"
                    font.pixelSize: 12
                }

                RowLayout {
                    spacing: 8
                    FlatBtn {
                        label: currentTeam === 0 ? "Team: FFA" : ("Team " + currentTeam)
                        active: currentTeam > 0
                        onClicked: if (root.mascotIndex >= 0) arenaEngine.cycleTeam(root.mascotIndex)
                    }
                    FlatBtn {
                        label: "Start Boss Raid (300 HP)"
                        accentBg: "#ff5566"
                        onClicked: if (root.mascotIndex >= 0) arenaEngine.startBossRaid(root.mascotIndex)
                    }
                }

                Text {
                    text: "Model Abilities (Local · 0 Tokens)"
                    color: "#7f849c"
                    font.family: "JetBrainsMono Nerd Font, monospace"
                    font.pixelSize: 11
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: 6

                    Repeater {
                        model: root.currentAbilities
                        delegate: FlatBtn {
                            required property var modelData
                            label: modelData.name + " (" + modelData.damage + ")"
                            active: modelData.ready
                            enabledBtn: modelData.ready && !arenaEngine.isKo(root.mascotIndex)
                            accentBg: modelData.color
                            onClicked: arenaEngine.triggerAbility(root.mascotIndex, modelData.index)
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }
    }

    // Bottom-right resize handle.
    Item {
        id: resizeHandle
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: 18
        height: 18

        Text {
            anchors.centerIn: parent
            text: "◢"
            color: "#6c7086"
            font.pixelSize: 10
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.SizeFDiagCursor
            property real startX: 0
            property real startY: 0
            property real startW: 0
            property real startH: 0
            onPressed: function (m) {
                startX = m.x; startY = m.y
                startW = root.width; startH = root.height
            }
            onPositionChanged: function (m) {
                if (!pressed) return
                root.width = Math.max(480, Math.min(960, root.width + (m.x - startX)))
                root.height = Math.max(320, Math.min(680, root.height + (m.y - startY)))
                root.geometryUpdated()
            }
        }
    }

    onOpenChanged: {
        if (open) {
            editingCwd = false
            if (activeTab === "terminal") {
                startEmbeddedCli()
            }
        } else {
            ptyTerm.stop()
        }
    }
}
