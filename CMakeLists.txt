cmake_minimum_required(VERSION 3.16)

project(xo_games LANGUAGES CXX)

add_executable(xo_games
    main.cpp
    src/app.cpp
    src/game_manager.cpp
    external/XO_Game.cpp
)

target_compile_features(xo_games PRIVATE cxx_std_17)
target_include_directories(xo_games PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/external"
)