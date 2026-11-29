import QtQuick 2.13
// PromotionPicker.qml
//
// Covers the whole board and lets the player choose the promotion piece.
// Clicking anywhere outside of the strip of pieces cancels the promotion.

Item
{
    id: picker
    property int square_id: 0 // promotion square
    property bool is_black: false
    readonly property real square_size: width / 8

    anchors.fill: parent
    z: 3 // above moving pieces

    Rectangle
    {
        anchors.fill: parent
        color: "#80000000"
    }

    MouseArea
    {
        anchors.fill: parent
        onClicked: chess_gui.cancelPromotion()
    }

    Column
    {
        x: square_size * (7 - square_id % 8)
        y: is_black ? picker.height - height : 0

        Repeater
        {
            // values of ChessGame::Piece, queen is always on the promotion square
            model: is_black ? [0, 1, 2, 3] : [3, 2, 1, 0]

            Rectangle
            {
                width: square_size
                height: width
                color: "#f0f0f0"
                border.color: "#808080"

                Image
                {
                    anchors.fill: parent
                    source: ["knight", "bishop", "rook", "queen"][modelData]
                            + (is_black ? "_black" : "_white") + ".svg"
                }

                MouseArea
                {
                    anchors.fill: parent
                    onClicked: chess_gui.promote(modelData)
                }
            }
        }
    }
}
