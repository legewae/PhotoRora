import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0

Page{
    id: editorPage

    // Не будем разрешать возвращаться обратно из страницы сессии свайпом
    backNavigation: false

    property string sessionName: ""
    // путь к текущей картинке сессии спрашиваем у C++
    property string imagePath: sessionName !== "" ? SessionManager.sessionImagePath(sessionName) : ""

    Component.onCompleted: {
        ImageController.loadImage(imagePath)
    }

    Connections {
        target: ImageController
        onImageLoadedSuccessfully: console.log("Ура победа!");
        onErrorOccurred: console.log("Ошибка загрузки изображения:", message);
    }

    Column {
        width: parent.width
        spacing: Theme.paddingLarge

        PageHeader {
            title: qsTr("Редактор")

            Button {
                id: returnBackButton
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                width: parent.width/2.5
                text: qsTr("Выйти");

                onClicked: {
                    // Базовая фича, в будущем надо сделать сохранение и выйти, пока тест
                    pageStack.pop()
                }
            }
        }

        Image {
            width: parent.width
            height: width
            fillMode: Image.PreserveAspectFit
            source:  imagePath !== "" ? "file://"+imagePath : ""
        }
    }
}
