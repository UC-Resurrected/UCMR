import QtQuick

// A rounded button. kind: "primary" (yellow), "secondary" (dark), "outline" (yellow outline). enabled: false greys it
// out: dimmed, no hover, no click, skipped by the controller / keyboard focus. dimmed: true looks the same (greyed
// out, no hover) but still takes a click (a locked feature: the click asks for its password).
Rectangle {
    id: button
    property string text: ""
    property string kind: "secondary"
    property bool big: false
    property bool dimmed: false
    signal clicked()
    property string navId: ""   // controller / keyboard focus (navigator.cpp): A / Enter clicks it
    readonly property bool navTarget: button.enabled
    function navActivate() { if (button.enabled) button.clicked() }
    readonly property bool hot: mouse.containsMouse && !dimmed
    opacity: enabled && !dimmed ? 1 : 0.4
    implicitWidth: label.implicitWidth + (big ? 44 : 32)
    implicitHeight: big ? 50 : (kind === "primary" ? 40 : 34)
    radius: height / 2
    color: kind === "primary" ? (hot ? Theme.goldHi : Theme.gold)
         : kind === "outline" ? (hot ? Theme.field : "transparent")
         : (hot ? Theme.fieldHi : Theme.field)
    border.color: kind === "outline" ? Theme.gold : (kind === "primary" ? "transparent" : Theme.line)
    border.width: kind === "outline" ? 1.5 : 1
    scale: mouse.pressed && !dimmed ? 0.97 : 1
    Behavior on color { ColorAnimation { duration: 110 } }
    Behavior on scale { NumberAnimation { duration: 80 } }

    Text {
        id: label
        anchors.centerIn: parent
        text: button.text
        color: button.kind === "primary" ? Theme.ink : (button.kind === "outline" ? Theme.gold : Theme.text)
        font.family: Theme.sansSemi
        font.pixelSize: button.big || button.kind === "primary" ? Theme.fontBody : Theme.fontSmall
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: button.enabled && !button.dimmed ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: button.clicked()
    }
    FocusRing {}
}
