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

    // спросить у C++ путь к текущей версии и обновить показ
    function refreshImage() {
        imagePath = SessionManager.sessionImagePath(sessionName)
    }

    // дирижёр: применить выбранный одноразовый инструмент
    function applyInstantTool() {
        if (currentTool === "enhance") {
            var outPath = SessionManager.newVersionPath(sessionName)   // .../v1.jpg
            if (ImageController.enhance(imagePath, outPath))           // текущая → новая версия
                refreshImage()                                         // показ подхватит новый файл
        }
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
