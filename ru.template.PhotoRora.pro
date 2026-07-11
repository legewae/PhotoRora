TARGET = ru.template.PhotoRora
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

DISTFILES += rpm/ru.template.PhotoRora.spec \
    qml/pages/EditorPage.qml
AURORAAPP_ICONS = 86x86 108x108 128x128 172x172
CONFIG += auroraapp_i18n
TRANSLATIONS += translations/ru.template.PhotoRora.ts \
                translations/ru.template.PhotoRora-ru.ts
