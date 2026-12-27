import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool open: false
    property int mascotIndex: -1
    signal closeRequested()

    readonly property int arenaRev: arenaEngine.revision
    readonly property int currentTeam: (arenaRev >= 0 && mascotIndex >= 0)
                                           ? arenaEngine.teamId(mascotIndex) : 0
    readonly property var currentAbilities: (arenaRev >= 0 && mascotIndex >= 0)
                                                ? arenaEngine.abilitiesFor(mascotIndex) : []

    width: 440
    height: Math.min(520, Math.max(240, contentCol.implicitHeight + 24))
    radius: 14
    color: themeLoader.surface
    border.color: themeLoader.border
    border.width: 1
    visible: open

    Keys.onEscapePressed: root.closeRequested()

    ColumnLayout {
        id: contentCol
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        // Header: Agent name, tier badge, session badge, Close button.
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: cliRunner.activeAgentName
                color: themeLoader.foreground
                font.bold: true
                font.pixelSize: 14
            }

            Rectangle {
                radius: 4
                color: themeLoader.accent
                opacity: 0.2
                implicitWidth: tierLabel.implicitWidth + 10
                implicitHeight: 20

                Text {
                    id: tierLabel
                    anchors.centerIn: parent
                    text: "Tier " + cliRunner.activeTier
                    color: themeLoader.foreground
                    font.pixelSize: 11
                }
            }

            Text {
                text: cliRunner.activeSessionId.length > 0
                          ? ("#" + cliRunner.activeSessionId.slice(0, 8))
                          : "New"
                color: themeLoader.foreground
                opacity: 0.65
                font.pixelSize: 11
            }

            Item { Layout.fillWidth: true }

            Button {
                text: currentTeam === 0 ? "FFA" : ("Team " + currentTeam)
                implicitHeight: 24
                font.pixelSize: 10
                onClicked: if (root.mascotIndex >= 0) arenaEngine.cycleTeam(root.mascotIndex)
            }

            Button {
                text: "Boss"
                implicitHeight: 24
                font.pixelSize: 10
                onClicked: if (root.mascotIndex >= 0) arenaEngine.startBossRaid(root.mascotIndex)
            }

            Button {
                text: "×"
                flat: true
                implicitWidth: 26
                implicitHeight: 26
                onClicked: root.closeRequested()
            }
        }

        // Editable working directory chip (disabled mid-turn).
        TextField {
            id: cwdField
            Layout.fillWidth: true
            text: cliRunner.activeCwd
            enabled: !cliRunner.running
            placeholderText: "Working directory (cwd)"
            color: themeLoader.foreground
            font.pixelSize: 12
            selectByMouse: true
            background: Rectangle {
                radius: 6
                color: themeLoader.background
                border.color: cwdField.activeFocus ? themeLoader.accent : themeLoader.border
                border.width: 1
            }
            onEditingFinished: cliRunner.activeCwd = text
        }

        // Bounded scrollable output area.
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: cliRunner.outputText.length > 0 ? 180 : 48
            radius: 8
            color: themeLoader.background
            border.color: themeLoader.border
            border.width: 1
            clip: true

            Flickable {
                anchors.fill: parent
                anchors.margins: 8
                contentWidth: width
                contentHeight: outputTextItem.implicitHeight
                clip: true

                onContentHeightChanged: {
                    if (contentHeight > height) {
                        contentY = contentHeight - height
                    }
                }

                TextEdit {
                    id: outputTextItem
                    width: parent.width
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    color: themeLoader.foreground
                    font.pixelSize: 12
                    text: cliRunner.outputText.length > 0
                              ? cliRunner.outputText
                              : (cliRunner.statusText.length > 0
                                     ? cliRunner.statusText
                                     : "Ask a quick prompt, or press Open in Terminal.")
                }
            }
        }

        // Prompt input (Enter sends, Shift+Enter newline).
        TextArea {
            id: promptField
            Layout.fillWidth: true
            Layout.preferredHeight: 62
            placeholderText: "Message " + cliRunner.activeAgentName + "…"
            color: themeLoader.foreground
            font.pixelSize: 13
            wrapMode: TextEdit.Wrap
            background: Rectangle {
                radius: 8
                color: themeLoader.background
                border.color: promptField.activeFocus ? themeLoader.accent : themeLoader.border
                border.width: 1
            }

            Keys.onReturnPressed: function (event) {
                if (event.modifiers & Qt.ShiftModifier) {
                    event.accepted = false
                    return
                }
                event.accepted = true
                if (!cliRunner.running && text.trim().length > 0) {
                    cliRunner.activeCwd = cwdField.text
                    cliRunner.sendPrompt(text)
                    text = ""
                }
            }
        }

        // Zero-token local model ability buttons.
        Flow {
            Layout.fillWidth: true
            spacing: 4
            visible: root.currentAbilities.length > 0

            Repeater {
                model: root.currentAbilities
                delegate: Button {
                    required property var modelData
                    text: modelData.name
                    enabled: modelData.ready && !arenaEngine.isKo(root.mascotIndex)
                    implicitHeight: 24
                    font.pixelSize: 10
                    onClicked: arenaEngine.triggerAbility(root.mascotIndex, modelData.index)
                }
            }
        }

        // Action row: status + New / Stop / Open in Terminal / Send.
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: cliRunner.statusText
                color: themeLoader.foreground
                opacity: 0.75
                font.pixelSize: 11
            }

            Button {
                text: "New"
                enabled: !cliRunner.running
                onClicked: cliRunner.newSession()
            }

            Button {
                text: "Stop"
                visible: cliRunner.running
                onClicked: cliRunner.stop()
            }

            Button {
                text: "Open in Terminal"
                onClicked: {
                    cliRunner.activeCwd = cwdField.text
                    cliRunner.openInTerminal()
                }
            }

            Button {
                text: "Send"
                visible: !cliRunner.running
                enabled: promptField.text.trim().length > 0
                onClicked: {
                    cliRunner.activeCwd = cwdField.text
                    cliRunner.sendPrompt(promptField.text)
                    promptField.text = ""
                }
            }
        }
    }

    onOpenChanged: {
        if (open) {
            cwdField.text = cliRunner.activeCwd
            promptField.forceActiveFocus()
        }
    }
}
