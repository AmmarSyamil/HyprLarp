function(hyprlarp_test name source library)
    add_executable(hyprlarp_test_${name} ${source})
    target_link_libraries(hyprlarp_test_${name} PRIVATE ${library})
    add_test(NAME ${name} COMMAND hyprlarp_test_${name} ${ARGN})
    set_tests_properties(${name} PROPERTIES TIMEOUT 15)
endfunction()

hyprlarp_test(config_round_trip config/ConfigTest.cpp hyprlarp_config)
hyprlarp_test(viewport_layout geometry/LayoutTest.cpp hyprlarp_geometry)
hyprlarp_test(workspace_identity hyprland/WorkspaceIdentityTest.cpp hyprlarp_hyprland)
hyprlarp_test(hyprland_transport hyprland/SocketTransportTest.cpp hyprlarp_hyprland)
target_link_libraries(hyprlarp_test_hyprland_transport PRIVATE Threads::Threads)
set_tests_properties(hyprland_transport PROPERTIES SKIP_RETURN_CODE 77)
hyprlarp_test(frame_ring ipc/FrameRingBufferTest.cpp hyprlarp_ipc)
set_tests_properties(frame_ring PROPERTIES SKIP_RETURN_CODE 77)
hyprlarp_test(kitty_frame_transport ipc/KittyRendererTest.cpp hyprlarp_rendering)
set_tests_properties(kitty_frame_transport PROPERTIES SKIP_RETURN_CODE 77)
hyprlarp_test(video_decode integration/VideoDecoderTest.cpp hyprlarp_video
    "${PROJECT_SOURCE_DIR}/assets/video.mp4")
hyprlarp_test(gui_config integration/GuiTest.cpp hyprlarp_gui
    "${PROJECT_SOURCE_DIR}/assets/video.mp4")
target_link_libraries(hyprlarp_test_gui_config PRIVATE Qt6::Widgets hyprlarp_config)
set_tests_properties(gui_config PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=;QT_STYLE_OVERRIDE=")

add_test(NAME cli_help COMMAND hyprlarp --help)
set_tests_properties(cli_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: hyprlarp" TIMEOUT 5)
