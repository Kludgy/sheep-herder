cmake_minimum_required(VERSION 3.28)
project(sheep_herder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "" FORCE)

# --- EnTT -------------------------------------------------------------
FetchContent_Declare(
  entt
  GIT_REPOSITORY https://github.com/skypjack/entt.git
  GIT_TAG v3.14.0
  GIT_SHALLOW TRUE
)
set(ENTT_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ENTT_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(ENTT_BUILD_MULTITHREADED OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(entt)

# --- Raylib -----------------------------------------------------------
FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
  GIT_SHALLOW TRUE
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
  set(PLATFORM "Web" CACHE STRING "" FORCE)
endif()
FetchContent_MakeAvailable(raylib)

# --- Dear ImGui and rlImGui -------------------------------------------
FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG v1.92.7
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

FetchContent_Declare(
  rlImGui
  GIT_REPOSITORY https://github.com/raylib-extras/rlImGui.git
  GIT_TAG Raylib_5_5
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(rlImGui)

add_library(imgui_rl STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${rlimgui_SOURCE_DIR}/rlImGui.cpp
)
target_include_directories(imgui_rl SYSTEM PUBLIC
  ${imgui_SOURCE_DIR}
  ${rlimgui_SOURCE_DIR}
)
target_compile_definitions(imgui_rl PUBLIC NO_FONT_AWESOME)
target_link_libraries(imgui_rl PUBLIC raylib)

# --- Catch2 -----------------------------------------------------------
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.7.1
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

# Limit error spam for GCC and Clang (including Emscripten Web)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  add_compile_options(-fmax-errors=3)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-ferror-limit=3)
endif()

# --- sheep_sim: headless simulation library ---------------------------
file(GLOB SIM_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/src/sim/*.cpp
)
add_library(sheep_sim STATIC ${SIM_SOURCES})
target_include_directories(sheep_sim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(sheep_sim PUBLIC EnTT::EnTT)
target_compile_features(sheep_sim PUBLIC cxx_std_20)

# --- sheep_view_raylib: raylib world renderer --------------------------
file(GLOB VIEW_RAYLIB_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/src/view_raylib/*.cpp
)
add_library(sheep_view_raylib STATIC ${VIEW_RAYLIB_SOURCES})
target_link_libraries(sheep_view_raylib PUBLIC sheep_sim raylib)
target_link_libraries(sheep_view_raylib PRIVATE imgui_rl)

# --- Main executable (native vs Emscripten web) -----------------------
if(EMSCRIPTEN)
  set(CMAKE_EXECUTABLE_SUFFIX ".html")
  add_executable(sheep_web
    src/main_web.cpp
    src/view_web/web_ui_bridge.cpp
  )
  target_link_libraries(sheep_web PRIVATE sheep_sim sheep_view_raylib)
  set_target_properties(sheep_web PROPERTIES
    LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/view_web/index.html"
  )
  target_link_options(sheep_web PRIVATE
    -sUSE_GLFW=3
    -lembind
    "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/src/view_web/index.html"
  )
else()
  add_executable(sheep_herder
    src/main_native.cpp
  )
  target_link_libraries(sheep_herder PRIVATE sheep_sim sheep_view_raylib)
endif()

# --- test_sim ---------------------------------------------------------
if(NOT EMSCRIPTEN)
  add_executable(sheep_headless src/main_headless.cpp)
  target_link_libraries(sheep_headless PRIVATE sheep_sim)

  enable_testing()
  add_test(NAME headless_smoke COMMAND sheep_headless --headless-frames=3)

  file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp
  )
  add_executable(test_sim ${TEST_SOURCES})
  target_link_libraries(test_sim PRIVATE sheep_sim Catch2::Catch2WithMain)

  catch_discover_tests(test_sim)
endif()

# --- Silence third-party header warnings via SYSTEM targets -----------
set_target_properties(EnTT PROPERTIES SYSTEM ON)
set_target_properties(raylib PROPERTIES SYSTEM ON)
if(NOT EMSCRIPTEN)
  set_target_properties(Catch2 PROPERTIES SYSTEM ON)
endif()

# Silence internal C warnings when compiling raylib itself
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(raylib PRIVATE -w)
endif()

# --- Strict warnings on project targets only --------------------------
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  set(PROJECT_TARGETS sheep_sim sheep_view_raylib)
  if(EMSCRIPTEN)
    list(APPEND PROJECT_TARGETS sheep_web)
  else()
    list(APPEND PROJECT_TARGETS sheep_herder sheep_headless test_sim)
  endif()

  foreach(tgt IN LISTS PROJECT_TARGETS)
    target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic)
  endforeach()
endif()
