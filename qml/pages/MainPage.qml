import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0

Page {
    id: mainPage
    allowedOrientations: Orientation.All

    SilicaListView
    {
        id: sessionsList
        anchors.fill: parent

        PullDownMenu {
            MenuItem {
                text: qsTr("Новая сессия")
                onClicked: pageStack.push(filePickerComponent)
            }
        }

        header: PageHeader {
            title: qsTr("Мои сессии")
        }

        // Пока что тестовые данные сессий
        model: ListModel {
            ListElement { title: "Портрет на природе" }
            ListElement { title: "Фото для документов" }
            ListElement { title: "Товар для объявления" }
        }

        // ШАБЛОН одной строки
        delegate: ListItem {
            Label {
                text: title // То, что мы указали в ListElement
                anchors.verticalCenter: parent.verticalCenter
                x: Theme.horizontalPageMargin
            }
        }
    }

    Component {
        id: filePickerComponent
        FilePickerPage {
            nameFilters: [ '*.jpg', '*.jpeg', '*.png' ]
            onSelectedContentPropertiesChanged: {
                // .replaceAbove вместо .push, чтобы FilePickerPage убрался
                pageStack.replaceAbove(mainPage, Qt.resolvedUrl("EditorPage.qml"),
                                           { imagePath: selectedContentProperties.filePath })
            }
        }
    }
}
