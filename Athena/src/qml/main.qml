import QtQuick 2.7
import QtQuick.Window 2.3
import QtQuick.Controls 1.4
import QtQuick.Controls.Styles 1.4
import QtQuick.Layouts 1.0
import QtQml 2.2
import ZSS 1.0 as ZSS
Window {
    id:roots;
    visible: true;
    width: screen.width;
    height: screen.height - 100;
//    onScreenChanged: {
//        width = screen.width;
//        height = screen.height - 100;
//        minimumHeight = height;
//        minimumWidth = width;
//        maximumHeight = height;
//        maximumWidth = width;
//    }

    minimumHeight: height;
    minimumWidth: width;
    maximumHeight: height;
    maximumWidth: width;
    color:"transparent";
//    flags:Qt.FramelessWindowHint
    flags: Qt.WA_TranslucentBackground
//    Shortcut{
//        sequence: "Ctrl+q"
//        onActivated: {
//            Qt.quit();
//        }
//    }
    property int mouse_x : 0
    property int mouse_y : 0
    property int pos_x : 0
    property int pos_y : 0
    property bool ctrlC : false;
    property bool coordination_mode_float : false;
    Shortcut{
        sequence: "esc";
        onActivated: {
            roots.coordination_mode_float = !roots.coordination_mode_float
        }
    }
    Shortcut{
        sequence: "Ctrl+c";
        onActivated: {
            interaction.setCtrlC();
            ctrlC = !ctrlC;
        }
    }
    Timer{
        id:fpsTimer;
        interval:1000;
        running:true;
        repeat:true;
        onTriggered: {
            fps.text = (interaction.getFPS()).toString() + "\n" + (interaction.getMedusaFPS(0)).toString()+ "\n" + (interaction.getMedusaFPS(1)).toString();
        }
    }
    ZSS.Interaction4Field { id : interaction }
    Row {
        spacing: 0;

        TabView{
            property int tabHeight : 20
            property int viewerWidth : 95;
            property int viewerHeight : roots.height - tabHeight;
            property int fieldWidth : (roots.height - tabHeight)*4/3;
            property int fieldHeight : roots.height - tabHeight;
            id:fields;
            width:(roots.height - fields.tabHeight)*4/3 + fields.viewerWidth;
            height:roots.height;
            currentIndex:1;
            Repeater{
                model:["Origin","Filtered B","Filtered Y"];
                Tab{
                    anchors.fill: parent;
                    title:modelData;
                    Rectangle{
                        border.color: "#555";
                        border.width: 1;
                        color:"transparent";
                        width:parent.width;
                        height:parent.height;
                        ZSS.Field{
                            property int _index:index;
                            type:_index+1;
                            draw:_index == fields.currentIndex;
                            width:fields.fieldWidth;
                            height:fields.fieldHeight;
                            anchors.right: parent.right;
                            onWidthChanged: {
                                resetSize(width,height);
                            }
                            onHeightChanged: {
                                resetSize(width,height);
                            }
                            Component.onCompleted: {
                                resetSize(width,height);
                            }
                        }
                        SideRobotViewer{
                            property int _index:index;
                            type:_index+1;
                            draw:_index == fields.currentIndex;
                            width:fields.viewerWidth;
                            height:fields.viewerHeight;
                        }
                    }
                }
            }
            style: TabViewStyle {
                frameOverlap: 0
                tabOverlap: 0
                tab: Rectangle {
                    color: styleData.selected ? "#303030" : "grey"
                    implicitWidth: fields.width/fields.count;
                    implicitHeight: 20
                    Text {
                        id: text
                        anchors.centerIn: parent
                        text: styleData.title
                        color: styleData.selected ? "#dddddd" : "black"
                    }
                }
            }
            Text{
               id : fpsWord;
               text : qsTr("FPS");
               x:parent.width - 70;
               y:5;
               color:"white";
               font.pointSize: 10;
               font.weight:  Font.Bold;
            }
            Text{
               id : fps;
               text : "0"
               x:parent.width - 30;
               y:5;
               color:"#3CC77F";
               font.pointSize: 12;
               font.weight:  Font.Bold;
            }
            Text{
                x:fields.viewerWidth + 10;
                y:5;
                visible:!coordination_mode_float;//roots.mouse_x > 0 && roots.mouse_y > 0
                color:"white";
                id:positionDisplay;
                text:qsTr("( " + roots.pos_x + " , " + roots.pos_y + " )");
                font.pointSize: 10;
                font.weight:  Font.Bold;
            }
            Text{
                x:roots.mouse_x+10;
                y:roots.mouse_y+5;
                visible:roots.mouse_x > 0 && roots.mouse_y > 0
                color:"white";
                id:positionDisplay2;
                text:qsTr("( " + roots.pos_x + " , " + roots.pos_y + " )");
                font.pointSize: 10;
//                font.weight:  Font.Bold;
            }
            Rectangle{
                visible:coordination_mode_float;
                width:fields.fieldWidth;
                height:1;
                x:fields.viewerWidth;
                y:roots.mouse_y;
            }
            Rectangle{
                visible:coordination_mode_float;
                width:1;
                height:fields.fieldHeight;
                x:roots.mouse_x;
                y:0;
            }
            MouseArea{
                anchors.fill: parent;
                width:fields.fieldWidth;
                height:fields.fieldHeight;
                hoverEnabled: true;
                acceptedButtons: Qt.NoButton;
                cursorShape:(mouseX < fields.viewerWidth || !coordination_mode_float) ? Qt.ArrowCursor : Qt.CrossCursor
                onPositionChanged: {
                    if(mouseX < fields.viewerWidth){
                        roots.mouse_x = -1
                        roots.mouse_y = -1
                        return;
                    }
                    if (roots.coordination_mode_float){
                        roots.mouse_x = mouseX
                        roots.mouse_y = mouseY
                    }else{
                        roots.mouse_x = -1
                        roots.mouse_y = -1
                    }
                    roots.pos_x = (interaction.getRealX(mouseX - fields.viewerWidth)).toString();
                    roots.pos_y = (interaction.getRealY(mouseY)).toString();
                }
                onExited: {
                    roots.mouse_x = -1
                    roots.mouse_y = -1
                }
            }
        }
        ControlBoard{
            id:controlBoard;
            width:roots.width - fields.width;
            height:parent.height;
        }
    }
}
