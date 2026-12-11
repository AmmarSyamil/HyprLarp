cmake_minimum_required(VERSION 3.16)
project(HyprLarp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(OpenCV REQUIRED COMPONENTS core videoio)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(simdjson CONFIG REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET libavformat libavcodec libavutil libswscale)

add_library(hyprlarp_options INTERFACE)
target_include_directories(hyprlarp_options INTERFACE src)
target_compile_options(hyprlarp_options INTERFACE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)

function(hyprlarp_library name)
    add_library(hyprlarp_${name} STATIC ${ARGN})
    target_link_libraries(hyprlarp_${name} PUBLIC hyprlarp_options)
endfunction()

hyprlarp_library(utils src/utils/Base64.cpp src/utils/FileDescriptor.cpp src/utils/Logger.cpp)
hyprlarp_library(config src/config/Config.cpp)
target_link_libraries(hyprlarp_config PRIVATE hyprlarp_utils nlohmann_json::nlohmann_json)

hyprlarp_library(video src/video/VideoDecoder.cpp)
target_link_libraries(hyprlarp_video PRIVATE PkgConfig::FFMPEG)

hyprlarp_library(ipc src/ipc/ConsumerRegistry.cpp src/ipc/FrameRingBuffer.cpp src/ipc/SharedMemory.cpp)
target_link_libraries(hyprlarp_ipc PRIVATE hyprlarp_utils Threads::Threads rt)

hyprlarp_library(geometry src/geometry/LayoutMath.cpp)
hyprlarp_library(hyprland
    src/hyprland/SocketTransport.cpp src/hyprland/HyprlandIPC.cpp
    src/hyprland/WindowQuery.cpp src/hyprland/HyprlandEvents.cpp)
target_link_libraries(hyprlarp_hyprland PUBLIC nlohmann_json::nlohmann_json
    PRIVATE hyprlarp_utils simdjson::simdjson)

hyprlarp_library(terminal src/terminal/TerminalGeometry.cpp src/terminal/TerminalProcess.cpp)
target_link_libraries(hyprlarp_terminal PRIVATE hyprlarp_hyprland)

hyprlarp_library(rendering src/rendering/KittyRenderer.cpp)
target_link_libraries(hyprlarp_rendering PRIVATE hyprlarp_utils rt)

hyprlarp_library(gui
    src/gui/Gui.cpp src/gui/MainWindow.cpp src/gui/MainWindow.hpp
    src/gui/WorkspaceArea.cpp src/gui/WorkspaceArea.hpp src/gui/VideoArea.cpp src/gui/VideoArea.hpp)
set_target_properties(hyprlarp_gui PROPERTIES AUTOMOC ON)
target_link_libraries(hyprlarp_gui PRIVATE hyprlarp_config Qt6::Widgets ${OpenCV_LIBS})

hyprlarp_library(core
    src/app/Application.cpp src/app/CommandLine.cpp src/app/InstanceManager.cpp
    src/producer/Producer.cpp src/consumer/Consumer.cpp src/geometry/Viewport.cpp
    src/hyprland/Workspace.cpp src/hyprland/Window.cpp)
target_link_libraries(hyprlarp_core PRIVATE
    hyprlarp_config hyprlarp_video hyprlarp_ipc hyprlarp_geometry hyprlarp_hyprland
    hyprlarp_terminal hyprlarp_rendering hyprlarp_gui hyprlarp_utils Threads::Threads)

add_executable(hyprlarp src/main.cpp)
target_link_libraries(hyprlarp PRIVATE hyprlarp_core)
install(TARGETS hyprlarp RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
