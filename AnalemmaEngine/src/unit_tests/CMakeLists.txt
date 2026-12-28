add_executable(AnalemmaEngine_Managers_Test
    audio_system_test.cpp
    ecs_manager_test.cpp
    component_manager_test.cpp
    system_manager_test.cpp
    entity_manager_test.cpp
    event_manager_test.cpp
    sparse_set_test.cpp
    yaml_serialization_reader_test.cpp
    binary_serializer_test.cpp
    component_property_renderers_test.cpp
    module_builder_test.cpp
    ../editor/component_property_renderers.cpp
    ../editor/helpers/command_runner.cpp
    ../editor/managers/module_builder.cpp
)

target_compile_definitions(AnalemmaEngine_Managers_Test PRIVATE
    AE_MODULE_SDK_FILE="${CMAKE_BINARY_DIR}/module_sdk/ae_module.cmake"
)

if(UNIX)
    include("${CMAKE_BINARY_DIR}/module_sdk/ae_module.cmake")
    ae_add_game_module(ae_test_system_module "${CMAKE_CURRENT_BINARY_DIR}" module_system_fixture.cpp)
    ae_add_game_module(ae_test_duplicate_system_module "${CMAKE_CURRENT_BINARY_DIR}" module_system_fixture.cpp)
    ae_add_game_module(ae_test_missing_component_module "${CMAKE_CURRENT_BINARY_DIR}" module_system_fixture.cpp)
    target_compile_definitions(ae_test_duplicate_system_module PRIVATE AE_TEST_DUPLICATE_SYSTEM)
    target_compile_definitions(ae_test_missing_component_module PRIVATE AE_TEST_MISSING_COMPONENT)
    set_target_properties(AnalemmaEngine_Managers_Test PROPERTIES ENABLE_EXPORTS ON)
    target_sources(AnalemmaEngine_Managers_Test PRIVATE module_system_test.cpp)
    target_compile_definitions(AnalemmaEngine_Managers_Test PRIVATE
        AE_TEST_SYSTEM_MODULE="$<TARGET_FILE:ae_test_system_module>"
        AE_TEST_DUPLICATE_SYSTEM_MODULE="$<TARGET_FILE:ae_test_duplicate_system_module>"
        AE_TEST_MISSING_COMPONENT_MODULE="$<TARGET_FILE:ae_test_missing_component_module>"
    )
    add_dependencies(AnalemmaEngine_Managers_Test ae_test_system_module ae_test_duplicate_system_module
                     ae_test_missing_component_module)
endif()

target_include_directories(AnalemmaEngine_Managers_Test PRIVATE
    ${imgui_SOURCE_DIR}
    ${catch2_SOURCE_DIR}/src
)

target_link_libraries(AnalemmaEngine_Managers_Test PRIVATE
    AnalemmaEngine_Application
    AnalemmaEngine_Factories
    AnalemmaEngine_Serializers
    imgui
    Catch2::Catch2WithMain
)

if (WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(AnalemmaEngine_Managers_Test PRIVATE
        -mwindows
        -static-libstdc++ -static-libgcc
    )
endif()


list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(CTest)
include(Catch)
catch_discover_tests(AnalemmaEngine_Managers_Test)