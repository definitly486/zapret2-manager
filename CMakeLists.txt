cmake_minimum_required(VERSION 3.16)
project(Zapret2Manager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
include(GNUInstallDirs)

# Build dvtws2 from the upstream Zapret2 source. The executable is installed
# with this application, so users do not need a system-wide dvtws2 package.
include(FetchContent)
FetchContent_Declare(zapret2_upstream
    GIT_REPOSITORY https://github.com/bol-van/zapret2.git
    GIT_TAG v1.0.9
    GIT_SHALLOW TRUE
)
FetchContent_GetProperties(zapret2_upstream)
if(NOT zapret2_upstream_POPULATED)
    FetchContent_Populate(zapret2_upstream)
endif()

find_program(BSD_MAKE_EXECUTABLE NAMES bmake make REQUIRED)
set(DVTWS2_BINARY "${zapret2_upstream_SOURCE_DIR}/nfq2/dvtws2")
add_custom_command(
    OUTPUT "${DVTWS2_BINARY}"
    COMMAND "${BSD_MAKE_EXECUTABLE}" -C "${zapret2_upstream_SOURCE_DIR}/nfq2"
            -f BSDmakefile dvtws2
    WORKING_DIRECTORY "${zapret2_upstream_SOURCE_DIR}/nfq2"
    COMMENT "Building bundled dvtws2 from Zapret2 v1.0.9"
    VERBATIM
)
add_custom_target(dvtws2-bundled ALL DEPENDS "${DVTWS2_BINARY}")

set(ZAPRET2_MANAGER_LUA_DIR
    "${CMAKE_INSTALL_FULL_DATADIR}/zapret2-manager/lua"
)
set(ZAPRET2_MANAGER_DVTWS2_PATH
    "${CMAKE_INSTALL_FULL_LIBEXECDIR}/zapret2-manager/dvtws2"
)

add_executable(zapret2-manager
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    resources.qrc
)
add_dependencies(zapret2-manager dvtws2-bundled)

target_link_libraries(zapret2-manager PRIVATE Qt6::Widgets)
target_compile_definitions(zapret2-manager PRIVATE
    ZAPRET2_MANAGER_LUA_DIR="${ZAPRET2_MANAGER_LUA_DIR}"
    ZAPRET2_MANAGER_DVTWS2_PATH="${ZAPRET2_MANAGER_DVTWS2_PATH}"
)

install(TARGETS zapret2-manager RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(PROGRAMS "${DVTWS2_BINARY}"
    DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/zapret2-manager
)
install(DIRECTORY lua/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/zapret2-manager/lua
    FILES_MATCHING PATTERN "*.lua"
)
install(FILES zapret2-manager.desktop
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
install(FILES icons/zapret2-manager.svg
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps)
