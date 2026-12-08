cmake_minimum_required(VERSION 3.16)
project(EcoSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(ECOSIM_BUILD_TESTS "Build the tests" ON)
option(ECOSIM_WERROR "Treat compiler warnings as errors (GCC/Clang only)" OFF)
option(ECOSIM_SANITIZE "Build with AddressSanitizer + UBSan (GCC/Clang only)" OFF)

# Strict warnings for every target defined below.
if(MSVC)
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion
                      -Wsign-conversion -Wold-style-cast)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wuseless-cast)  # GCC only; Clang does not know it
  endif()
  if(ECOSIM_WERROR)
    add_compile_options(-Werror)
  endif()
  if(ECOSIM_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all
                        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

# The core library: map, RNG, Classic rules. It must never include curses and
# never touch the terminal.
add_library(ecosim_core STATIC src/classic/classic_world.cpp)
target_include_directories(ecosim_core PUBLIC src)

# Input parsing + headless CLI (no curses).
add_library(ecosim_cli STATIC src/cli/cli_input.cpp src/cli/headless_cli.cpp)
target_link_libraries(ecosim_cli PUBLIC ecosim_core)

add_executable(ecosim_headless src/cli/main_headless.cpp)
target_link_libraries(ecosim_headless PRIVATE ecosim_cli)

if(ECOSIM_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
