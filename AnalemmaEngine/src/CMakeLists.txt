include_directories(${PROJECT_SOURCE_DIR}/include)

add_subdirectory(application)
add_subdirectory(components)
add_subdirectory(editor)
add_subdirectory(factories)
add_subdirectory(serializers)
add_subdirectory(systems)
add_subdirectory(utilities)

add_executable(${PROJECT_NAME} main.cpp)
set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "${EXECUTABLE_NAME}")

# Export the executable's symbols so runtime-loaded game modules can resolve engine symbols
set_target_properties(${PROJECT_NAME} PROPERTIES ENABLE_EXPORTS ON)

if(WIN32)
    # PE modules must link against the host import library. Include the archive
    # objects so CMake can discover their exports, not just main.cpp's exports.
    set_target_properties(${PROJECT_NAME} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    target_sources(${PROJECT_NAME} PRIVATE
        $<TARGET_OBJECTS:AnalemmaEngine_Application>
        $<TARGET_OBJECTS:AnalemmaEngine_Managers>
        $<TARGET_OBJECTS:AnalemmaEngine_Components>
        $<TARGET_OBJECTS:AnalemmaEngine_Systems>
        $<TARGET_OBJECTS:AnalemmaEngine_Serializers>
        $<TARGET_OBJECTS:AnalemmaEngine_Factories>
        $<TARGET_OBJECTS:AnalemmaEngine_Utilities>
        $<TARGET_OBJECTS:SDL3-static>
    )
    if(MINGW)
        target_link_options(${PROJECT_NAME} PRIVATE -Wl,--export-all-symbols)
    endif()
    target_link_libraries(AnalemmaEngine_Editor PRIVATE ${PROJECT_NAME})
else()
    # Keep the runtime-loaded editor in sync when building the executable directly.
    add_dependencies(${PROJECT_NAME} AnalemmaEngine_Editor)
endif()

# Copy assets to build directory
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/AnalemmaEngine/assets"
        "${CMAKE_BINARY_DIR}/AnalemmaEngine/assets"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    AnalemmaEngine_Application
    AnalemmaEngine_Factories
)

if(NOT WIN32)
    # The optional editor module resolves engine symbols from the executable, so keep every
    # engine archive member.
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,AnalemmaEngine_Systems,AnalemmaEngine_Components,AnalemmaEngine_Serializers,AnalemmaEngine_Managers>"
    )
endif()
