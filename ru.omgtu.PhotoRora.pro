TARGET = ru.omgtu.PhotoRora
CONFIG += auroraapp
PKGCONFIG += auroraapp
QT += concurrent

SOURCES += src/main.cpp \
    src/imagecontroller.cpp \
    src/sessionmanager.cpp
HEADERS += \
    src/imagecontroller.h \
    src/sessionmanager.h \
    src/previewimageprovider.h

DISTFILES += rpm/ru.omgtu.PhotoRora.spec \
    qml/pages/EditorPage.qml \
    qml/pages/SystemFilePickerPage.qml \
    qml/pages/GalleryPickerPage.qml

# ONNX-модели: при установке пакета попадают в /usr/share/<имя приложения>/models
models.files = models
models.path = /usr/share/$${TARGET}
INSTALLS += models

AURORAAPP_ICONS = 86x86 108x108 128x128 172x172
CONFIG += auroraapp_i18n
TRANSLATIONS += translations/ru.omgtu.PhotoRora.ts \
                translations/ru.omgtu.PhotoRora-ru.ts
