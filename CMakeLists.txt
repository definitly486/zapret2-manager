cmake_minimum_required(VERSION 3.16)
project(Zapret2Manager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(zapret2-manager
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    resources.qrc
)

target_link_libraries(zapret2-manager PRIVATE Qt6::Widgets)

include(GNUInstallDirs)

set(ZAPRET2_MANAGER_LUA_DIR
    "${CMAKE_INSTALL_FULL_DATADIR}/zapret2-manager/lua"
)

target_compile_definitions(zapret2-manager PRIVATE
    ZAPRET2_MANAGER_LUA_DIR="${ZAPRET2_MANAGER_LUA_DIR}"
)

install(TARGETS zapret2-manager RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY lua/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/zapret2-manager/lua
    FILES_MATCHING PATTERN "*.lua"
)
install(FILES zapret2-manager.desktop
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
install(FILES icons/zapret2-manager.svg
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps)
