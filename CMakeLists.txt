cmake_minimum_required(VERSION 4.0)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Force minimum policy version")

if(POLICY CMP0194)
    cmake_policy(SET CMP0194 NEW)
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL" CACHE STRING "" FORCE)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project(Refraction)

if(MSVC)
    add_link_options($<$<CONFIG:Debug,RelWithDebInfo>:/DEBUG:FULL>)
endif()

include(FetchContent)

FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/TetyLike3/glfw-custom-titlebar
        GIT_TAG 3.5.1-2
)

FetchContent_Declare(
        cpptrace
        GIT_REPOSITORY https://github.com/jeremy-rifkin/cpptrace
        GIT_TAG v1.0.4
)

set(CPPTRACE_BUILD_SHARED OFF CACHE BOOL "" FORCE)

if(MSVC)
    set(CPPTRACE_UNWIND_WITH_WINAPI ON CACHE BOOL "" FORCE)
    set(CPPTRACE_GET_SYMBOLS_WITH_DBGHELP ON CACHE BOOL "" FORCE)
    set(CPPTRACE_GET_SYMBOLS_WITH_LIBDWARF OFF CACHE BOOL "" FORCE)
    set(CPPTRACE_GET_SYMBOLS_WITH_NOTHING OFF CACHE BOOL "" FORCE)
    set(CPPTRACE_DEMANGLE_WITH_WINAPI ON CACHE BOOL "" FORCE)
endif()

FetchContent_MakeAvailable(glfw)
FetchContent_MakeAvailable(cpptrace)

# ensure cpptrace builds in c++20
if(TARGET cpptrace-lib)
    target_compile_features(cpptrace-lib PUBLIC cxx_std_20)
endif()

add_subdirectory(Engine)
#add_subdirectory(Runtime)
add_subdirectory(Editor)

# limit minGW debug information generated for 3rd party libraries
if(MINGW)
    foreach(dep IN ITEMS assimp glfw)
        if(TARGET ${dep})
            target_compile_options(${dep} PRIVATE -g1)
        endif()
    endforeach()
endif()
