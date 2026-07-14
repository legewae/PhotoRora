import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    objectName: "defaultCover"

    // sessions отсортированы по времени: [0] — самая свежая сессия
    property bool hasSession: SessionManager.sessions.length > 0
    property string latest: hasSession ? SessionManager.sessions[0] : ""

    // миниатюра последней сессии на всю обложку
    Image {
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        clip: true
        asynchronous: true
        visible: hasSession
        source: hasSession ? "file://" + SessionManager.sessionImagePath(latest) : ""
    }

    // затемнение снизу, чтобы название читалось поверх фото
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: parent.height / 2
        visible: hasSession
        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Theme.rgba("black", 0.7) }
        }
    }

    // пустое состояние: иконка + название по центру
    Column {
        anchors.centerIn: parent
        visible: !hasSession
        spacing: Theme.paddingMedium

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: Qt.resolvedUrl("../icons/PhotoRora.svg")
            width: Theme.iconSizeLarge
            height: Theme.iconSizeLarge
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "PhotoRora"
            font.pixelSize: Theme.fontSizeMedium
        }
    }

    // название поверх фото
    Label {
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: Theme.paddingMedium
        }
        visible: hasSession
        text: "PhotoRora"
        color: "white"
        font.pixelSize: Theme.fontSizeMedium
    }
}
