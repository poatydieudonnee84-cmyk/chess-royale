cmake_minimum_required(VERSION 3.16)
project(chess_royale C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)
option(BUILD_GAME_APP "Build the Raylib desktop application" ON)

if(BUILD_GAME_APP)
  find_package(raylib 5.0 QUIET CONFIG)

  if(NOT TARGET raylib AND NOT TARGET raylib::raylib)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
      raylib
      GIT_REPOSITORY https://github.com/raysan5/raylib.git
      GIT_TAG 5.5
      GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
  endif()

  add_executable(chess_royale
    src/main.c
    src/chess.c
    src/save.c
  )

  if(TARGET raylib::raylib)
    target_link_libraries(chess_royale PRIVATE raylib::raylib)
  else()
    target_link_libraries(chess_royale PRIVATE raylib)
  endif()

  target_include_directories(chess_royale PRIVATE src)
endif()

if(BUILD_TESTING)
  add_executable(chess_tests
    tests/test_chess.c
    src/chess.c
    src/save.c
  )
  target_include_directories(chess_tests PRIVATE src)
  add_test(NAME chess_rules_and_save COMMAND chess_tests)
endif()

if(MSVC)
  if(TARGET chess_royale)
    target_compile_options(chess_royale PRIVATE /W4)
  endif()
  if(TARGET chess_tests)
    target_compile_options(chess_tests PRIVATE /W4)
  endif()
else()
  if(TARGET chess_royale)
    target_compile_options(chess_royale PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  if(TARGET chess_tests)
    target_compile_options(chess_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endif()
