import QtQuick 2.6
import Sailfish.Silica 1.0
import QtGraphicalEffects 1.0

Page {
    id: mainPage
    allowedOrientations: Orientation.All

    // растёт при возврате на экран — заставляет строки перечитать миниатюру и число
    // правок (они меняются при редактировании, а модель sessions об этом не знает)
    property int refreshTick: 0
    onStatusChanged: if (status === PageStatus.Active) refreshTick++

    // общий финал обоих пикеров: создать сессию из фото и открыть редактор
    function createSessionFrom(filePath) {
        var sessionName = SessionManager.createSession(filePath)
        // .replaceAbove вместо .push, чтобы страница пикера убралась из стопки
        pageStack.replaceAbove(mainPage, Qt.resolvedUrl("EditorPage.qml"),
                               { sessionName: sessionName })
    }

    // имя сессии "session_<миллисекунды>" -> читаемая дата
    function sessionDate(name) {
        var parts = name.split("_")
        var ms = parseInt(parts[1])
        if (isNaN(ms))
            return name   // на всякий случай, если формат другой
        return Qt.formatDateTime(new Date(ms), "d MMMM, HH:mm")
    }

    // число правок с правильным русским окончанием
    function editsText(n) {
        if (n <= 0)
            return qsTr("Оригинал, без правок")
        var mod10 = n % 10, mod100 = n % 100
        var word
        if (mod10 === 1 && mod100 !== 11)
            word = qsTr("правка")
        else if (mod10 >= 2 && mod10 <= 4 && (mod100 < 10 || mod100 >= 20))
            word = qsTr("правки")
        else
            word = qsTr("правок")
        return n + " " + word
    }

    SilicaListView
    {
        id: sessionsList
        anchors.fill: parent

        PullDownMenu {
            MenuItem {
                text: qsTr("О приложении")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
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

        // приглашение вместо пугающей пустоты, когда сессий ещё нет
        ViewPlaceholder {
            enabled: sessionsList.count === 0
            text: qsTr("Пока нет сессий")
            hintText: qsTr("Потяните вниз, чтобы добавить фото")
        }

        // ШАБЛОН одной строки
        delegate: ListItem {
            id: sessionItem
            contentHeight: Theme.itemSizeExtraLarge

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
                anchors {
                    verticalCenter: parent.verticalCenter
                    left: parent.left
                    right: parent.right
                    leftMargin: Theme.horizontalPageMargin
                    rightMargin: Theme.horizontalPageMargin
                }
                spacing: Theme.paddingLarge

                // миниатюра "на чём остановились", со скруглёнными углами
                Item {
                    id: thumb
                    width: Theme.itemSizeExtraLarge - Theme.paddingMedium
                    height: width
                    anchors.verticalCenter: parent.verticalCenter

                    Image {
                        id: thumbImage
                        anchors.fill: parent
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        visible: false   // рисуется через маску ниже
                        // refreshTick в выражении — чтобы путь перечитался при возврате
                        source: (mainPage.refreshTick, "file://" + SessionManager.sessionImagePath(modelData))
                    }
                    // скругляем углы миниатюры: картинка сквозь скруглённый прямоугольник
                    Rectangle {
                        id: thumbMask
                        anchors.fill: parent
                        radius: Theme.paddingSmall
                        visible: false
                    }
                    OpacityMask {
                        anchors.fill: parent
                        source: thumbImage
                        maskSource: thumbMask
                    }
                }

                // две строки: дата (заголовок) + число правок (подзаголовок)
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - thumb.width - parent.spacing
                    spacing: Theme.paddingSmall

                    Label {
                        width: parent.width
                        text: sessionDate(modelData)
                        truncationMode: TruncationMode.Fade
                        color: sessionItem.highlighted ? Theme.highlightColor
                                                       : Theme.primaryColor
                    }
                    Label {
                        width: parent.width
                        text: (mainPage.refreshTick, editsText(SessionManager.maxVersion(modelData)))
                        font.pixelSize: Theme.fontSizeSmall
                        truncationMode: TruncationMode.Fade
                        color: sessionItem.highlighted ? Theme.secondaryHighlightColor
                                                       : Theme.secondaryColor
                    }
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
