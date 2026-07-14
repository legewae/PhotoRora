import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    objectName: "aboutPage"
    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: layout.height + Theme.paddingLarge

        VerticalScrollDecorator {}

        Column {
            id: layout
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("О приложении")
            }

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                source: Qt.resolvedUrl("../icons/PhotoRora.svg")
                width: Theme.itemSizeLarge
                height: Theme.itemSizeLarge
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "PhotoRora"
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("Офлайн-редактор фотографий с ИИ-инструментами. "
                    + "Все операции выполняются прямо на устройстве — "
                    + "снимки никогда не покидают телефон.")
            }

            SectionHeader { text: qsTr("Инструменты") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.primaryColor
                text: qsTr("• Улучшение — автокоррекция яркости, контраста и баланса\n"
                    + "• Автоконтраст (Свет) — осветление тёмных снимков нейросетью\n"
                    + "• Ч/Б — перевод в оттенки серого\n"
                    + "• Фон — сегментация и замена фона (цвет или размытие)\n"
                    + "• Стиль — нейросетевая художественная стилизация")
            }

            SectionHeader { text: qsTr("Модели и лицензии") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.primaryColor
                text: qsTr("Инференс выполняется через ONNX Runtime.\n\n"
                    + "• U²-Net (u2netp) — сегментация фона, лицензия Apache-2.0\n"
                    + "• Fast Neural Style (candy, mosaic) — стилизация, лицензия BSD-3-Clause\n"
                    + "• Zero-DCE — осветление, лицензия авторов (Li-Chongyi/Zero-DCE)\n\n"
                    + "Все модели используются локально, офлайн.")
            }

            SectionHeader { text: qsTr("Лицензия приложения") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                text: qsTr("PhotoRora распространяется по лицензии 3-Clause BSD. "
                    + "Учебный проект.")
            }
        }
    }
}
