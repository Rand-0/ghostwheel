import QtQuick 2.0

Item
{
    id: highlight
    width: ghost.width
    height: ghost.height
    property int square_id: 0
    property int selected_square: 0
    property bool capture: false
    property bool promotion: false
    property string source: ""

    function mod(x, m) { return x >= 0 ? x % m : x % m + m }
    function x_binding(square_id) {return width  * (7 - mod(square_id, 8))}
    function y_binding(square_id) {return height * (7 - Math.floor(square_id / 8))}

    x: x_binding(square_id)
    y: y_binding(square_id)
    z: 1

    Image
    {
        id: ghost
        opacity: 0.3
        visible: !(capture || promotion)
        source: parent.source
    }

    Rectangle
    {
        id: red_frame
        width: parent.width
        height: parent.height
        visible: capture
        color: "transparent"
        border.color: "#eb8375"
        border.width: 2
        //radius: 7
    }

    MouseArea
    {
        anchors.fill: parent
        onClicked: chess_gui.makeMove(selected_square, square_id)
    }
}
