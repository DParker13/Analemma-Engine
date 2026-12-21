include_directories(${PROJECT_SOURCE_DIR}/include)

add_subdirectory(application)
add_subdirectory(components)
add_subdirectory(factories)
add_subdirectory(serializers)
add_subdirectory(systems)
add_subdirectory(utilities)

add_executable(${PROJECT_NAME} main.cpp)
set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "${EXECUTABLE_NAME}"
    ENABLE_EXPORTS ON
)
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

# The Windows editor module links against the executable's import library.
# Define the executable before adding the editor target so that link can be created.
add_subdirectory(editor)

# On platforms that permit unresolved module symbols, build the editor before the executable.
# Windows has the opposite dependency: the editor DLL imports symbols from the executable.
if(NOT WIN32)
    add_dependencies(${PROJECT_NAME} AnalemmaEngine_Editor)
endif()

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
