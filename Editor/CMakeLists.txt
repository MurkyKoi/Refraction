add_executable(Editor)

set(TEST_ENV_DIR "${CMAKE_SOURCE_DIR}/TestEnvironment")

file(GLOB_RECURSE EDITOR_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
target_sources(Editor PRIVATE ${EDITOR_SOURCES})

target_compile_features(Editor PRIVATE cxx_std_20)

target_include_directories(Editor
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/Engine/src
        ${CMAKE_SOURCE_DIR}/Engine/lib/include
        #${CMAKE_SOURCE_DIR}/Runtime/src
)

target_compile_definitions(Editor
        PRIVATE
        _CONSOLE
        UNICODE
        _UNICODE
        "$<$<STREQUAL:${CMAKE_CXX_COMPILER_ARCHITECTURE_ID},X86>:WIN32>"
)

target_link_directories(Editor
        PRIVATE
        "$<$<STREQUAL:${CMAKE_CXX_COMPILER_ARCHITECTURE_ID},x64>:$<TARGET_FILE_DIR:Editor>>"
        "$<$<CONFIG:Debug>:${CMAKE_SOURCE_DIR}/Libs/x64_Debug>"
        "$<$<CONFIG:Release>:${CMAKE_SOURCE_DIR}/Libs/x64_Release>"
)

target_link_libraries(Editor
        PRIVATE
        Engine
        #Runtime
)


# Post build
add_custom_command(
        TARGET Editor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Editor>"
        "${TEST_ENV_DIR}/$<TARGET_FILE_NAME:Editor>"
        COMMENT "Test Env: Copying editor binary"
)

if(MSVC)
    add_custom_command(
            TARGET Editor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<$<CONFIG:Debug,RelWithDebInfo>:$<TARGET_PDB_FILE:Editor>>"
            "${TEST_ENV_DIR}/"
            COMMENT "Test Env: Copying editor PDB"
    )
endif()

file(GLOB ALL_DLLS "${CMAKE_SOURCE_DIR}/Libs/x64_Debug/*.dll")
if(ALL_DLLS)
    add_custom_command(
            TARGET Editor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${ALL_DLLS}
            "${TEST_ENV_DIR}"
            COMMENT "Test Env: Copying DLLs"
    )
endif()


# set launch dir to TestEnvironment
set_property(TARGET Editor PROPERTY DEBUGGER_WORKING_DIRECTORY "${TEST_ENV_DIR}")