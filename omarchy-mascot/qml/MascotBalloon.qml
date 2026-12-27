import QtQuick

Item {
    id: root

    required property int index
    required property string mascotId
    required property string name
    required property real posX
    required property real posY
    required property real size
    required property real squashX
    required property real squashY
    required property real tiltDeg
    required property real hurtIntensity
    required property bool grabbed

    signal clickedMascot(int idx, string id, real px, real py, real sz)

    x: posX
    y: posY
    width: size
    height: size

    property real pressX: 0
    property real pressY: 0
    property bool dragging: false
    property bool hovered: false
    readonly property real dragThresholdPx: 6.0

    // Bound to arenaEngine.revision so QML updates reactively on HP/KO/Team changes.
    readonly property int arenaRev: arenaEngine.revision
    readonly property int hpVal: (arenaRev >= 0) ? arenaEngine.hp(root.index) : 100
    readonly property int maxHpVal: Math.max(1, (arenaRev >= 0) ? arenaEngine.maxHp(root.index) : 100)
    readonly property bool koState: (arenaRev >= 0) ? arenaEngine.isKo(root.index) : false
    readonly property bool shieldState: (arenaRev >= 0) ? arenaEngine.isShielded(root.index) : false
    readonly property bool stunState: (arenaRev >= 0) ? arenaEngine.isStunned(root.index) : false
    readonly property bool grilledState: (arenaRev >= 0) ? arenaEngine.isGrilled(root.index) : false
    readonly property bool fusionState: (arenaRev >= 0) ? arenaEngine.isFusionLinked(root.index) : false
    readonly property real koLeft: (arenaRev >= 0) ? arenaEngine.koSecondsLeft(root.index) : 0
    readonly property int teamVal: (arenaRev >= 0) ? arenaEngine.teamId(root.index) : 0
    readonly property string speechText: (arenaRev >= 0) ? arenaEngine.speechBubbleFor(root.index) : ""

    function teamColor(tid) {
        if (tid === 1) return "#38BDF8"
        if (tid === 2) return "#FF5566"
        if (tid === 3) return "#22C55E"
        return "transparent"
    }

    transform: [
        Scale {
            origin.x: root.width / 2
            origin.y: root.height
            xScale: root.koState ? 1.12 : root.squashX
            yScale: root.koState ? 0.68 : root.squashY
        },
        Rotation {
            origin.x: root.width / 2
            origin.y: root.height / 2
            angle: root.koState ? 12 : root.tiltDeg
        }
    ]

    // Team ring under feet when assigned to a team.
    Rectangle {
        visible: root.teamVal > 0
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: -4
        width: root.size * 0.86
        height: 10
        radius: 5
        color: "transparent"
        border.color: root.teamColor(root.teamVal)
        border.width: 2
        opacity: 0.9
    }

    // Comic speech bubble for live story rivalry lines (zero tokens).
    Rectangle {
        visible: root.speechText.length > 0
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.top
        anchors.bottomMargin: 16
        radius: 8
        color: "#1e1e2e"
        border.color: "#f5e0dc"
        border.width: 1
        width: Math.min(200, bubbleLabel.implicitWidth + 14)
        height: bubbleLabel.implicitHeight + 8

        Text {
            id: bubbleLabel
            anchors.centerIn: parent
            width: Math.min(184, implicitWidth)
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            text: root.speechText
            color: "#cdd6f4"
            font.pixelSize: 10
        }
    }

    // Thin floating HP bar above mascot (visible in Arena mode, damaged, or hovered).
    Item {
        visible: arenaEngine.arenaActive || root.hpVal < root.maxHpVal || root.hovered
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.top
        anchors.bottomMargin: 4
        width: root.size * 0.82
        height: 6

        Rectangle {
            anchors.fill: parent
            radius: 3
            color: "#11111b"
            border.color: "#45475a"
            border.width: 1
        }
        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.margins: 1
            radius: 2
            width: Math.max(0, (parent.width - 2) * (root.hpVal / root.maxHpVal))
            color: root.koState ? "#ff4455"
                                : ((root.hpVal / root.maxHpVal) > 0.45 ? "#22C55E" : "#F59E0B")
        }
    }

    Image {
        id: pillowImage
        anchors.fill: parent
        source: "image://mascot/" + root.mascotId + (root.koState ? "_ko"
                                                                  : (root.hurtIntensity > 0.15 ? "_hurt" : ""))
        sourceSize.width: Math.min(512, Math.round(root.size * Screen.devicePixelRatio))
        sourceSize.height: Math.min(512, Math.round(root.size * Screen.devicePixelRatio))
        smooth: true
        mipmap: true
        cache: true
        opacity: root.koState ? 0.65 : 1.0
    }

    // Active defensive energy shield dome (cuts damage & knockback by 50%).
    Rectangle {
        visible: root.shieldState && !root.koState
        anchors.centerIn: parent
        width: root.size * 1.18
        height: root.size * 1.18
        radius: width * 0.5
        color: "#38BDF8"
        opacity: 0.22
        border.color: "#7DD3FC"
        border.width: 2
    }

    // Breakpoint freeze / Lip Gloss stun ring.
    Rectangle {
        visible: root.stunState && !root.koState
        anchors.centerIn: parent
        width: root.size * 1.08
        height: root.size * 1.08
        radius: 10
        color: "#67E8F9"
        opacity: 0.24
        border.color: "#ECFEFF"
        border.width: 2
    }

    // Fusion / Grilled tiny corner status pill.
    Rectangle {
        visible: (root.fusionState || root.grilledState) && !root.koState
        anchors.right: parent.right
        anchors.top: parent.top
        radius: 4
        color: root.fusionState ? "#22C55E" : "#84CC16"
        width: statusBadgeText.implicitWidth + 6
        height: 14
        Text {
            id: statusBadgeText
            anchors.centerIn: parent
            text: root.fusionState ? "+25%" : "-30%"
            color: "#11111b"
            font.bold: true
            font.pixelSize: 8
        }
    }

    // Hurt impact feedback without drawing a square box around custom silhouettes.
    Image {
        anchors.fill: parent
        source: pillowImage.source
        sourceSize: pillowImage.sourceSize
        opacity: root.hurtIntensity * 0.35
        visible: opacity > 0.01 && !root.koState
        scale: 1.0 + root.hurtIntensity * 0.06
    }

    // KO badge with X eyes & 10s revive countdown.
    Rectangle {
        visible: root.koState
        anchors.centerIn: parent
        radius: 6
        color: "#11111b"
        border.color: "#ff4455"
        border.width: 1
        opacity: 0.9
        width: koLabel.implicitWidth + 12
        height: 22

        Text {
            id: koLabel
            anchors.centerIn: parent
            text: "X_X  " + Math.ceil(root.koLeft) + "s"
            color: "#ff6677"
            font.bold: true
            font.pixelSize: 11
        }
    }

    MouseArea {
        id: pointerArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.grabbed ? Qt.ClosedHandCursor : Qt.OpenHandCursor

        onEntered: root.hovered = true
        onExited: root.hovered = false

        onPressed: function (mouse) {
            const globalPt = mapToItem(null, mouse.x, mouse.y)
            root.pressX = globalPt.x
            root.pressY = globalPt.y
            root.dragging = false
            physicsEngine.grabMascot(root.index, globalPt.x, globalPt.y)
        }

        onPositionChanged: function (mouse) {
            if (!pressed) {
                return
            }
            const globalPt = mapToItem(null, mouse.x, mouse.y)
            const dx = globalPt.x - root.pressX
            const dy = globalPt.y - root.pressY
            if (!root.dragging && Math.hypot(dx, dy) >= root.dragThresholdPx) {
                root.dragging = true
            }
            physicsEngine.dragMascot(root.index, globalPt.x, globalPt.y)
        }

        onReleased: {
            physicsEngine.releaseMascot(root.index)
            if (!root.dragging) {
                root.clickedMascot(root.index, root.mascotId, root.posX, root.posY, root.size)
            }
            root.dragging = false
        }

        onCanceled: {
            physicsEngine.releaseMascot(root.index)
            root.dragging = false
        }
    }
}
