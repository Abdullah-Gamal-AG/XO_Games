cmake_minimum_required(VERSION 3.16)

project(xo_games LANGUAGES CXX)

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}\\imgui\\imgui-master")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}\\dic.txt"
    "${CMAKE_CURRENT_BINARY_DIR}\\dic.txt"
    COPYONLY
)

add_library(xo_game_framework STATIC
    games.cpp
    smart_ai_players.h
)

target_compile_features(xo_game_framework PUBLIC cxx_std_17)
target_include_directories(xo_game_framework PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

add_executable(xo_games WIN32
    main.cpp
    screen_window.cpp
    "${IMGUI_DIR}\\imgui.cpp"
    "${IMGUI_DIR}\\imgui_draw.cpp"
    "${IMGUI_DIR}\\imgui_tables.cpp"
    "${IMGUI_DIR}\\imgui_widgets.cpp"
    "${IMGUI_DIR}\\backends\\imgui_impl_win32.cpp"
    "${IMGUI_DIR}\\backends\\imgui_impl_opengl2.cpp"
)

target_compile_features(xo_games PRIVATE cxx_std_17)
target_include_directories(xo_games PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${IMGUI_DIR}"
    "${IMGUI_DIR}\\backends"
)

target_link_libraries(xo_games PRIVATE
    xo_game_framework
    opengl32
    gdi32
    user32
    imm32
    dwmapi
)
