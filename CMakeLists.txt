# Theremin 53 - SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.16)
project(Theremin53 LANGUAGES C CXX) # the version number is in src/DistrhoPluginInfo.h
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(DPF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dpf" CACHE PATH "DISTRHO Plugin Framework")
add_compile_options("-fmacro-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}/=" "-fmacro-prefix-map=${DPF_DIR}/=dpf/")
include(cmake/PatchDpf.cmake)
include(cmake/PatchDpfAU.cmake)
# the web view of DPF is not used here and does not compile with the zig toolchain
if(WIN32 AND CMAKE_CROSSCOMPILING)
    file(WRITE "${DPF_DIR}/dgl/src/WebViewWin32.cpp" [[
#include "../WebView.hpp"
START_NAMESPACE_DISTRHO
class WebView;
END_NAMESPACE_DISTRHO
START_NAMESPACE_DGL
using DISTRHO_NAMESPACE::WebView;
WebView* webview_choc_create(const WebViewOptions&) { return nullptr; }
void webview_choc_destroy(WebView*) {}
void* webview_choc_handle(WebView*) { return nullptr; }
void webview_choc_eval(WebView*, const char*) {}
void webview_choc_navigate(WebView*, const char*) {}
END_NAMESPACE_DGL
]])
endif()
add_subdirectory(${DPF_DIR} dpf)
if(APPLE)
    set(T vst3 au)
elseif(WIN32)
    set(T vst3)
else()
    set(T vst3 jack)
endif()
# display and knobs of a Kontrol S-Series MK3
if(WIN32)
    set(KONTROL src/KontrolMk3.cpp src/KontrolPicture.cpp)
endif()
dpf_add_plugin(Theremin53 TARGETS ${T} UI_TYPE opengl
    FILES_DSP src/Theremin53Plugin.cpp ${KONTROL} FILES_UI src/Theremin53UI.cpp src/SystemLanguage.cpp)
target_include_directories(Theremin53 PUBLIC src)
target_compile_options(Theremin53 PUBLIC -O3 -ffast-math -fno-finite-math-only)
if(WIN32)
    target_link_options(Theremin53-vst3 PRIVATE -static)
    target_link_libraries(Theremin53-vst3 PRIVATE ws2_32 winmm)
endif()
# offline tools: check the sound engine, render sounds to WAV files
if(NOT CMAKE_CROSSCOMPILING)
    foreach(tool check render)
        add_executable(t53-${tool} tools/${tool}.cpp)
        target_include_directories(t53-${tool} PRIVATE src)
        target_compile_options(t53-${tool} PRIVATE -O3 -ffast-math -fno-finite-math-only)
    endforeach()
endif()
