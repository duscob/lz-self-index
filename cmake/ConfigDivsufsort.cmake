include(ExternalProject)

set(ExternalProjectName ep-divsufsort)

ExternalProject_Add(
        ${ExternalProjectName}
        GIT_REPOSITORY https://github.com/y-256/libdivsufsort.git
        GIT_TAG master
        UPDATE_DISCONNECTED ON
        CMAKE_ARGS
        -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5
        CMAKE_CACHE_ARGS
        -DBUILD_DIVSUFSORT64:BOOL=ON
        BUILD_COMMAND cmake --build <BINARY_DIR> --target divsufsort
        INSTALL_COMMAND ""
)

ExternalProject_Get_property(${ExternalProjectName} SOURCE_DIR)
set(${ExternalProjectName}_SOURCE_DIR ${SOURCE_DIR})

ExternalProject_Get_property(${ExternalProjectName} BINARY_DIR)
set(${ExternalProjectName}_BINARY_DIR ${BINARY_DIR})
include_directories(${${ExternalProjectName}_BINARY_DIR}/include)

#add_library(divsufsort INTERFACE IMPORTED GLOBAL)
#set(divsufsort_LIB "${CMAKE_STATIC_LIBRARY_PREFIX}divsufsort${CMAKE_SHARED_LIBRARY_SUFFIX}")
#target_link_libraries(divsufsort INTERFACE "${${ExternalProjectName}_BINARY_DIR}/lib/${divsufsort_LIB}")  # need the quotes to expand list

add_library(divsufsort SHARED IMPORTED)
set(divsufsort_LIB "${CMAKE_STATIC_LIBRARY_PREFIX}divsufsort${CMAKE_SHARED_LIBRARY_SUFFIX}")
set_property(TARGET divsufsort PROPERTY IMPORTED_LOCATION "${${ExternalProjectName}_BINARY_DIR}/lib/${divsufsort_LIB}")  # need the quotes to expand list
add_dependencies(divsufsort ${ExternalProjectName})
