set (LIBNAME fcpp)

# Collect files without having to explicitly list each header and source file
file (GLOB HEADERS
	  "../include/*.h"
	  "../include/*.hpp")

file (GLOB SOURCES
      "*.cpp"
      "*.cc")

# Create named folders for the sources within the project
source_group("include" FILES ${HEADERS})
source_group("src" FILES ${SOURCES})

# Set Properties->General->Configuration Type to Dynamic Library (.dll/.so/.dylib)
add_library(${LIBNAME} SHARED ${HEADERS} ${SOURCES})

target_include_directories(${LIBNAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")

if(NOT FCPP_ENABLE_PARALLEL_ALGORITHMS)
    target_compile_definitions(${LIBNAME} PUBLIC FCPP_NO_PARALLEL_ALGORITHMS)
elseif(NOT MSVC AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # The need for TBB comes from libstdc++ once fcpp includes <execution>, on any
    # platform (Linux, Homebrew GCC on macOS, MinGW). fcpp never includes it under
    # Clang (see compatibility.h), and MSVC's STL does not use TBB.
    find_package(TBB QUIET)
    if(TBB_FOUND AND TARGET TBB::tbb)
        # Link TBB only for consumers built as C++17+ (via CMake target standard or
        # compiler default), and disable parallel algorithms for all others.
        # IN_LIST is deliberate: C++98 compares greater than 17 numerically.
        set(_fcpp_std "$<TARGET_PROPERTY:CXX_STANDARD>")
        set(_fcpp_std "$<IF:$<BOOL:${_fcpp_std}>,${_fcpp_std},${CMAKE_CXX_STANDARD_DEFAULT}>")
        set(_fcpp_cxx17 "$<IN_LIST:${_fcpp_std},17$<SEMICOLON>20$<SEMICOLON>23$<SEMICOLON>26>")
        target_link_libraries(${LIBNAME} PUBLIC "$<${_fcpp_cxx17}:TBB::tbb>")
        target_compile_definitions(${LIBNAME} PUBLIC "$<$<NOT:${_fcpp_cxx17}>:FCPP_NO_PARALLEL_ALGORITHMS>")
    else()
        # Use STATIC_LIBRARY (compile-only) so including real oneTBB headers, which
        # reference tbb::detail::r1 symbols, does not fail at link time.
        include(CheckIncludeFileCXX)
        if(DEFINED CMAKE_TRY_COMPILE_TARGET_TYPE)
            set(_fcpp_saved_try_compile_type "${CMAKE_TRY_COMPILE_TARGET_TYPE}")
            set(_fcpp_had_try_compile_type TRUE)
        else()
            set(_fcpp_had_try_compile_type FALSE)
        endif()
        set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
        check_include_file_cxx("tbb/tbb.h" _fcpp_has_tbb_header)
        if(_fcpp_had_try_compile_type)
            set(CMAKE_TRY_COMPILE_TARGET_TYPE "${_fcpp_saved_try_compile_type}")
        else()
            unset(CMAKE_TRY_COMPILE_TARGET_TYPE)
        endif()
        # Fail fast rather than silently disabling parallelism with a warning: downstream
        # consumer standards are not yet known at configure time, and C++11-only builds
        # can opt out explicitly via -DFCPP_ENABLE_PARALLEL_ALGORITHMS=OFF.
        if(_fcpp_has_tbb_header)
            message(FATAL_ERROR
                "Found <tbb/tbb.h>, so libstdc++ will select the TBB parallel backend, "
                "but no CMake TBB::tbb target exists. Install TBB's CMake package "
                "(e.g., libtbb-dev) or configure with -DFCPP_ENABLE_PARALLEL_ALGORITHMS=OFF.")
        endif()
    endif()
endif()

# creates preprocessor definition used for library exports
target_compile_definitions(${LIBNAME} PRIVATE FUNCTIONAL_CPP_EXPORTS)

set_target_properties(${LIBNAME} PROPERTIES
	OUTPUT_NAME ${LIBNAME}
	FOLDER "lib")

# Adds logic to install the library, relative to CMAKE_INSTALL_PREFIX
include(GNUInstallDirs)
install (TARGETS ${LIBNAME}
		 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
		 LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
		 ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
