cmake_minimum_required(VERSION 3.16)
project(gui VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

# your parking code from src/ (without the CLI main.cpp)
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/../src/*.cpp)
list(FILTER CORE_SOURCES EXCLUDE REGEX ".*/src/main\\.cpp$")

qt_add_executable(gui
    main.cpp
    mainwindow.cpp mainwindow.h mainwindow.ui
    formdialog.cpp formdialog.h
    ${CORE_SOURCES}
)

target_include_directories(gui PRIVATE ${CMAKE_SOURCE_DIR}/../include)
target_link_libraries(gui PRIVATE Qt6::Widgets)

# Floor has a member called "slots", which Qt's "slots" keyword would break.
target_compile_definitions(gui PRIVATE QT_NO_KEYWORDS)

# The GUI and the CLI share the same CSV files. Set PARKING_DATA_DIR in the environment to use another folder.
get_filename_component(PARKING_DATA_PATH "${CMAKE_SOURCE_DIR}/../data" ABSOLUTE)
target_compile_definitions(gui PRIVATE PARKING_DATA_DIR="${PARKING_DATA_PATH}")

set_target_properties(gui PROPERTIES WIN32_EXECUTABLE ON)