cmake_minimum_required(VERSION 3.14)
if(POLICY CMP0135)
  #set the timestamps of all extracted contents to the time of the extraction
  cmake_policy(SET CMP0135 NEW)
endif()
project(functional_cpp VERSION 1.0.2)

# Enforce at least C++11 without compiler-specific extensions
if(NOT DEFINED CMAKE_CXX_STANDARD OR "${CMAKE_CXX_STANDARD}" STREQUAL "")
  set(CMAKE_CXX_STANDARD 11)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
message(STATUS "C++ standard version: ${CMAKE_CXX_STANDARD}")

string(COMPARE EQUAL "${CMAKE_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}" _fcpp_is_top_level)

option(FCPP_BUILD_TESTS "Build fcpp unit tests" ${_fcpp_is_top_level})
option(FCPP_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ${_fcpp_is_top_level})
option(FCPP_ENABLE_PARALLEL_ALGORITHMS "Enable C++17 parallel algorithms" ON)

if(WIN32 AND _fcpp_is_top_level)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()

if(MSVC AND _fcpp_is_top_level)
    set(CMAKE_CONFIGURATION_TYPES "Debug;Release")
endif()

# Turn on the ability to create folders to organize projects
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Build the library
add_subdirectory(src)

# Fetch GoogleTest and build tests only when FCPP_BUILD_TESTS is enabled
if(FCPP_BUILD_TESTS)
    enable_testing()

    # For Windows: Prevent overriding the parent project's compiler/linker settings
    if(WIN32)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    endif()

    # Keep `cmake --install` from installing GoogleTest alongside fcpp
    if(_fcpp_is_top_level)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    endif()

    # Caching googletest source and libs
    include(FetchContent)
    FetchContent_Declare(
      googletest
      URL https://github.com/google/googletest/archive/refs/tags/release-1.12.1.zip
    )
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()

# Apply strict compiler and linker flags only to project targets so they do not
# leak into GoogleTest or downstream consumers.
set(_fcpp_targets fcpp)
if(TARGET unit_tests)
    list(APPEND _fcpp_targets unit_tests)
endif()

foreach(_target IN LISTS _fcpp_targets)
    if(MSVC)
        target_compile_options(${_target} PRIVATE
            /W4
            /Zc:__cplusplus
            $<$<CONFIG:Release>:/Ox;/Ob2;/Oi;/Ot;/Oy;/GT;/GL>
        )
        if(FCPP_WARNINGS_AS_ERRORS)
            target_compile_options(${_target} PRIVATE /WX)
        endif()
        target_link_options(${_target} PRIVATE
            $<$<CONFIG:Release>:/OPT:REF;/OPT:ICF;/INCREMENTAL:NO;/LTCG>
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${_target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wunused
            -Woverloaded-virtual
            -Wnon-virtual-dtor
        )
        if(FCPP_WARNINGS_AS_ERRORS)
            target_compile_options(${_target} PRIVATE -Werror)
        endif()
    endif()
endforeach()
