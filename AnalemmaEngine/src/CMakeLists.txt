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

# Keep the runtime-loaded editor in sync when building the executable directly.
add_dependencies(${PROJECT_NAME} AnalemmaEngine_Editor)

# Export the executable's symbols so runtime-loaded game modules can resolve engine symbols
set_target_properties(${PROJECT_NAME} PROPERTIES ENABLE_EXPORTS ON)

# Copy assets to build directory
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/AnalemmaEngine/assets"
        "${CMAKE_BINARY_DIR}/AnalemmaEngine/assets"
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    AnalemmaEngine_Application
    AnalemmaEngine_Factories
)

# The optional editor module resolves engine symbols from the executable, so keep every
# engine archive member.
target_link_libraries(${PROJECT_NAME} PUBLIC
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,AnalemmaEngine_Systems,AnalemmaEngine_Components,AnalemmaEngine_Serializers,AnalemmaEngine_Managers>"
)
