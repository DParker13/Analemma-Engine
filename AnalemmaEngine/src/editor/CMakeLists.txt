# Setup ImGUI
add_library(imgui STATIC
	${imgui_SOURCE_DIR}/imconfig.h
	${imgui_SOURCE_DIR}/imgui.h

	${imgui_SOURCE_DIR}/imgui.cpp
	${imgui_SOURCE_DIR}/imgui_draw.cpp
	${imgui_SOURCE_DIR}/imgui_demo.cpp
	${imgui_SOURCE_DIR}/imgui_tables.cpp
	${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp

	${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
	${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)

target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
)

add_library(AnalemmaEngine_Editor MODULE
    component_property_renderers.cpp
    control_bar.cpp
    control_bar.hpp
    editor_gui.cpp
    editor_gui.hpp
    editor_utils.hpp
    menu.cpp
    menu.hpp

    helpers/command_runner.cpp
    helpers/command_runner.hpp
    
    managers/project_manager.cpp
    managers/project_manager.hpp
    managers/build_manager.cpp
    managers/build_manager.hpp
    managers/module_builder.cpp
    managers/module_builder.hpp

    module/module_entry.cpp

    property_nodes/bool.hpp
    property_nodes/color.hpp
    property_nodes/enum.hpp
    property_nodes/float.hpp
    property_nodes/int.hpp
    property_nodes/scalar.hpp
    property_nodes/string.hpp
    property_nodes/texture_preview.hpp
    property_nodes/vec2.hpp
    property_nodes/vec3.hpp

    windows/scene_window.cpp
    windows/scene_window.hpp
    windows/config_window.cpp
    windows/config_window.hpp
    windows/console_window.cpp
    windows/console_window.hpp
    windows/entity_window.cpp
    windows/entity_window.hpp
    windows/layer_window.cpp
    windows/layer_window.hpp
    windows/new_project_window.cpp
    windows/new_project_window.hpp
    windows/project_window.cpp
    windows/project_window.hpp
    windows/property_window.cpp
    windows/property_window.hpp
    windows/source_tree_window.cpp
    windows/source_tree_window.hpp
)

# Placed next to the executable so it can be loaded as ./libae_editor.so
set_target_properties(AnalemmaEngine_Editor PROPERTIES
    OUTPUT_NAME ae_editor
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/AnalemmaEngine/src"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/AnalemmaEngine/src"
)

# The editor is a runtime-loaded module. Windows requires the host import library
# to resolve engine symbols when building the DLL.
target_link_libraries(AnalemmaEngine_Editor PRIVATE
    imgui
)
if(WIN32)
    target_link_libraries(AnalemmaEngine_Editor PRIVATE ${PROJECT_NAME})
endif()

target_include_directories(AnalemmaEngine_Editor PRIVATE
    ${sdl3_SOURCE_DIR}/include
    ${sdl3_image_SOURCE_DIR}/include
    ${sdl3_mixer_SOURCE_DIR}/include
    ${sdl3_ttf_SOURCE_DIR}/include
    ${glm_SOURCE_DIR}
    ${yaml_cpp_SOURCE_DIR}/include
    ${box2d_SOURCE_DIR}/include
)
target_include_directories(imgui PUBLIC ${sdl3_SOURCE_DIR}/include)

if(APPLE)
    target_link_options(AnalemmaEngine_Editor PRIVATE -undefined dynamic_lookup)
elseif(NOT WIN32)
    target_link_options(AnalemmaEngine_Editor PRIVATE -Wl,--allow-shlib-undefined)
endif()

# Location of the generated module SDK file used to compile game modules at runtime
# This is generated using cmake/ae_module.cmake.in template
target_compile_definitions(AnalemmaEngine_Editor PRIVATE
    AE_MODULE_SDK_FILE="${CMAKE_BINARY_DIR}/module_sdk/ae_module.cmake"
)