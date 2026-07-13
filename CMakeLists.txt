cmake_minimum_required(VERSION 3.10)

project(ru.omgtu.PhotoRora
    VERSION 0.1
    DESCRIPTION "Offline AI photo editor for Aurora OS"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt5 REQUIRED COMPONENTS Core Quick Concurrent LinguistTools)

include(FindPkgConfig)
pkg_search_module(AURORA auroraapp REQUIRED)
# onnxruntime приходит из Conan; пока НЕобязателен — без него собираемся без ИИ-инструментов
pkg_check_modules(onnxruntime IMPORTED_TARGET onnxruntime)

set(CMAKE_SKIP_RPATH FALSE)
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/share/${PROJECT_NAME}/lib")

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/imagecontroller.cpp
    src/imagecontroller.h
    src/sessionmanager.cpp
    src/sessionmanager.h
    src/previewimageprovider.h
    src/onnxrunner.cpp
    src/onnxrunner.h
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>)

target_include_directories(${PROJECT_NAME} PRIVATE ${AURORA_INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Quick
    Qt5::Concurrent
    ${AURORA_LDFLAGS}
)

if(onnxruntime_FOUND)
    # флаг HAVE_ONNXRUNTIME позволит коду включать ORT-части только при наличии библиотеки
    target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::onnxruntime)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_ONNXRUNTIME)
    message(STATUS "onnxruntime найден — ИИ-инструменты будут собраны")
else()
    message(STATUS "onnxruntime НЕ найден — сборка без ИИ-инструментов")
endif()

file(GLOB TS_FILES ${CMAKE_SOURCE_DIR}/translations/*.ts)
qt5_add_translation(QM_FILES ${TS_FILES})
add_custom_target(translations ALL DEPENDS ${QM_FILES})

# аналог DISTFILES из qmake: показывает qml и служебные файлы в дереве проекта Qt Creator
# (на сборку не влияет — цель ничего не компилирует)
file(GLOB_RECURSE PROJECT_QML_FILES ${CMAKE_SOURCE_DIR}/qml/*.qml ${CMAKE_SOURCE_DIR}/qml/*.svg)
add_custom_target(distfiles SOURCES
    ${PROJECT_QML_FILES}
    ${TS_FILES}
    rpm/ru.omgtu.PhotoRora.spec
    ru.omgtu.PhotoRora.desktop
)

include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY qml DESTINATION ${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME})
install(DIRECTORY models DESTINATION ${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME})
install(FILES ${QM_FILES} DESTINATION ${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}/translations)
install(FILES ${PROJECT_NAME}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
foreach(ICON_SIZE 86x86 108x108 128x128 172x172)
    install(FILES icons/${ICON_SIZE}/${PROJECT_NAME}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${ICON_SIZE}/apps)
endforeach()
