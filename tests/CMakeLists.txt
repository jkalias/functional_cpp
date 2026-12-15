set(EXENAME unit_tests)

# Enable test detection
include(GoogleTest)

# Collect test sources into the variable TEST_SOURCES
file (GLOB TEST_SOURCES
      "*.cpp"
      "*.cc")

# Set Properties->General->Configuration Type to Application
add_executable (${EXENAME} ${TEST_SOURCES})

# Properties->Linker->Input->Additional Dependencies
target_link_libraries(${EXENAME} PRIVATE fcpp gtest_main)

# Creates a folder "executables" and adds target project under it
set_property(TARGET ${EXENAME} PROPERTY FOLDER "executables")

# The official site of Google Test suggests the gtest_discover_tests
# command, but this does not work for Xcode on macOS, therefore we chose
# the legacy gtest_add_tests command
gtest_add_tests(TARGET ${EXENAME} TEST_PREFIX fp:)
