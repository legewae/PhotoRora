import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0

Page{
    id: editorPage

    property string currentTool : ""

    // Не будем разрешать возвращаться обратно из страницы сессии свайпом
    backNavigation: false

    property string sessionName: ""
    // путь к текущей версии; пересчитывается вручную через refreshImage()
    property string imagePath: ""

    // указатель текущей версии и максимум — для показа и включения кнопок
    property int curVer: 0
    property int maxVer: 0

    // спросить у C++ актуальные путь/версии и обновить показ
    function refreshImage() {
        imagePath = SessionManager.sessionImagePath(sessionName)
        curVer = SessionManager.currentVersion(sessionName)
        maxVer = SessionManager.maxVersion(sessionName)
    }

    // дирижёр: применить выбранный одноразовый инструмент
    function applyInstantTool() {
        if (currentTool === "enhance") {
            var outPath = SessionManager.prepareNextVersion(sessionName)  // отрезает "будущее", даёт путь
            if (ImageController.enhance(imagePath, outPath)) {            // текущая -> новая версия
                SessionManager.commitCurrent(sessionName)                // указатель на новую версию
                refreshImage()
            }
        }
    }

    // шаг назад по версиям (без удаления файлов)
    function undo() {
        SessionManager.undo(sessionName)
        refreshImage()
    }

    // шаг вперёд по версиям
    function redo() {
        SessionManager.redo(sessionName)
        refreshImage()
    }

    // вернуться к исходному фото (указатель на оригинал)
    function resetToOriginal() {
        SessionManager.resetToOriginal(sessionName)
        refreshImage()
    }

    Component.onCompleted: {
        refreshImage()                      // сначала вычислили путь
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

        Button {
            text: qsTr("Применить")
            visible: currentTool !== ""
            anchors.horizontalCenter: parent.horizontalCenter
            onClicked: editorPage.applyInstantTool()
        }

        // индикатор: на какой версии стоим
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.secondaryColor
            text: qsTr("Версия ") + editorPage.curVer + " / " + editorPage.maxVer
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.paddingMedium

            Button {
                text: qsTr("Отмена")
                enabled: editorPage.curVer > 0            // есть куда назад
                onClicked: editorPage.undo()
            }
            Button {
                text: qsTr("Вперёд")
                enabled: editorPage.curVer < editorPage.maxVer   // есть куда вперёд
                onClicked: editorPage.redo()
            }
            Button {
                text: qsTr("Сброс")
                enabled: editorPage.curVer > 0
                onClicked: editorPage.resetToOriginal()
            }
        }
    }

    // Чисто ради теста
    Label {
        id: textChosenTool
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: toolStrip.top
        text: currentTool !== "" ? qsTr("Выбранный инструмент: ") + currentTool : qsTr("Не выбран инструмент")
    }

    SilicaListView {
        id: toolStrip
        orientation: ListView.Horizontal
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Theme.itemSizeLarge

        // Заполним базовыми инструментами для теста
        model: ListModel {
                ListElement { toolId: "enhance"; title: "Улучшение"; type: "instant" }
                ListElement { toolId: "background"; title: "Фон"; type: "instant" }
                ListElement { toolId: "brush"; title: "Кисть"; type: "interactive" }
            }

        delegate: BackgroundItem {
            id: toolDelegate
            width: Theme.itemSizeExtraLarge          // шире — чтобы подпись влезала
            height: toolStrip.height
            highlighted: currentTool === toolId      // фон подсветки у выбранного

            Column {
                anchors.centerIn: parent
                width: parent.width
                spacing: Theme.paddingSmall

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: icon                      // путь к иконке из модели
                    width: Theme.iconSizeMedium
                    height: Theme.iconSizeMedium
                }
                Label {
                    width: parent.width - 2 * Theme.paddingSmall
                    anchors.horizontalCenter: parent.horizontalCenter
                    horizontalAlignment: Text.AlignHCenter
                    text: title
                    font.pixelSize: Theme.fontSizeExtraSmall     // мелкий шрифт подписи
                    truncationMode: TruncationMode.Fade          // длинное - плавно затухает, а не режется
                    color: highlighted ? Theme.highlightColor : Theme.primaryColor
                }
            }
            onClicked: currentTool = toolId
        }
    }
}
