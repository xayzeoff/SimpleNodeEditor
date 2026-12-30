cmake_minimum_required(VERSION 3.19)
project(SimpleNodeEditor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(SimpleNodeEditor
    WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/connectionitem.cpp src/connectionitem.h src/nodeitem.cpp src/nodeitem.h src/nodescene.cpp src/nodescene.h src/pinitem.cpp src/pinitem.h
    src/nodegraphicsview.cpp src/nodegraphicsview.h
    src/defines.h

)

qt_add_resources(SimpleNodeEditor "app_assets"
    PREFIX "/"
    FILES
        resources/images/battery.png
        resources/images/lamp_off.png
        resources/images/lamp_on.png
        resources/images/resistor.png
        resources/images/lamp_low.png
)
target_link_libraries(SimpleNodeEditor
    PRIVATE
        Qt::Core
        Qt::Widgets
)

include(GNUInstallDirs)

install(TARGETS SimpleNodeEditor
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET SimpleNodeEditor
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# # 1. Находим пути к утилите qdoc и директории документации Qt
# # Предполагается, что find_package(Qt6 ...) или find_package(Qt5 ...) уже вызван выше
# find_program(QDOC_BIN NAMES qdoc qdoc.exe HINTS "${Qt${QT_VERSION_MAJOR}_DIR}/../../../bin")

# # Получаем путь к документации через qmake/qtpaths, если переменная не задана
# if(NOT QDOC_DOCS_DIR)
#     execute_process(
#         COMMAND "${Qt${QT_VERSION_MAJOR}_DIR}/../../../bin/qmake" -query QT_INSTALL_DOCS
#         OUTPUT_VARIABLE QDOC_DOCS_DIR
#         OUTPUT_STRIP_TRAILING_WHITESPACE
#     )
# endif()

# set(QDOC_CONF "${CMAKE_CURRENT_SOURCE_DIR}/docs/dev/project.qdocconf")

# # 2. Создаем цель docs (аналог docs.target = docs и docs.CONFIG += phony)
# add_custom_target(docs
#     COMMAND ${CMAKE_COMMAND} -E env "QT_INSTALL_DOCS=${QDOC_DOCS_DIR}" "${QDOC_BIN}" "${QDOC_CONF}"
#     WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
#     COMMENT "Генерация документации с помощью QDoc..."
#     VERBATIM
# )

# # 3. Привязываем генерацию документации к основной цели (аналог PRE_TARGETDEPS += docs)
# # Замените MyTargetName на имя вашего приложения или библиотеки
# add_dependencies(SimpleNodeEditor docs)

