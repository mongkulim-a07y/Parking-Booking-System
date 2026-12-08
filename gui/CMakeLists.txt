cmake_minimum_required(VERSION 3.16)
project(gui VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

# your parking code from src/ (without the CLI main.cpp)
#file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/../src/*.cpp)
#list(FILTER CORE_SOURCES EXCLUDE REGEX ".*/src/main\\.cpp$")

qt_add_executable(gui
    main.cpp
    mainwindow.cpp mainwindow.h mainwindow.ui
    formdialog.cpp formdialog.h
    #${CORE_SOURCES}
)

target_include_directories(gui PRIVATE ${CMAKE_SOURCE_DIR}/../include)
target_link_libraries(gui PRIVATE Qt6::Widgets)

set_target_properties(gui PROPERTIES WIN32_EXECUTABLE ON)