import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0

Page{
    id: editorPage

    property string currentTool : ""

    // Всё состояние живёт на диске (версии сохраняются сразу), поэтому свайп назад
    // безопасен — кроме момента, когда поток пишет новую версию.
    backNavigation: !ImageController.busy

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

    // растёт при каждом пересчёте превью, меняет адрес image://preview/...
    property int previewTick: 0

    // у каких инструментов есть живое превью (растёт вместе с updatePreview в C++)
    function toolHasPreview(tool) {
        return tool === "enhance" || tool === "grayscale"
    }

    // ИИ-инструменты доступны только после предзагрузки своей модели.
    // OnnxRunner.modelsReady в выражении не случайно: привязка пересчитается,
    // когда предзагрузка закончится, и плитки "оживут" сами
    function toolAvailable(tool) {
        if (tool === "background" || tool === "style_candy"
                || tool === "style_mosaic" || tool === "enhance_dce")
            return OnnxRunner.modelsReady && OnnxRunner.hasModel(tool)
        return true
    }

    // начать/перезапустить живое превью от текущей версии
    function startPreview() {
        ImageController.beginPreview(imagePath)
        ImageController.updatePreview(currentTool, strengthSlider.value)
    }

    // текст с замерами последней операции (для non-AI — общее время, для ИИ — 3 этапа)
    property string lastReport: ""

    // сменился инструмент: прячем старый отчёт и, если есть превью, строим его
    onCurrentToolChanged: {
        lastReport = ""
        if (toolHasPreview(currentTool))
            startPreview()
    }
    onImagePathChanged: if (toolHasPreview(currentTool)) startPreview()

    // куда пишется версия, которую сейчас считает фоновый поток
    property string pendingOutPath: ""

    // дирижёр: запустить инструмент в фоне и НЕ ждать (ответ придёт сигналом)
    function applyInstantTool() {
        if (currentTool === "") return
        pendingOutPath = SessionManager.prepareNextVersion(sessionName)  // отрезает "будущее", даёт путь

        if (currentTool === "enhance") {
            ImageController.enhanceAsync(imagePath, pendingOutPath, strengthSlider.value)
        } else if (currentTool === "grayscale") {
            ImageController.grayscaleAsync(imagePath, pendingOutPath)
        } else if (currentTool === "background") {
            // индекс комбобокса -> строка режима для C++
            var modes = ["white", "black", "blur"]
            ImageController.backgroundAsync(imagePath, pendingOutPath,
                                            modes[bgModeCombo.currentIndex])
        } else if (currentTool === "style_candy" || currentTool === "style_mosaic") {
            ImageController.styleAsync(imagePath, pendingOutPath, currentTool)
        } else if (currentTool === "enhance_dce") {
            ImageController.lowLightAsync(imagePath, pendingOutPath)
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
        onPreviewChanged: editorPage.previewTick++   // новый адрес -> Image перерисуется
        // фоновая операция закончилась: фиксируем версию и обновляем показ
        onOperationFinished: {
            if (success) {
                SessionManager.commitCurrent(sessionName)
                refreshImage()
                strengthSlider.value = 0   // слайдер в ноль, смотрим результат "как есть"
            }
        }
        // замеры времени последней операции -> показываем строкой
        onOperationReport: editorPage.lastReport = report
    }

    // дебаунс: пересчитываем превью не на каждый пиксель движения слайдера,
    // а когда палец на мгновение остановился
    Timer {
        id: previewDebounce
        interval: 150
        onTriggered: ImageController.updatePreview(currentTool, strengthSlider.value)
    }

    SilicaFlickable {
        id: mainFlick
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: toolStrip.top
        }
        contentHeight: height   // не прокручиваем, но нужен для PullDownMenu

        // экспорт потянуть вниз
        PullDownMenu {
            MenuItem {
                text: qsTr("Сохранить в галерею")
                enabled: !ImageController.busy
                onClicked: {
                    var path = SessionManager.exportToGallery(sessionName)
                    exportNotice.show(path !== "" ? qsTr("Сохранено в галерею")
                                                  : qsTr("Не удалось сохранить"))
                }
            }
        }

        PageHeader {
            id: header
            title: qsTr("Редактор")
        }

        // панель управления инструментом - единым блоком, прижата к низу
        Column {
            id: controlsPanel
            anchors {
                bottom: parent.bottom
                bottomMargin: Theme.paddingLarge
                left: parent.left
                right: parent.right
            }
            spacing: Theme.paddingMedium

            // сила автокоррекции; только в режиме "Улучшение"
            Slider {
                id: strengthSlider
                visible: currentTool === "enhance"
                width: parent.width
                minimumValue: 0
                maximumValue: 1
                value: 0.5
                label: qsTr("Сила автокоррекции")
                valueText: Math.round(value * 100) + "%"
                onValueChanged: previewDebounce.restart()
            }

            // чем заменить фон; только в режиме "Фон"
            ComboBox {
                id: bgModeCombo
                visible: currentTool === "background"
                width: parent.width
                label: qsTr("Новый фон")
                menu: ContextMenu {
                    MenuItem { text: qsTr("Белый") }
                    MenuItem { text: qsTr("Чёрный") }
                    MenuItem { text: qsTr("Размытие") }
                }
            }

            // история (иконки) — своя строка, по центру
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingSmall

                IconButton {
                    icon.source: "image://theme/icon-m-back"
                    enabled: !ImageController.busy && editorPage.curVer > 0
                    onClicked: editorPage.undo()
                }
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: editorPage.curVer + "/" + editorPage.maxVer
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeSmall
                }
                IconButton {
                    icon.source: "image://theme/icon-m-forward"
                    enabled: !ImageController.busy && editorPage.curVer < editorPage.maxVer
                    onClicked: editorPage.redo()
                }
                IconButton {
                    icon.source: "image://theme/icon-m-refresh"
                    enabled: !ImageController.busy && editorPage.curVer > 0
                    onClicked: editorPage.resetToOriginal()
                }
            }

            // "Применить" — под историей, своя строка. Так у обеих всегда есть
            // весь горизонт экрана, и им физически некуда пересекаться
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Применить")
                visible: currentTool !== ""
                enabled: !ImageController.busy && editorPage.toolAvailable(currentTool)
                onClicked: editorPage.applyInstantTool()
            }

            // замеры времени последней операции
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 2 * Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                visible: editorPage.lastReport !== ""
                text: editorPage.lastReport
            }
        }

        // фото-герой: занимает всё между шапкой и панелью, на тёмной подложке
        Item {
            id: canvas
            anchors {
                top: header.bottom
                bottom: controlsPanel.top
                left: parent.left
                right: parent.right
            }

            Rectangle {
                anchors.fill: parent
                color: Theme.rgba(Theme.highlightDimmerColor, 0.3)
            }

            Image {
                anchors.fill: parent
                anchors.margins: Theme.paddingLarge
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                // есть превью — показываем из памяти, иначе файл текущей версии
                source: toolHasPreview(currentTool) && editorPage.previewTick > 0
                        ? "image://preview/p" + editorPage.previewTick
                        : (imagePath !== "" ? "file://" + imagePath : "")
            }
        }
    }

    // плавающее уведомление об экспорте — не влияет на раскладку
    Label {
        id: exportNotice
        anchors {
            horizontalCenter: parent.horizontalCenter
            bottom: toolStrip.top
            bottomMargin: Theme.paddingLarge
        }
        font.pixelSize: Theme.fontSizeSmall
        color: Theme.highlightColor
        opacity: 0

        function show(msg) {
            text = msg
            opacity = 1
            exportNoticeTimer.restart()
        }
        Behavior on opacity { FadeAnimation {} }
        Timer {
            id: exportNoticeTimer
            interval: 2500
            onTriggered: exportNotice.opacity = 0
        }
    }

    // подложка-"полка" под лентой инструментов, чтобы она читалась как панель
    Rectangle {
        anchors.fill: toolStrip
        color: Theme.rgba(Theme.highlightDimmerColor, 0.4)
    }

    SilicaListView {
        id: toolStrip
        orientation: ListView.Horizontal
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Theme.itemSizeLarge
        clip: true   // плитки не вылезают за края при прокрутке

        model: ListModel {
                ListElement { toolId: "enhance"; title: "Улучшение"; type: "instant";
                              icon: "image://theme/icon-m-levels" }
                ListElement { toolId: "enhance_dce"; title: "Автоконтраст"; type: "instant";
                              icon: "image://theme/icon-m-day" }
                ListElement { toolId: "grayscale"; title: "Ч/Б"; type: "instant";
                              icon: "image://theme/icon-m-night" }
                ListElement { toolId: "background"; title: "Фон"; type: "instant";
                              icon: "image://theme/icon-m-image" }
                ListElement { toolId: "style_candy"; title: "Стиль: Candy"; type: "instant";
                              icon: "image://theme/icon-m-ambience" }
                ListElement { toolId: "style_mosaic"; title: "Стиль: Mosaic"; type: "instant";
                              icon: "image://theme/icon-m-ambience" }
            }

        delegate: BackgroundItem {
            id: toolDelegate
            // ширина подстраивается под подпись — длинные названия не режутся
            width: Math.max(Theme.itemSizeExtraLarge,
                            toolLabel.implicitWidth + 2 * Theme.paddingLarge)
            height: toolStrip.height

            property bool selected: currentTool === toolId

            // ИИ-плитки некликабельны, пока их модель не загрузилась
            enabled: editorPage.toolAvailable(toolId)
            opacity: enabled ? 1.0 : Theme.opacityLow
            onClicked: currentTool = toolId

            Column {
                anchors.centerIn: parent
                spacing: Theme.paddingSmall

                // слот иконки: пока модель грузится — спиннер вместо неё
                Item {
                    width: Theme.iconSizeMedium
                    height: Theme.iconSizeMedium
                    anchors.horizontalCenter: parent.horizontalCenter

                    Image {
                        anchors.fill: parent
                        visible: !loadingSpinner.visible
                        // "?цвет" — штатная перекраска иконок темы под состояние
                        source: icon + "?" + (toolDelegate.selected ? Theme.highlightColor
                                                                    : Theme.primaryColor)
                    }
                    BusyIndicator {
                        id: loadingSpinner
                        anchors.centerIn: parent
                        size: BusyIndicatorSize.Small
                        // крутится только на этапе предзагрузки; если модель совсем
                        // не загрузилась — плитка просто остаётся приглушённой
                        visible: !OnnxRunner.modelsReady && !editorPage.toolAvailable(toolId)
                        running: visible
                    }
                }

                Label {
                    id: toolLabel
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: title
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: toolDelegate.selected ? Theme.highlightColor : Theme.primaryColor
                }
            }

            // тонкое подчёркивание выбранного вместо тяжёлой заливки
            Rectangle {
                anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
                height: Math.max(2, Math.round(2 * Theme.pixelRatio))
                color: Theme.highlightColor
                visible: toolDelegate.selected
            }
        }
    }

    // выезжающая сверху панель "идёт обработка" с таймером
    DockedPanel {
        id: busyPanel
        dock: Dock.Top                      // сверху: снизу занято лентой инструментов
        width: parent.width
        height: Theme.itemSizeExtraLarge
        open: ImageController.busy          // busy сам обновляется, выезжает только когда есть задача

        property int elapsedMs: 0
        onOpenChanged: if (open) elapsedMs = 0   // Обнуляем время с новой задачей

        Timer {
            running: ImageController.busy   // тикает, только пока занят
            interval: 100
            repeat: true
            onTriggered: busyPanel.elapsedMs += 100
        }

        Rectangle {
            anchors.fill: parent
            color: Theme.highlightDimmerColor
            opacity: 0.95
        }

        BusyIndicator {
            id: busySpinner
            size: BusyIndicatorSize.Medium
            running: busyPanel.open
            anchors {
                left: parent.left
                leftMargin: Theme.horizontalPageMargin
                verticalCenter: parent.verticalCenter
            }
        }

        // текст зажат между спиннером и кнопкой
        Label {
            anchors {
                left: busySpinner.right
                leftMargin: Theme.paddingMedium
                right: cancelButton.left
                rightMargin: Theme.paddingMedium
                verticalCenter: parent.verticalCenter
            }
            font.pixelSize: Theme.fontSizeSmall
            wrapMode: Text.WordWrap
            text: qsTr("Идёт обработка... ")
                  + (busyPanel.elapsedMs / 1000).toFixed(1) + qsTr(" с")
        }

        Button {
            id: cancelButton
            anchors {
                right: parent.right
                rightMargin: Theme.horizontalPageMargin
                verticalCenter: parent.verticalCenter
            }
            text: qsTr("Отменить")
            onClicked: ImageController.cancelOperation()
        }
    }
}
