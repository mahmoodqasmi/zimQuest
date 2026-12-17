cmake_minimum_required(VERSION 3.16)

project(zimQuest
    VERSION 0.2.0
    DESCRIPTION "A GTK desktop frontend for browsing local ZIM archives"
    LANGUAGES C
)

include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# GTK supplies the desktop UI; GIO supplies subprocess and socket facilities.
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)

# Prefer the current GTK3/WebKitGTK API, while retaining compatibility with
# systems that still package the 4.0 API.
pkg_check_modules(WEBKIT QUIET IMPORTED_TARGET webkit2gtk-4.1)
if(NOT WEBKIT_FOUND)
    pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkit2gtk-4.0)
endif()

add_executable(zimQuest
    src/main.c
)

target_link_libraries(zimQuest PRIVATE
    PkgConfig::GTK3
    PkgConfig::GIO
    PkgConfig::WEBKIT
)

target_compile_options(zimQuest PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

target_compile_definitions(zimQuest PRIVATE
    ZIMQUEST_VERSION="${PROJECT_VERSION}"
)

install(TARGETS zimQuest
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(FILES packaging/zimquest.desktop
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
)

install(FILES assets/icons/zimquest.png
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/300x300/apps"
)

message(STATUS "zimQuest ${PROJECT_VERSION}")
message(STATUS "WebKitGTK pkg-config module: ${WEBKIT_MODULE_NAME}")
