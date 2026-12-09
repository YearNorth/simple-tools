# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 YearNorth
# Same build as EasyMatrix, QuickOverlay, TimeManager and CuePlayer: no Xcode, no plugin template.
# macOS arm64 links to the OBS.app installed on this Mac; Windows x64/ARM64 is cross-compiled with
# clang-cl (cmake/*-clang-cl.cmake).
cmake_minimum_required(VERSION 3.24)
project(simple-tools VERSION 0.1.0 LANGUAGES CXX)
# The OBS release this plugin is built and verified against (same as the rest of the suite).
set(SIMPLETOOLS_TESTED_OBS "33.0.1")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Export only the module entry points.
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(MSVC)
  add_compile_options(/utf-8)
endif()

set(OBS_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.deps/obs-src" CACHE PATH "OBS headers (libobs, frontend/api)")
set(OBS_APP_PATH "/Applications/OBS.app" CACHE PATH "Installed OBS application on macOS")
set(OBS_INSTALL_PATH "C:/Program Files/obs-studio" CACHE PATH "Installed OBS directory on Windows")
set(OBS_IMPORT_LIBS "${CMAKE_CURRENT_SOURCE_DIR}/.deps/obs-libs" CACHE PATH "obs.lib and obs-frontend-api.lib on Windows")
set(SIMDE_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.deps/simde-0.8.2" CACHE PATH "SIMDe headers required by libobs")

# In a cross build .deps/qt6 is the host Qt (QT_HOST_PATH); the toolchain points at the target Qt.
if(NOT CMAKE_CROSSCOMPILING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.deps/qt6/lib/cmake/Qt6/Qt6Config.cmake")
  list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.deps/qt6")
endif()
# OBS 33.0.1 ships Qt 6.11.1.
find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Widgets)

if(NOT EXISTS "${OBS_SOURCE_DIR}/libobs/obs.h")
  message(FATAL_ERROR "OBS headers missing: run scripts/bootstrap-macos.py (and scripts/bootstrap-windows-cross.sh for Windows).")
endif()
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/obs-config")
file(WRITE "${CMAKE_BINARY_DIR}/obs-config/obsconfig.h" "#pragma once\n#define OBS_RELEASE_CANDIDATE 0\n#define OBS_BETA 0\n")
add_library(OBS::libobs SHARED IMPORTED)
add_library(OBS::obs-frontend-api SHARED IMPORTED)
set_target_properties(OBS::libobs PROPERTIES
  INTERFACE_INCLUDE_DIRECTORIES "${OBS_SOURCE_DIR}/libobs;${CMAKE_BINARY_DIR}/obs-config;${SIMDE_INCLUDE_DIR}")
set_target_properties(OBS::obs-frontend-api PROPERTIES
  INTERFACE_INCLUDE_DIRECTORIES "${OBS_SOURCE_DIR}/frontend/api")
if(APPLE)
  set_target_properties(OBS::libobs PROPERTIES
    IMPORTED_LOCATION "${OBS_APP_PATH}/Contents/Frameworks/libobs.framework/libobs")
  set_target_properties(OBS::obs-frontend-api PROPERTIES
    IMPORTED_LOCATION "${OBS_APP_PATH}/Contents/Frameworks/libobs-frontend-api.1.dylib")
elseif(WIN32)
  set_target_properties(OBS::libobs PROPERTIES
    IMPORTED_IMPLIB "${OBS_IMPORT_LIBS}/obs.lib"
    IMPORTED_LOCATION "${OBS_INSTALL_PATH}/bin/64bit/obs.dll")
  set_target_properties(OBS::obs-frontend-api PROPERTIES
    IMPORTED_IMPLIB "${OBS_IMPORT_LIBS}/obs-frontend-api.lib"
    IMPORTED_LOCATION "${OBS_INSTALL_PATH}/bin/64bit/obs-frontend-api.dll")
else()
  message(FATAL_ERROR "SimpleTools targets macOS and Windows.")
endif()

file(GLOB SIMPLETOOLS_LOCALES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/locale/*.ini")

# The shaders are built into the plugin as text (no data folder to find at run time), like the words.
set(SIMPLETOOLS_EFFECTS style blur)
set(_effects_header "${CMAKE_BINARY_DIR}/generated/effects-source.hpp")
set(_effects_text "// Generated from src/effects/*.effect by CMakeLists.txt.\n#pragma once\nnamespace simpletools::effects::source {\n")
foreach(_effect ${SIMPLETOOLS_EFFECTS})
  set(_effect_file "${CMAKE_CURRENT_SOURCE_DIR}/src/effects/${_effect}.effect")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_effect_file}")
  file(READ "${_effect_file}" _effect_body)
  string(APPEND _effects_text "inline constexpr const char *${_effect} = R\"EFFECT(${_effect_body})EFFECT\";\n")
endforeach()
string(APPEND _effects_text "} // namespace simpletools::effects::source\n")
file(CONFIGURE OUTPUT "${_effects_header}" CONTENT "${_effects_text}" @ONLY)

# Geometry, padding, alignment and the locale files: QtCore only, no OBS, with tests of their own.
add_library(st-model STATIC
  src/model/style.cpp src/model/style.hpp
  src/model/geometry.cpp src/model/geometry.hpp
  src/model/align.cpp src/model/align.hpp
  src/model/arrange.cpp src/model/arrange.hpp
  src/model/guides.cpp src/model/guides.hpp
  src/model/locale-text.cpp src/model/locale-text.hpp)
target_include_directories(st-model PUBLIC src)
target_link_libraries(st-model PUBLIC Qt6::Core)

add_library(simple-tools MODULE
  src/plugin-main.cpp
  src/obs/effects.cpp src/obs/effects.hpp
  src/obs/style-filter.cpp src/obs/style-filter.hpp
  src/obs/style-presets.cpp src/obs/style-presets.hpp
  src/obs/scene-items.cpp src/obs/scene-items.hpp
  src/obs/preview-guides.cpp src/obs/preview-guides.hpp
  src/obs/locale.cpp
  src/ui/about.cpp src/ui/about.hpp
  src/ui/look.cpp src/ui/look.hpp
  src/ui/align-dock.cpp src/ui/align-dock.hpp
  src/ui/guides-section.cpp src/ui/guides-section.hpp
  src/ui/flow-layout.cpp src/ui/flow-layout.hpp
  src/ui/icons.cpp src/ui/icons.hpp
  src/ui/category-page.cpp src/ui/category-page.hpp
  "${_effects_header}")
target_include_directories(simple-tools PRIVATE src "${CMAKE_BINARY_DIR}/generated")
# The words the user reads, built into the plugin (src/obs/locale.cpp), as TimeManager and CuePlayer.
qt_add_resources(simple-tools simple-tools-locale PREFIX "/simple-tools/locale"
  BASE "${CMAKE_CURRENT_SOURCE_DIR}/data/locale" FILES ${SIMPLETOOLS_LOCALES})
target_link_libraries(simple-tools PRIVATE st-model OBS::libobs OBS::obs-frontend-api Qt6::Core Qt6::Gui Qt6::Widgets)
target_compile_definitions(simple-tools PRIVATE QT_NO_KEYWORDS
  SIMPLETOOLS_VERSION="${PROJECT_VERSION}" SIMPLETOOLS_TESTED_OBS="${SIMPLETOOLS_TESTED_OBS}")
set_target_properties(simple-tools PROPERTIES PREFIX "")

if(APPLE)
  # OBS reads the module's data (locale/) from the bundle's Resources folder.
  target_sources(simple-tools PRIVATE ${SIMPLETOOLS_LOCALES})
  set_source_files_properties(${SIMPLETOOLS_LOCALES} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/locale)
  set_target_properties(simple-tools PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION plugin
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
    BUILD_RPATH "${OBS_APP_PATH}/Contents/Frameworks"
    INSTALL_RPATH "@executable_path/../Frameworks")
  # Ad hoc signature of the whole bundle, resources included, on every build.
  add_custom_target(simple-tools-sign ALL
    COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:simple-tools>"
    DEPENDS simple-tools
    VERBATIM)
  install(TARGETS simple-tools LIBRARY DESTINATION . BUNDLE DESTINATION .)
else()
  enable_language(RC)
  configure_file(cmake/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)
  target_sources(simple-tools PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
  # OBS plugins folder layout: simple-tools/bin/64bit/simple-tools.dll + simple-tools/data/.
  install(TARGETS simple-tools RUNTIME DESTINATION simple-tools/bin/64bit LIBRARY DESTINATION simple-tools/bin/64bit)
  install(FILES ${SIMPLETOOLS_LOCALES} DESTINATION simple-tools/data/locale)
endif()

foreach(_target st-model simple-tools)
  if(MSVC)
    target_compile_options(${_target} PRIVATE /W4)
  else()
    target_compile_options(${_target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endforeach()

# Tests run on the build machine only: not in a cross build.
option(SIMPLETOOLS_BUILD_TESTS "Build the tests" ON)
if(SIMPLETOOLS_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  enable_testing()
  add_executable(st-model-tests tests/model-tests.cpp)
  target_link_libraries(st-model-tests PRIVATE st-model)
  add_test(NAME model COMMAND st-model-tests)
endif()

# Draws the filters with the libobs of the OBS installed on this Mac, without its window
# (tests/render-check.cpp). Off by default: it needs a GPU and /Applications/OBS.app.
option(SIMPLETOOLS_RENDER_CHECK "Build the render check (macOS)" OFF)
if(SIMPLETOOLS_RENDER_CHECK AND APPLE AND NOT CMAKE_CROSSCOMPILING)
  add_executable(st-render-check tests/render-check.cpp
    src/obs/effects.cpp src/obs/style-filter.cpp src/obs/style-presets.cpp src/obs/scene-items.cpp
    "${_effects_header}")
  target_include_directories(st-render-check PRIVATE src "${CMAKE_BINARY_DIR}/generated")
  find_package(Qt6 6.11 REQUIRED COMPONENTS Gui)
  target_link_libraries(st-render-check PRIVATE st-model OBS::libobs OBS::obs-frontend-api Qt6::Core Qt6::Gui)
  set_target_properties(st-render-check PROPERTIES BUILD_RPATH "${OBS_APP_PATH}/Contents/Frameworks")
endif()
