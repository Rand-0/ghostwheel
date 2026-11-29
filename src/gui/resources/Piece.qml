import QtQuick 2.13
// Piece.qml

// z order values in the document:
// 2 - moving pieces
// 1 - possible move highlights
// 0 - stationary pieces

Image
{   
    id: piece
    property string     type:       "pawn"
    property bool       is_black:   false
    property int        square_id:  is_black ? 76 : -13
    property bool       interactive: false // can be selected and dragged

    function mod(x, m) { return x >= 0 ? x % m : x % m + m }
    function x_binding(square_id) {return width  * (7 - mod(square_id, 8))}
    function y_binding(square_id) {return height * (7 - Math.floor(square_id / 8))}

    x: x_binding(square_id)
    y: y_binding(square_id)

    source: type + "_" + (is_black ? "black" : "white") + ".svg"

    signal animationFinished() // used for delayed removal of the object
    signal selected(int square_id)

    property int move_duration: 150

    Behavior on y
    {
        NumberAnimation
        {
            duration: move_duration
            easing.type: Easing.InQuad
            onRunningChanged:
            {
                if (running) // animation started
                {
                    piece.z = 2 // change z order so the piece appears to be sliding 'over' other pieces
                }
                else // animation ended
                {
                    piece.z = 0

                    // on removal the piece is moved off the board and only it's
                    // y coordinate is guaranteed to change
                    piece.animationFinished()
                }
            }
        }
    }

    Behavior on x
    {
        NumberAnimation
        {
            duration: move_duration
            easing.type: Easing.InQuad
            onRunningChanged:
            {
                if (running) // animation started
                {
                    piece.z = 2
                }
                else // animation ended
                {
                    piece.z = 0
                }
            }
        }
    }

    MouseArea
    {
        id: drag_area
        anchors.fill: parent
        enabled: piece.interactive
        drag.target: parent
        drag.minimumX: 0
        drag.minimumY: 0
        drag.maximumX: piece.width * 7
        drag.maximumY: piece.height * 7

        onClicked: selected(piece.square_id)
    }

    Drag.active: drag_area.drag.active
    Drag.onActiveChanged:
    {
        if (Drag.active) // drag started
        {
            selected(piece.square_id)
            piece.z = 2; // changing z order so the piece appears to be 'over'
            // other pieces, the order will be restored after the move animation
            // has finished
        }
        else // drag ended
        {
            // restore the previous binding on x and y properties
            piece.x = Qt.binding(function() {return x_binding(piece.square_id)})
            piece.y = Qt.binding(function() {return y_binding(piece.square_id)})

            // calculate the index of the square that the piece was moved onto
            var mouse_abs_pos = {}
            mouse_abs_pos.x = piece.x + drag_area.mouseX
            mouse_abs_pos.y = piece.y + drag_area.mouseY
            var new_square_id = get_square(mouse_abs_pos.x, mouse_abs_pos.y)

            chess_gui.makeMove(piece.square_id, new_square_id)
        }
    }

    function get_square(x, y)
    {
        var square_x = 7 - Math.floor(x / piece.width)
        var square_y = 7 - Math.floor(y / piece.height)
        square_x = Math.max(0, Math.min(square_x, 7))
        square_y = Math.max(0, Math.min(square_y, 7))
        return square_y * 8 + square_x
    }
}
