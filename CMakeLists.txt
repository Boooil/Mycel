cmake_minimum_required(VERSION 3.16)

project(Mycel VERSION 0.11.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Multimedia MultimediaWidgets)
find_package(Qt6 REQUIRED COMPONENTS LinguistTools)
find_package(libzip QUIET)

# Optional modules are searched only inside the Qt installation Qt6 itself came from
# (Qt6_DIR/.. is the cmake/ directory holding every Qt6* module of that installation).
# With more than one Qt on the machine (e.g. the official installer's plus Homebrew's),
# the default search would fill a module missing from the primary installation with the
# other Qt's build, and a binary linking two Qt runtimes aborts at launch.
get_filename_component(MYCEL_QT_CMAKE_DIR "${Qt6_DIR}/.." ABSOLUTE)
find_package(Qt6Quick QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)
find_package(Qt6QuickWidgets QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)
find_package(Qt6PrintSupport QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)
find_package(Qt6WebChannel QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)
find_package(Qt6Positioning QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)
find_package(Qt6WebEngineCore QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)
find_package(Qt6WebEngineWidgets QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)
find_package(Qt6Pdf QUIET CONFIG PATHS "${MYCEL_QT_CMAKE_DIR}" NO_DEFAULT_PATH)

# Share the exact UI and embedded catalogs with the offscreen integration test.
add_executable(mycel src/entry.cpp)
target_link_libraries(mycel PRIVATE mycel_ui)
add_library(mycel_ui OBJECT
    src/main.cpp
    src/main_window_core.cpp
    src/main_window_persistence.cpp
    src/main_window_filesystem.cpp
    src/main_window_layout.cpp
    src/main_window_history.cpp
    src/main_window_links.cpp
    src/main_window_dragdrop.cpp
    src/main_window_actions.cpp
    src/main_window_preview.cpp
    src/main_window_board.cpp
    src/main_window_search.cpp
    src/ruby_text_object.cpp
    assets/mycel.qrc
)

file(GLOB MYCEL_I18N_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp")
qt6_add_translations(mycel_ui
    TS_FILES translations/mycel_zh_CN.ts
    SOURCES ${MYCEL_I18N_SOURCES}
    RESOURCE_PREFIX "/i18n"
    LUPDATE_OPTIONS -locations relative -no-obsolete
    LRELEASE_OPTIONS -nounfinished)

# Use the same Qt kit as the linked libraries, including Debian's split translations package.
get_target_property(MYCEL_QMAKE Qt6::qmake IMPORTED_LOCATION)
execute_process(COMMAND "${MYCEL_QMAKE}" -query QT_INSTALL_TRANSLATIONS
    OUTPUT_VARIABLE MYCEL_QT_TRANSLATIONS OUTPUT_STRIP_TRAILING_WHITESPACE)
file(TO_CMAKE_PATH "${MYCEL_QT_TRANSLATIONS}" MYCEL_QT_TRANSLATIONS)
set(MYCEL_QT_CATALOGS)
foreach(locale zh_CN ja)
    set(catalog "${MYCEL_QT_TRANSLATIONS}/qtbase_${locale}.qm")
    if(NOT EXISTS "${catalog}")
        message(FATAL_ERROR "Missing ${catalog}. Install Qt Translations (Debian: qt6-translations-l10n).")
    endif()
    list(APPEND MYCEL_QT_CATALOGS "${catalog}")
endforeach()
qt6_add_resources(mycel_ui "qt_languages" PREFIX "/i18n"
    BASE "${MYCEL_QT_TRANSLATIONS}" FILES ${MYCEL_QT_CATALOGS})

if(APPLE)
    target_sources(mycel PRIVATE assets/mycel.icns)
    set_source_files_properties(assets/mycel.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources
    )
    set_target_properties(mycel PROPERTIES
        MACOSX_BUNDLE TRUE
        OUTPUT_NAME Mycel
        MACOSX_BUNDLE_BUNDLE_NAME Mycel
        MACOSX_BUNDLE_GUI_IDENTIFIER org.spumoni.mycel
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_ICON_FILE mycel.icns
        MACOSX_BUNDLE_COPYRIGHT "Copyright (c) 2026 Noriaki Fukuyori"
    )
endif()

if(WIN32)
    target_link_libraries(mycel_ui PUBLIC shell32)
    target_sources(mycel PRIVATE assets/mycel.rc)
    set_target_properties(mycel PROPERTIES WIN32_EXECUTABLE ON)
endif()

if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(FILES README.zh-CN.md translations/Qt-NOTICE.txt DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/mycel)
    install(TARGETS mycel RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES assets/mycel.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES assets/mycel.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
endif()

target_link_libraries(mycel_ui PUBLIC Qt6::Widgets Qt6::Network Qt6::Multimedia Qt6::MultimediaWidgets)
if(TARGET libzip::zip)
    target_link_libraries(mycel_ui PUBLIC libzip::zip)
    target_compile_definitions(mycel_ui PUBLIC MYCEL_HAS_LIBZIP=1)
else()
    target_compile_definitions(mycel_ui PUBLIC MYCEL_HAS_LIBZIP=0)
endif()

if(TARGET Qt6::WebEngineWidgets)
    target_link_libraries(mycel_ui PUBLIC Qt6::WebEngineWidgets)
    target_compile_definitions(mycel_ui PUBLIC MYCEL_HAS_WEBENGINE=1)
else()
    target_compile_definitions(mycel_ui PUBLIC MYCEL_HAS_WEBENGINE=0)
endif()

if(TARGET Qt6::Pdf)
    target_link_libraries(mycel_ui PUBLIC Qt6::Pdf)
    target_compile_definitions(mycel_ui PUBLIC MYCEL_HAS_PDF=1)
else()
    target_compile_definitions(mycel_ui PUBLIC MYCEL_HAS_PDF=0)
endif()

target_compile_definitions(mycel_ui PUBLIC
    MYCEL_VERSION=\"${PROJECT_VERSION}\"
)

target_compile_options(mycel_ui PRIVATE
    $<$<CXX_COMPILER_ID:AppleClang,Clang,GNU>:-Wall -Wextra -Wpedantic>
)

# Core tests and offscreen UI integration. Run with: ctest --test-dir build
enable_testing()

add_executable(mycel_localization_test tests/localization_test.cpp)
target_include_directories(mycel_localization_test PRIVATE src)
target_link_libraries(mycel_localization_test PRIVATE mycel_ui)
find_package(Python3 QUIET COMPONENTS Interpreter)
add_test(NAME localization COMMAND mycel_localization_test $<TARGET_FILE:mycel> "${Python3_EXECUTABLE}")
set_tests_properties(localization PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1" TIMEOUT 75)

find_package(Qt6 QUIET COMPONENTS Core)
if(TARGET Qt6::Core)
    add_executable(mycel_fileops_test tests/fileops_test.cpp)
    set_target_properties(mycel_fileops_test PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(mycel_fileops_test PRIVATE src)
    target_link_libraries(mycel_fileops_test PRIVATE Qt6::Core)
    add_test(NAME fileops COMMAND mycel_fileops_test)

    add_executable(mycel_search_controller_test tests/search_controller_test.cpp)
    set_target_properties(mycel_search_controller_test PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(mycel_search_controller_test PRIVATE src)
    target_link_libraries(mycel_search_controller_test PRIVATE Qt6::Core)
    add_test(NAME search_controller COMMAND mycel_search_controller_test)

    add_executable(mycel_file_name_order_test tests/file_name_order_test.cpp)
    set_target_properties(mycel_file_name_order_test PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(mycel_file_name_order_test PRIVATE src)
    target_link_libraries(mycel_file_name_order_test PRIVATE Qt6::Core)
    add_test(NAME file_name_order COMMAND mycel_file_name_order_test)

    find_package(Qt6 QUIET COMPONENTS Gui)
    if(TARGET Qt6::Gui)
        add_executable(mycel_markdown_line_breaks_test tests/markdown_line_breaks_test.cpp)
        set_target_properties(mycel_markdown_line_breaks_test PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
        target_include_directories(mycel_markdown_line_breaks_test PRIVATE src)
        target_link_libraries(mycel_markdown_line_breaks_test PRIVATE Qt6::Core Qt6::Gui)
        add_test(NAME markdown_line_breaks COMMAND mycel_markdown_line_breaks_test)

        # RubyTextObject is a QObject (custom inline text object), so this test keeps AUTOMOC on.
        add_executable(mycel_markdown_document_test tests/markdown_document_test.cpp src/ruby_text_object.cpp)
        set_target_properties(mycel_markdown_document_test PROPERTIES AUTOMOC ON AUTOUIC OFF AUTORCC OFF)
        target_include_directories(mycel_markdown_document_test PRIVATE src)
        target_link_libraries(mycel_markdown_document_test PRIVATE Qt6::Core Qt6::Gui)
        add_test(NAME markdown_document COMMAND mycel_markdown_document_test)
    endif()

    # The in-page Markdown renderer (JavaScript inside tree_model.h) is checked with Node when
    # it is installed; it needs nothing but the bundled markdown-it.
    find_program(MYCEL_NODE_EXECUTABLE NAMES node nodejs)
    if(MYCEL_NODE_EXECUTABLE)
        add_test(NAME markdown_renderer
                 COMMAND ${MYCEL_NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/markdown_renderer_test.js)
    endif()
endif()

# Packaging (Linux .deb). Run with: scripts/package-linux.sh
if(UNIX AND NOT APPLE)
    set(CPACK_PACKAGE_NAME "mycel")
    set(CPACK_PACKAGE_VENDOR "Noriaki Fukuyori")
    set(CPACK_PACKAGE_CONTACT "Noriaki Fukuyori <fukuyori.n@gmail.com>")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Mind-map tool that uses folders and files as its data source")
    set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/fukuyori/Mycel")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" MYCEL_PACKAGE_ARCH)
    if(MYCEL_PACKAGE_ARCH MATCHES "^(x86_64|amd64)$")
        set(MYCEL_PACKAGE_ARCH "x64")
    elseif(MYCEL_PACKAGE_ARCH MATCHES "^(aarch64|arm64)$")
        set(MYCEL_PACKAGE_ARCH "arm64")
    endif()
    set(CPACK_PACKAGE_FILE_NAME "Mycel-${PROJECT_VERSION}-linux-${MYCEL_PACKAGE_ARCH}")
    set(CPACK_STRIP_FILES ON)
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_NAME "mycel")
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    # Derive Depends: from the linked shared libraries (needs dpkg-dev installed).
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    include(CPack)
endif()
