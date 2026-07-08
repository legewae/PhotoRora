import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0

Page {
    id: mainPage
    allowedOrientations: Orientation.All

    property int appliedCount: 0

    SilicaFlickable{
        anchors.fill: parent
        contentHeight: column.height
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingLarge


            PageHeader {
                title: qsTr("Импорт фото для ИИ")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Выбрать фото из файлов")
                onClicked: pageStack.push(filePickerComponent)
            }

            Component {
                id: filePickerComponent
                FilePickerPage {
                    nameFilters: [ '*.jpg', '*.jpeg', '*.png' ]
                    onSelectedContentPropertiesChanged: {
                        previewImage.source = "file://" + selectedContentProperties.filePath
                    }
                }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: previewImage.source !== "" ? qsTr("Фото не выбрано") : qsTr("Фото выбрано")
            }

            Image {
                id: previewImage
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: width
                fillMode: Image.PreserveAspectFit
                anchors.horizontalCenter: parent.horizontalCenter
                visible: source !== ""
            }

            Button {
                text: "Тест увеличения операций"
                anchors.horizontalCenter: parent.horizontalCenter
                onClicked: {
                    appliedCount = appliedCount + 1;
                }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Применено операций: ") + appliedCount
            }
        }
    }
}
