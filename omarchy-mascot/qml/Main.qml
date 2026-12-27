import QtQuick
import QtQuick.Controls
import QtQuick.Window

Window {
    id: root
    // Keep hidden at creation so LayerShellQt attaches before the Wayland shell surface exists.
    visible: false
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.NoDropShadowWindowHint
    width: overlayController.availableGeometry.width
    height: overlayController.availableGeometry.height

    property int activeMascotIndex: -1

    function syncInputMask() {
        const rects = physicsEngine.inputRects(8)
        // Always keep the compact Arena control pill clickable.
        rects.push({
            x: Math.round(arenaPill.x),
            y: Math.round(arenaPill.y),
            width: Math.round(arenaPill.width),
            height: Math.round(arenaPill.height)
        })
        if (chatBar.open) {
            rects.push({
                x: Math.round(chatBar.x),
                y: Math.round(chatBar.y),
                width: Math.round(chatBar.width),
                height: Math.round(chatBar.height)
            })
        }
        if (storyPanel.visible) {
            rects.push({
                x: Math.round(storyPanel.x),
                y: Math.round(storyPanel.y),
                width: Math.round(storyPanel.width),
                height: Math.round(storyPanel.height)
            })
        }
        overlayController.setInputRects(rects)
    }

    function openChatFor(index, mascotId, anchorX, anchorY, mascotSize) {
        root.activeMascotIndex = index
        cliRunner.selectAgent(mascotId)
        const targetX = Math.max(12, Math.min(root.width - chatBar.width - 12,
                                              anchorX + mascotSize / 2 - chatBar.width / 2))
        const targetY = Math.max(12, anchorY - chatBar.height - 28)
        chatBar.mascotIndex = index
        chatBar.mascotId = mascotId
        chatBar.x = targetX
        chatBar.y = targetY
        if (chatBar.open) {
            chatBar.open = false
        }
        chatBar.open = true
        overlayController.chatFocused = true
        root.syncInputMask()
    }

    function closeChat() {
        chatBar.open = false
        overlayController.chatFocused = false
        root.syncInputMask()
    }

    Connections {
        target: physicsEngine
        function onInputRectsChanged() { root.syncInputMask() }
    }

    Connections {
        target: chatBar
        function onHeightChanged() {
            if (chatBar.open) {
                chatBar.y = Math.max(12, Math.min(root.height - chatBar.height - 12, chatBar.y))
                root.syncInputMask()
            }
        }
    }

    // Compact top-right Arena pill (zero-token local battle toggle + reset HP).
    Rectangle {
        id: arenaPill
        x: root.width - width - 16
        y: 16
        height: 32
        width: pillRow.implicitWidth + 16
        radius: 16
        color: themeLoader.surface
        border.color: arenaEngine.arenaActive ? "#ff5566" : themeLoader.border
        border.width: 1
        opacity: 0.92

        Row {
            id: pillRow
            anchors.centerIn: parent
            spacing: 6

            Button {
                text: arenaEngine.arenaActive ? "⚔ Arena ON" : "Peaceful"
                flat: true
                implicitHeight: 24
                font.pixelSize: 11
                onClicked: arenaEngine.toggleArena()
            }

            Button {
                text: "Teams"
                flat: true
                implicitHeight: 24
                font.pixelSize: 11
                onClicked: arenaEngine.splitTwoTeams()
            }

            Button {
                text: physicsEngine.gravityScale < 0.5 ? "🪐 Low-G" : "🌍 1G"
                flat: true
                implicitHeight: 24
                font.pixelSize: 11
                onClicked: physicsEngine.toggleLowGravity()
            }

            Button {
                text: "💥"
                flat: true
                implicitHeight: 24
                implicitWidth: 24
                font.pixelSize: 11
                onClicked: physicsEngine.triggerShockwave(root.width * 0.6, root.height - 60)
            }

            Button {
                text: "📖 Story"
                flat: true
                implicitHeight: 24
                font.pixelSize: 11
                onClicked: {
                    storyPanel.visible = !storyPanel.visible
                    overlayController.chatFocused = storyPanel.visible || chatBar.open
                    root.syncInputMask()
                }
            }

            Button {
                text: "↺"
                flat: true
                implicitHeight: 24
                implicitWidth: 24
                font.pixelSize: 12
                visible: arenaEngine.arenaActive || arenaEngine.bossRaidActive
                onClicked: {
                    arenaEngine.stopBossRaid()
                    arenaEngine.resetAll()
                }
            }

            Button {
                text: "✕"
                flat: true
                implicitHeight: 24
                implicitWidth: 24
                font.pixelSize: 11
                ToolTip.visible: hovered
                ToolTip.text: "Quit Omarchy Agent Mascots"
                onClicked: Qt.quit()
            }
        }
    }

    // Live zero-token trash-talk ticker below the Arena pill.
    Rectangle {
        visible: arenaEngine.arenaActive && arenaEngine.lastQuip.length > 0
        x: root.width - width - 16
        y: arenaPill.y + arenaPill.height + 6
        height: 24
        width: Math.min(360, quipText.implicitWidth + 18)
        radius: 10
        color: themeLoader.surface
        border.color: themeLoader.border
        border.width: 1
        opacity: 0.9

        Text {
            id: quipText
            anchors.centerIn: parent
            width: Math.min(340, implicitWidth)
            elide: Text.ElideRight
            text: arenaEngine.lastQuip
            color: themeLoader.foreground
            font.pixelSize: 11
        }
    }

    // Shockwave visual ring.
    Rectangle {
        id: shockwaveRing
        property real ringSize: 0
        visible: opacity > 0.02
        width: ringSize
        height: ringSize
        radius: ringSize / 2
        color: "transparent"
        border.color: "#38BDF8"
        border.width: 3
        opacity: 0

        Connections {
            target: physicsEngine
            function onShockwaveTriggered(cx, cy) {
                shockwaveRing.x = cx - shockwaveRing.width / 2
                shockwaveRing.y = cy - shockwaveRing.height / 2
                shockAnim.restart()
            }
        }

        ParallelAnimation {
            id: shockAnim
            NumberAnimation {
                target: shockwaveRing
                property: "ringSize"
                from: 20; to: 520; duration: 420
                easing.type: Easing.OutCubic
                onRunningChanged: {
                    shockwaveRing.x = shockwaveRing.x
                }
            }
            NumberAnimation {
                target: shockwaveRing
                property: "opacity"
                from: 0.9; to: 0.0; duration: 420
            }
        }
    }

    // Active projectiles, Thor-style jagged lightning, Iron Man repulsor beams & slam shockrings.
    Canvas {
        id: vfxCanvas
        anchors.fill: parent
        visible: arenaEngine.projectiles.length > 0

        Connections {
            target: arenaEngine
            function onVisualChanged() {
                if (arenaEngine.projectiles.length > 0) {
                    vfxCanvas.requestPaint()
                }
            }
        }

        onPaint: {
            const ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            const items = arenaEngine.projectiles
            for (let i = 0; i < items.length; ++i) {
                const p = items[i]
                if (p.vfxKind === "lightning") {
                    // Outer electric halo + bright white jagged core from sky to target.
                    const segs = 9
                    const pts = []
                    for (let s = 0; s <= segs; ++s) {
                        const t = s / segs
                        const jx = (s === 0 || s === segs) ? 0 : (Math.sin(s * 17.3 + p.endX) * 26)
                        pts.push([p.x + (p.endX - p.x) * t + jx, p.y + (p.endY - p.y) * t])
                    }
                    ctx.beginPath()
                    ctx.moveTo(pts[0][0], pts[0][1])
                    for (let s = 1; s < pts.length; ++s) ctx.lineTo(pts[s][0], pts[s][1])
                    ctx.strokeStyle = p.color
                    ctx.lineWidth = 14
                    ctx.globalAlpha = 0.55
                    ctx.stroke()
                    ctx.strokeStyle = "#ffffff"
                    ctx.lineWidth = 4
                    ctx.globalAlpha = 1.0
                    ctx.stroke()
                    // Impact flash circle
                    ctx.beginPath()
                    ctx.arc(p.endX, p.endY, 34, 0, Math.PI * 2)
                    ctx.fillStyle = p.color
                    ctx.globalAlpha = 0.35
                    ctx.fill()
                    ctx.globalAlpha = 1.0
                } else if (p.vfxKind === "repulsor") {
                    // Iron Man style bright orange/gold outer beam + hot white core.
                    ctx.beginPath()
                    ctx.moveTo(p.x, p.y)
                    ctx.lineTo(p.endX, p.endY)
                    ctx.strokeStyle = p.color
                    ctx.lineWidth = 18
                    ctx.globalAlpha = 0.5
                    ctx.stroke()
                    ctx.strokeStyle = "#FFF7ED"
                    ctx.lineWidth = 6
                    ctx.globalAlpha = 1.0
                    ctx.stroke()
                    ctx.beginPath()
                    ctx.arc(p.endX, p.endY, 26, 0, Math.PI * 2)
                    ctx.fillStyle = p.color
                    ctx.globalAlpha = 0.55
                    ctx.fill()
                    ctx.globalAlpha = 1.0
                } else if (p.vfxKind === "ring") {
                    ctx.beginPath()
                    ctx.ellipse(p.x - 58, p.y - 14, 116, 28)
                    ctx.strokeStyle = p.color
                    ctx.lineWidth = 5
                    ctx.globalAlpha = 0.85
                    ctx.stroke()
                    ctx.globalAlpha = 1.0
                } else {
                    ctx.beginPath()
                    ctx.arc(p.x, p.y, 11, 0, Math.PI * 2)
                    ctx.fillStyle = p.color
                    ctx.globalAlpha = 0.45
                    ctx.fill()
                    ctx.beginPath()
                    ctx.arc(p.x, p.y, 6, 0, Math.PI * 2)
                    ctx.fillStyle = "#ffffff"
                    ctx.globalAlpha = 1.0
                    ctx.fill()
                }
            }
        }
    }

    // Sub-agents (mini Haiku scouts, Astra drone, Bunny coordinator).
    Repeater {
        model: arenaEngine.subAgents
        delegate: Rectangle {
            required property var modelData
            x: modelData.x - width / 2
            y: modelData.y - height / 2
            width: modelData.kind === "astra_drone" ? 18 : 14
            height: width
            radius: modelData.kind === "haiku" ? 3 : width / 2
            color: modelData.color
            border.color: "#ffffff"
            border.width: 1
            opacity: 0.92
        }
    }

    // Single-box 3-Act Story Director panel (no Civil War / Betrayal presets) + scrollable Story Log.
    Rectangle {
        id: storyPanel
        visible: false
        x: root.width - width - 16
        y: arenaPill.y + arenaPill.height + 36
        width: 320
        height: storyCol.implicitHeight + 20
        radius: 12
        color: themeLoader.surface
        border.color: themeLoader.border
        border.width: 1

        Column {
            id: storyCol
            anchors.fill: parent
            anchors.margins: 10
            spacing: 6

            Row {
                width: parent.width
                spacing: 6
                Text {
                    text: arenaEngine.storyActName + " · 0 Tokens"
                    color: themeLoader.foreground
                    font.bold: true
                    font.pixelSize: 12
                }
            }

            TextField {
                id: storyInput
                width: parent.width
                placeholderText: "Type your story (e.g. who broke prod)"
                text: arenaEngine.storyTopic
                color: themeLoader.foreground
                font.pixelSize: 11
                onAccepted: {
                    arenaEngine.startStory(storyInput.text)
                }
            }

            Row {
                spacing: 6
                Button {
                    text: "Start Story"
                    implicitHeight: 24; font.pixelSize: 10
                    onClicked: {
                        arenaEngine.startStory(storyInput.text)
                    }
                }
                Button {
                    text: "Close"
                    implicitHeight: 24; font.pixelSize: 10
                    onClicked: {
                        storyPanel.visible = false
                        overlayController.chatFocused = chatBar.open
                        root.syncInputMask()
                    }
                }
            }

            // Scrollable Story Log showing the full multi-turn argument.
            Rectangle {
                width: parent.width
                height: 110
                radius: 6
                color: themeLoader.background
                border.color: themeLoader.border
                border.width: 1
                clip: true

                ListView {
                    id: storyLogView
                    anchors.fill: parent
                    anchors.margins: 6
                    model: arenaEngine.storyLog
                    clip: true
                    onCountChanged: positionViewAtEnd()
                    delegate: Text {
                        required property string modelData
                        width: storyLogView.width
                        wrapMode: Text.WordWrap
                        text: modelData
                        color: themeLoader.foreground
                        font.pixelSize: 10
                    }
                }
            }
        }
    }

    Repeater {
        model: physicsEngine
        delegate: MascotBalloon {
            onClickedMascot: function (idx, id, px, py, sz) {
                if (chatBar.open && root.activeMascotIndex === idx) {
                    root.closeChat()
                } else {
                    root.openChatFor(idx, id, px, py, sz)
                }
            }
        }
    }

    // Floating damage / ability / KO popups.
    Repeater {
        model: arenaEngine.popups
        delegate: Text {
            required property var modelData
            x: modelData.x - width / 2
            y: modelData.y
            text: modelData.text
            color: modelData.color
            opacity: modelData.opacity
            font.bold: true
            font.pixelSize: 12
            style: Text.Outline
            styleColor: "#11111b"
        }
    }

    ChatBar {
        id: chatBar
        open: false
        onCloseRequested: root.closeChat()
        onGeometryUpdated: root.syncInputMask()
    }

    onWidthChanged: root.syncInputMask()
    onHeightChanged: root.syncInputMask()
    Component.onCompleted: root.syncInputMask()
}
