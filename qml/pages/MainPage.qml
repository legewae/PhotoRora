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

            Label {
                text: modelData // одна папка сессии из списка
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
                SessionManager.createSession()
                pageStack.replaceAbove(mainPage, Qt.resolvedUrl("EditorPage.qml"),
                                           { imagePath: selectedContentProperties.filePath })
            }
        }
    }
}
