cmake_minimum_required(VERSION 3.16)
project(ecosim C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(ECOSIM_WITH_CURSES "Build the curses user interface" ON)
option(ECOSIM_SANITIZE "Enable AddressSanitizer and UBSan (GCC/Clang)" OFF)

if(MSVC)
  add_compile_options(/W4 /utf-8)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

if(ECOSIM_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
  add_link_options(-fsanitize=address,undefined)
endif()

# Windows 版靜態連結 C 執行階段，讓 .exe 不需要另外安裝 DLL。
if(MSVC AND ECOSIM_WITH_CURSES)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# 規則本身，不依賴 curses。
add_library(ecosim_core STATIC src/sim.c src/input.c)
target_include_directories(ecosim_core PUBLIC src)

if(ECOSIM_WITH_CURSES)
  include(cmake/Curses.cmake)
  if(TARGET ecosim_curses)
    add_executable(ecosystem src/ui.c src/console.c)
    target_link_libraries(ecosystem PRIVATE ecosim_core ecosim_curses)
    if(MINGW)
      target_link_options(ecosystem PRIVATE -static)
    endif()
  else()
    message(WARNING "curses not found: building the core and tests only")
  endif()
endif()

enable_testing()
foreach(name test_timing test_strategy test_input test_stress test_baseline test_features)
  add_executable(${name} tests/${name}.c)
  target_link_libraries(${name} PRIVATE ecosim_core)
  add_test(NAME ${name} COMMAND ${name})
endforeach()
