add_library(AnalemmaEngine_Application STATIC
    application.cpp
)

# The cyclic engine libraries need three archive scans to resolve editor dependencies.
# TODO: Remove this eventually
set_target_properties(AnalemmaEngine_Application PROPERTIES LINK_INTERFACE_MULTIPLICITY 3)

add_subdirectory(managers)

target_link_libraries(AnalemmaEngine_Application PUBLIC
    AnalemmaEngine_Managers
    AnalemmaEngine_Components
    AnalemmaEngine_Systems
)
