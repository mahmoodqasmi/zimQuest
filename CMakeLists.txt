cmake_minimum_required(VERSION 3.16)

project(zimQuest
    VERSION 1.0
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

find_program(GLIB_COMPILE_RESOURCES NAMES glib-compile-resources REQUIRED)

set(GRESOURCE_C "${CMAKE_CURRENT_BINARY_DIR}/zimquest-resources.c")
set(GRESOURCE_XML "${CMAKE_CURRENT_SOURCE_DIR}/assets/zimquest.gresource.xml")

add_custom_command(
    OUTPUT "${GRESOURCE_C}"
    COMMAND "${GLIB_COMPILE_RESOURCES}"
        --sourcedir "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        --target "${GRESOURCE_C}"
        --generate-source
        "${GRESOURCE_XML}"
    DEPENDS
        "${GRESOURCE_XML}"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/icon.png"
    VERBATIM
)

add_executable(zimQuest
    src/main.c
    ${GRESOURCE_C}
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
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps"
)

message(STATUS "zimQuest ${PROJECT_VERSION}")
message(STATUS "WebKitGTK pkg-config module: ${WEBKIT_MODULE_NAME}")

# FreeBSD CPack configuration
set(CPACK_GENERATOR "FreeBSD")
set(CPACK_PACKAGE_CONTACT "non@attimetime") # Replace with your email
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "zimQuest: Desktop app to view ZIM files")
set(CPACK_FREEBSD_PACKAGE_ORIGIN "local/zimQuest")
set(CPACK_FREEBSD_PACKAGE_CATEGORIES "local")
set(CPACK_FREEBSD_PACKAGE_LICENSE "MIT") # Replace with your actual license (e.g., BSD2CLAUSE, GPLv3)

# Automatically detect shared library dependencies (GTK3, WebKitGTK, GLib)
set(CPACK_FREEBSD_PACKAGE_DEPS "")
set(CPACK_SHLIBDEPS ON)

include(CPack)
