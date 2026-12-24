# Godot 4.7 GDExtension target for OpenTTD

set(GODOT_EXECUTABLE "/Applications/Godot.app/Contents/MacOS/Godot" CACHE FILEPATH "Path to Godot 4.7+ executable for dumping extension API")
set(GODOT_CPP_DIR "${CMAKE_SOURCE_DIR}/thirdparty/godot-cpp" CACHE PATH "Path to godot-cpp checkout")

if(NOT EXISTS "${GODOT_CPP_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "godot-cpp not found at '${GODOT_CPP_DIR}'.")
endif()

set(GODOT_API_DIR "${CMAKE_BINARY_DIR}/godot_api")
if(NOT EXISTS "${GODOT_API_DIR}/extension_api.json" OR NOT EXISTS "${GODOT_API_DIR}/gdextension_interface.json")
    if(NOT EXISTS "${GODOT_EXECUTABLE}")
        message(FATAL_ERROR "Godot executable not found at '${GODOT_EXECUTABLE}' and dumped API files do not exist in '${GODOT_API_DIR}'.")
    endif()
    file(MAKE_DIRECTORY "${GODOT_API_DIR}")
    message(STATUS "Dumping Godot GDExtension API from ${GODOT_EXECUTABLE}...")
    execute_process(
        COMMAND "${GODOT_EXECUTABLE}" --headless --dump-extension-api --dump-gdextension-interface-json
        WORKING_DIRECTORY "${GODOT_API_DIR}"
        RESULT_VARIABLE _godot_dump_res
    )
    if(NOT _godot_dump_res EQUAL 0)
        message(FATAL_ERROR "Failed to dump Godot GDExtension API (exit ${_godot_dump_res})")
    endif()
endif()

if(CMAKE_BUILD_TYPE MATCHES "^(Release|MinSizeRel)$")
    set(_godot_target_default "template_release")
else()
    set(_godot_target_default "template_debug")
endif()

set(GODOTCPP_TARGET "${_godot_target_default}" CACHE STRING "" FORCE)
set(GODOTCPP_GDEXTENSION_DIR "${GODOT_API_DIR}" CACHE PATH "" FORCE)
set(GODOTCPP_CUSTOM_API_FILE "${GODOT_API_DIR}/extension_api.json" CACHE FILEPATH "" FORCE)
set(GODOTCPP_DISABLE_EXCEPTIONS OFF CACHE BOOL "" FORCE)
set(GODOTCPP_SYSTEM_HEADERS ON CACHE BOOL "" FORCE)
set(GODOTCPP_WARNING_AS_ERROR OFF CACHE BOOL "" FORCE)
set(GODOTCPP_SYMBOL_VISIBILITY "hidden" CACHE STRING "" FORCE)

add_subdirectory("${GODOT_CPP_DIR}" "${CMAKE_BINARY_DIR}/thirdparty/godot-cpp" EXCLUDE_FROM_ALL)
target_compile_options(godot-cpp PRIVATE -w)

add_library(openttd_godot SHARED
    src/register_types.cpp
    src/register_types.h
    src/openttd_node.cpp
    src/openttd_node.hpp
    src/openttd_world_3d.cpp
    src/openttd_world_3d.hpp
)

add_dependencies(openttd_godot
    find_version
    openttd::languages
    openttd::basesets
)

set_target_properties(openttd_godot PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    PREFIX "lib"
    OUTPUT_NAME "openttd_godot.macos.$<IF:$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>,template_release,template_debug>"
    SUFFIX ".dylib"
    MACOSX_RPATH ON
)

target_include_directories(openttd_godot PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src
)

target_compile_options(openttd_godot PRIVATE
    -Wno-cast-qual
    -Wno-suggest-override
)

target_link_libraries(openttd_godot PRIVATE
    openttd_lib
    godot::cpp
    openttd::languages
    openttd::basesets
)

set(GODOT_STAGE_BIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin/macos")
set(GODOT_STAGE_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data")

set(_godot_extra_stage_cmds)
if(EXISTS "${CMAKE_SOURCE_DIR}/thirdparty/basesets")
    list(APPEND _godot_extra_stage_cmds
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/thirdparty/basesets" "${GODOT_STAGE_DATA_DIR}/baseset"
    )
endif()

add_custom_command(TARGET openttd_godot POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_BIN_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:openttd_godot>" "${GODOT_STAGE_BIN_DIR}/$<TARGET_FILE_NAME:openttd_godot>"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}"
    COMMAND ${CMAKE_COMMAND} -E touch "${GODOT_STAGE_DATA_DIR}/.gdignore"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}/lang"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_BINARY_DIR}/lang" "${GODOT_STAGE_DATA_DIR}/lang"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}/baseset"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_BINARY_DIR}/baseset" "${GODOT_STAGE_DATA_DIR}/baseset"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}/maps"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/bin/maps" "${GODOT_STAGE_DATA_DIR}/maps"
    ${_godot_extra_stage_cmds}
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}/ai"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/bin/ai" "${GODOT_STAGE_DATA_DIR}/ai"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}/game"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/bin/game" "${GODOT_STAGE_DATA_DIR}/game"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}/scripts"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/bin/scripts" "${GODOT_STAGE_DATA_DIR}/scripts"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GODOT_STAGE_DATA_DIR}/docs"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/docs" "${GODOT_STAGE_DATA_DIR}/docs"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/README.md" "${GODOT_STAGE_DATA_DIR}/README.md"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/CREDITS.md" "${GODOT_STAGE_DATA_DIR}/CREDITS.md"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/CONTRIBUTING.md" "${GODOT_STAGE_DATA_DIR}/CONTRIBUTING.md"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/COPYING.md" "${GODOT_STAGE_DATA_DIR}/COPYING.md"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/known-bugs.md" "${GODOT_STAGE_DATA_DIR}/known-bugs.md"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/changelog.md" "${GODOT_STAGE_DATA_DIR}/changelog.md"
    COMMENT "Staging OpenTTD GDExtension binary and runtime data into godot/"
)
