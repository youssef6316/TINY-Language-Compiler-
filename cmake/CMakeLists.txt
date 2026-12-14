cmake_minimum_required(VERSION 3.16)

project(TINYLanguageCompiler
    VERSION 2.0.0
    DESCRIPTION "TINY Language Scanner & Recursive-Descent Parser in C++ & Qt Widgets"
    LANGUAGES CXX
)

# This CMakeLists.txt lives in <repo>/cmake, so every source path is resolved
# from the repository root one level up.
get_filename_component(TINY_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(TINY_SRC_DIR   "${TINY_ROOT_DIR}/src")
set(TINY_TESTS_DIR "${TINY_ROOT_DIR}/tests")

# Enforce C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt Automation
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Discover Qt6 or Qt5 seamlessly
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets)

message(STATUS "Configuring with Qt version: ${Qt${QT_VERSION_MAJOR}_VERSION}")

# Modular Source Files
set(MODEL_SOURCES
    ${TINY_SRC_DIR}/models/Token.cpp
    ${TINY_SRC_DIR}/models/Scanner.cpp
    ${TINY_SRC_DIR}/models/SyntaxTree.cpp
    ${TINY_SRC_DIR}/models/TokenListReader.cpp
    ${TINY_SRC_DIR}/models/Parser.cpp
)

set(CONTROLLER_SOURCES
    ${TINY_SRC_DIR}/controllers/MainController.cpp
)

set(VIEW_SOURCES
    ${TINY_SRC_DIR}/views/MainWindow.cpp
    ${TINY_SRC_DIR}/views/CodeEditor.cpp
    ${TINY_SRC_DIR}/views/SyntaxTreeView.cpp
    ${TINY_SRC_DIR}/views/ParserPage.cpp
)

set(UTIL_SOURCES
    ${TINY_SRC_DIR}/utils/Theme.cpp
)

# Application Executable
# WIN32 prevents console window popup on Windows desktop release
add_executable(TINYScanner WIN32
    ${TINY_SRC_DIR}/main.cpp
    ${MODEL_SOURCES}
    ${CONTROLLER_SOURCES}
    ${VIEW_SOURCES}
    ${UTIL_SOURCES}
)

target_include_directories(TINYScanner PRIVATE
    ${TINY_SRC_DIR}
    ${TINY_SRC_DIR}/models
    ${TINY_SRC_DIR}/controllers
    ${TINY_SRC_DIR}/views
    ${TINY_SRC_DIR}/utils
)

target_link_libraries(TINYScanner PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
)

# Compile Options & Optimization
if(MSVC)
    target_compile_options(TINYScanner PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(TINYScanner PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Convenience target: `cmake --build --preset <name> --target run`
# builds the app and launches it from the repository root (so assets/ is nearby).
add_custom_target(run
    COMMAND TINYScanner
    DEPENDS TINYScanner
    WORKING_DIRECTORY "${TINY_ROOT_DIR}"
    USES_TERMINAL
    COMMENT "Launching TINYScanner"
)

# Standalone Unit Tests (model layer only, no Qt required).
# The test sources #undef NDEBUG so their asserts also run in Release builds.
enable_testing()

add_executable(ScannerUnitTests
    ${TINY_TESTS_DIR}/test_scanner.cpp
    ${MODEL_SOURCES}
)
target_include_directories(ScannerUnitTests PRIVATE ${TINY_SRC_DIR}/models)
add_test(NAME ScannerUnitTests COMMAND ScannerUnitTests)

add_executable(ParserUnitTests
    ${TINY_TESTS_DIR}/test_parser.cpp
    ${MODEL_SOURCES}
)
target_include_directories(ParserUnitTests PRIVATE ${TINY_SRC_DIR}/models)
target_compile_definitions(ParserUnitTests PRIVATE TINY_ASSETS_DIR="${TINY_ROOT_DIR}/assets")
add_test(NAME ParserUnitTests COMMAND ParserUnitTests)

# Installation Rules for Standalone Deployment
install(TARGETS TINYScanner DESTINATION bin)
