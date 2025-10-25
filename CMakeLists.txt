# Bump this so we can use TARGET_RUNTIME_DLLS
cmake_minimum_required(VERSION 3.21)

project(Minesweeper LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

file(GLOB_RECURSE SRC_FILES "src/*.cpp")
# Use WIN32 here only if you decided to keep WinMain + GUI subsystem
# add_executable(minesweeper WIN32 ${SRC_FILES})
add_executable(minesweeper WIN32 ${SRC_FILES})

target_include_directories(minesweeper PRIVATE include)
target_link_libraries(minesweeper PRIVATE sfml-graphics sfml-window sfml-system)

# ---- Auto-copy runtime DLLs (Windows) ----
if (WIN32)
  add_custom_command(TARGET minesweeper POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_RUNTIME_DLLS:minesweeper> $<TARGET_FILE_DIR:minesweeper>
    COMMAND_EXPAND_LISTS
  )
endif()

# ---- Copy assets next to the exe (so "assets/DejaVuSans.ttf" works) ----
add_custom_command(TARGET minesweeper POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:minesweeper>/assets
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:minesweeper>/assets
)
