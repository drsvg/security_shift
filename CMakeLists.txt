cmake_minimum_required(VERSION 3.16)
project(SecurityShift CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

file(GLOB CORE_SOURCES ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_library(core STATIC ${CORE_SOURCES})
target_include_directories(core PUBLIC ${CMAKE_SOURCE_DIR}/include)

file(GLOB GUI_SOURCES ${CMAKE_SOURCE_DIR}/gui/*.cpp)
list(REMOVE_ITEM GUI_SOURCES ${CMAKE_SOURCE_DIR}/gui/main.cpp)
add_library(gui STATIC ${GUI_SOURCES})
target_include_directories(gui PUBLIC ${CMAKE_SOURCE_DIR}/gui)
target_link_libraries(gui PUBLIC core Qt6::Widgets)

add_executable(security_shift gui/main.cpp)
target_link_libraries(security_shift gui)

add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets ${CMAKE_BINARY_DIR}/assets
    COMMENT "Копирование картинок из assets")
add_dependencies(security_shift copy_assets)

add_executable(test_gui_flow EXCLUDE_FROM_ALL tests/test_gui_flow.cpp)
target_link_libraries(test_gui_flow gui)

add_executable(test_gui_game EXCLUDE_FROM_ALL tests/test_gui_game.cpp)
target_link_libraries(test_gui_game gui)

add_executable(test_gui_data EXCLUDE_FROM_ALL tests/test_gui_data.cpp)
target_link_libraries(test_gui_data gui)
