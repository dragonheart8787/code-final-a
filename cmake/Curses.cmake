# 定義目標 ecosim_curses。
#   Windows：下載 PDCurses 3.9（public domain，固定 SHA256）並靜態編譯；
#            也可用 -DPDCURSES_DIR=<原始碼目錄> 指定現成的原始碼。
#   其他平台：系統的 ncurses / curses。
if(WIN32)
  set(PDCURSES_DIR "" CACHE PATH "Existing PDCurses 3.9 source tree (skips the download)")
  set(pdc_root "${PDCURSES_DIR}")
  if(NOT pdc_root)
    include(FetchContent)
    if(POLICY CMP0135)
      cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(pdcurses_source
      URL https://github.com/wmcbrine/PDCurses/archive/refs/tags/3.9.tar.gz
      URL_HASH SHA256=590dbe0f5835f66992df096d3602d0271103f90cf8557a5d124f693c2b40d7ec)
    FetchContent_MakeAvailable(pdcurses_source) # 沒有 CMakeLists，只會下載解壓
    set(pdc_root "${pdcurses_source_SOURCE_DIR}")
  endif()
  if(NOT EXISTS "${pdc_root}/curses.h")
    message(FATAL_ERROR "PDCurses source not found in '${pdc_root}'")
  endif()

  file(GLOB pdc_sources "${pdc_root}/pdcurses/*.c" "${pdc_root}/wincon/*.c")
  add_library(ecosim_curses STATIC ${pdc_sources})
  target_include_directories(ecosim_curses SYSTEM PUBLIC "${pdc_root}")
  target_include_directories(ecosim_curses PRIVATE "${pdc_root}/wincon")
  target_link_libraries(ecosim_curses PUBLIC user32 advapi32 winmm)
  # 第三方原始碼的警告不列入本專案。
  if(MSVC)
    # 用 /W0 取代繼承來的 /W4。用 /w 的話，MSVC 會回報 D9025 選項衝突警告。
    set_property(TARGET ecosim_curses PROPERTY COMPILE_OPTIONS /W0)
  else()
    target_compile_options(ecosim_curses PRIVATE -w)
  endif()
else()
  find_package(Curses)
  if(CURSES_FOUND)
    add_library(ecosim_curses INTERFACE)
    target_include_directories(ecosim_curses INTERFACE ${CURSES_INCLUDE_DIRS})
    target_link_libraries(ecosim_curses INTERFACE ${CURSES_LIBRARIES})
  endif()
endif()
