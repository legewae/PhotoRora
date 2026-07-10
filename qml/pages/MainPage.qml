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
                onClicked: {
                    pageStack.push(filePickerComponent)
                }
            }
        }

        header: PageHeader {
            title: qsTr("Мои сессии")
        }

        // Список сессий приходит из C++ и сам обновляется по сигналу sessionsChanged
        model: SessionManager.sessions

        // ШАБЛОН одной строки
        delegate: ListItem {
            id: sessionItem
            contentHeight: Theme.itemSizeLarge   // повыше, чтобы влезла миниатюра

            // тап по строке — открыть эту сессию в редакторе
            onClicked: pageStack.push(Qt.resolvedUrl("EditorPage.qml"),
                                      { sessionName: modelData })

            // удаление с отсчётом-подтверждением ("нажми, чтобы отменить")
            function removeSession() {
                var name = modelData // запоминаем имя ДО отсчёта
                remorseAction(qsTr("Удаление"), function() {
                    SessionManager.deleteSession(name)
                })
            }

            // контекстное меню по долгому нажатию на строку
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Удалить")
                    onClicked: sessionItem.removeSession()
                }
            }

            Row {
                anchors.verticalCenter: parent.verticalCenter
                x: Theme.horizontalPageMargin
                spacing: Theme.paddingMedium

                // миниатюра "на чём остановились"
                Image {
                    width: Theme.itemSizeMedium
                    height: Theme.itemSizeMedium
                    anchors.verticalCenter: parent.verticalCenter
                    fillMode: Image.PreserveAspectCrop
                    clip: true
                    asynchronous: true
                    source: "file://" + SessionManager.sessionImagePath(modelData)
                }

                Label {
                    text: modelData // имя папки сессии
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
    }

    Component {
        id: filePickerComponent
        FilePickerPage {
            nameFilters: [ '*.jpg', '*.jpeg', '*.png' ]
            onSelectedContentPropertiesChanged: {
                // создаём сессию из выбранного фото и получаем её имя
                var sessionName = SessionManager.createSession(selectedContentProperties.filePath)
                // .replaceAbove вместо .push, чтобы FilePickerPage убрался
                pageStack.replaceAbove(mainPage, Qt.resolvedUrl("EditorPage.qml"),
                                           { sessionName: sessionName })
            }
        }
    }
}
