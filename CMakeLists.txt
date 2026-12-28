cmake_minimum_required(VERSION 3.20)

project(NotSteamController VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/AppInfo.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/AppInfo.h"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/installer/app_info.iss.in"
    "${CMAKE_CURRENT_SOURCE_DIR}/installer/app_info.iss"
    @ONLY
)

include(FetchContent)
set(GH_HOST "https://github.com")

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY "${GH_HOST}/libsdl-org/SDL.git"
    GIT_TAG main
    GIT_SHALLOW TRUE
)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3)

FetchContent_Declare(
    ViGEmClient
    GIT_REPOSITORY "${GH_HOST}/nefarius/ViGEmClient.git"
    GIT_TAG master
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(ViGEmClient)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY "${GH_HOST}/ocornut/imgui.git"
    GIT_TAG v1.91.8
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

# Подключаем ресурс иконки, если он сгенерирован
set(APP_RC_FILE "")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/app.rc")
    set(APP_RC_FILE "${CMAKE_CURRENT_SOURCE_DIR}/src/app.rc")
endif()

add_executable(${PROJECT_NAME} WIN32
    src/main.cpp
    src/Config.cpp
    src/ValveHid.cpp
    src/Visualizer.cpp
    src/SettingsTabs.cpp
    src/DiagnosticsTab.cpp
    src/InputProcessor.cpp
    ${APP_RC_FILE}
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    src
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    SDL3::SDL3-static
    ViGEmClient
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    hid
    setupapi
    winmm
)

target_compile_definitions(${PROJECT_NAME} PRIVATE NOMINMAX)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /W3 /wd4828)
    target_link_options(${PROJECT_NAME} PRIVATE "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'")
endif()
