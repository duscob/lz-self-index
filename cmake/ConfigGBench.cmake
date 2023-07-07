# Adapted from https://github.com/Crascit/DownloadProject/blob/master/CMakeLists.txt
#
# CAVEAT: use DownloadProject.cmake
#~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
#
if (CMAKE_VERSION VERSION_LESS 3.2)
    set(UPDATE_DISCONNECTED_IF_AVAILABLE "")
else ()
    set(UPDATE_DISCONNECTED_IF_AVAILABLE "UPDATE_DISCONNECTED 1")
endif ()

set(ExternalProjectName google-benchmark)

include(DownloadProject)
download_project(
        PROJ ${ExternalProjectName}
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.6.0
        ${UPDATE_DISCONNECTED_IF_AVAILABLE}
)

set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "BENCHMARK_ENABLE_TESTING")
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "BENCHMARK_ENABLE_GTEST_TESTS")
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "BENCHMARK_ENABLE_INSTALL")

add_subdirectory(${${ExternalProjectName}_SOURCE_DIR} ${${ExternalProjectName}_BINARY_DIR} EXCLUDE_FROM_ALL)

include_directories("${${ExternalProjectName}_SOURCE_DIR}/include")
