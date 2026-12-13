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

if(CMAKE_SYSTEM_NAME STREQUAL "Linux"
   AND CMAKE_CXX_STANDARD GREATER_EQUAL 17
   AND NOT CMAKE_CXX_STANDARD EQUAL 98
   AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_link_libraries(${LIBNAME} PUBLIC tbb)
endif()

# creates preprocessor definition used for library exports
target_compile_definitions(${LIBNAME} PRIVATE FUNCTIONAL_CPP_EXPORTS)

set_target_properties(${LIBNAME} PROPERTIES
	OUTPUT_NAME ${LIBNAME}
	FOLDER "lib")

# Adds logic to install the library to the destination directory
install (TARGETS ${LIBNAME}
		 RUNTIME DESTINATION ${PROJECT_BINARY_DIR}/bin)
