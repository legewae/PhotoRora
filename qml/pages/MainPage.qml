import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: mainPage
    allowedOrientations: Orientation.All

    // общий финал обоих пикеров: создать сессию из фото и открыть редактор
    function createSessionFrom(filePath) {
        var sessionName = SessionManager.createSession(filePath)
        // .replaceAbove вместо .push, чтобы страница пикера убралась из стопки
        pageStack.replaceAbove(mainPage, Qt.resolvedUrl("EditorPage.qml"),
                               { sessionName: sessionName })
    }

    SilicaListView
    {
        id: sessionsList
        anchors.fill: parent

        PullDownMenu {
            MenuItem {
                text: qsTr("Новая сессия из галереи")
                enabled: OnnxRunner.modelsReady   // пока модели грузятся - нельзя
                onClicked: pageStack.push(galleryPickerComponent)
            }
            MenuItem {
                text: qsTr("Новая сессия из файлов")
                enabled: OnnxRunner.modelsReady
                onClicked: pageStack.push(filePickerComponent)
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

            // Только когда модели загружены разрешаем переходить к редактору
            enabled: OnnxRunner.modelsReady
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

    // выезжающая сверху панель "загружаем модели" видна, пока OnnxRunner занят. Предзагружаем модели сразу.
    DockedPanel {
        id: modelsPanel
        dock: Dock.Top
        width: parent.width
        height: Theme.itemSizeLarge
        open: !OnnxRunner.modelsReady

        Rectangle {
            anchors.fill: parent
            color: Theme.highlightDimmerColor
            opacity: 0.95
        }

        BusyIndicator {
            id: modelsSpinner
            size: BusyIndicatorSize.Medium
            running: modelsPanel.open
            anchors {
                left: parent.left
                leftMargin: Theme.horizontalPageMargin
                verticalCenter: parent.verticalCenter
            }
        }

        Label {
            anchors {
                left: modelsSpinner.right
                leftMargin: Theme.paddingMedium
                right: parent.right
                rightMargin: Theme.horizontalPageMargin
                verticalCenter: parent.verticalCenter
            }
            font.pixelSize: Theme.fontSizeSmall
            wrapMode: Text.WordWrap
            text: qsTr("Загружаем нейросети, секундочку...")
        }
    }

    Component {
        id: galleryPickerComponent

        GalleryPickerPage {
            onFileSelected: mainPage.createSessionFrom(filePath)
        }
    }

    Component {
        id: filePickerComponent

        SystemFilePickerPage {
            onFileSelected: mainPage.createSessionFrom(filePath)
        }
    }
}
