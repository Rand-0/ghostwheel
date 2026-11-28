import QtQuick 2.13

Item
{
    id: root
    width: board_bg.width
    height: board_bg.height

    Grid
    {
        id: board_bg
        rows: 8

        Repeater
        {
            model: 64
            Rectangle
            {
                id: board_square
                width: 45
                height: width
                color: (index + Math.floor(index / 8)) % 2 ?
                           "#bf8450" : "#ffc796" // first one is dark, second is light
            }
        }
    }

    MouseArea
    {
        anchors.fill: parent
        onClicked: chess_gui.pieceSelectionCancelled()
    }
}
