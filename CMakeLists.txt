cmake_minimum_required(VERSION 3.10)

#Project Information
project(lz-index)

# Location of internal cmake modules
set(CMAKE_MODULE_PATH
        ${CMAKE_MODULE_PATH}
        ${PROJECT_SOURCE_DIR}/cmake)

# Guard against in-source builds and bad build-type strings
include(ConfigSafeGuards)


#Global Setup
set(CMAKE_CXX_STANDARD 14)

#TODO Verify these compilation flags
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -ggdb -g")
set(CMAKE_CXX_FLAGS_RELEASE "-Ofast -fstrict-aliasing -DNDEBUG -march=native -fopenmp")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-g -ggdb -Ofast -fstrict-aliasing -march=native")


# Set common include folder for module
set(COMMON_INCLUDES
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_INSTALL_PREFIX}/include
        ${CMAKE_PREFIX_PATH}/include)
include_directories(${COMMON_INCLUDES})


# Setup dependencies
find_library(DIVSUFSORT_LIB divsufsort)
if (NOT DIVSUFSORT_LIB)
    include(ConfigDivsufsort)
    set(DIVSUFSORT_LIB divsufsort)
endif ()
list(APPEND LIBS ${DIVSUFSORT_LIB})


# Build targets
set(SOURCE_FILES

        lzi_lib/src/basics.h
        lzi_lib/src/bitrankw32int.h
        lzi_lib/src/bp_hb.h
        lzi_lib/src/deltacodes.h
        lzi_lib/src/dfuds.h
        lzi_lib/src/directcodes.h
        #lzi_lib/src/divsufsort.h
        lzi_lib/src/extractor.h
        lzi_lib/src/hash.h
        lzi_lib/src/lfs.h
        lzi_lib/src/LZ77.h
        lzi_lib/src/LZend.h
        lzi_lib/src/LZparser.h
        lzi_lib/src/mapper.h
        lzi_lib/src/offsets.h
        lzi_lib/src/patricia.h
        lzi_lib/src/patricia_node.h
        lzi_lib/src/perm2.h
        lzi_lib/src/perm.h
        lzi_lib/src/range.h
        lzi_lib/src/RMQ.h
        lzi_lib/src/RMQ_succinct.h
        lzi_lib/src/static_bitsequence_brw32.h
        lzi_lib/src/static_bitsequence_builder_brw32.h
        lzi_lib/src/static_bitsequence_builder.h
        lzi_lib/src/static_bitsequence.h
        lzi_lib/src/static_doublebitmap.h
        lzi_lib/src/static_doublebitmap_s.h
        lzi_lib/src/static_permutation.h
        lzi_lib/src/static_permutation_mrrr2.h
        lzi_lib/src/static_permutation_mrrr.h
        lzi_lib/src/static_range_chazelle.h
        lzi_lib/src/static_range.h
        lzi_lib/src/static_range_none.h
        lzi_lib/src/static_selfindex.h
        lzi_lib/src/static_selfindex_lz77.h
        lzi_lib/src/static_selfindex_lzend.h
        lzi_lib/src/static_selfindex_none.h
        lzi_lib/src/static_sequence_wt.h
        lzi_lib/src/treelist.h
        lzi_lib/src/utils.h
        lzi_lib/src/utils_index.h
        lzi_lib/src/wt_node.h


        lzi_lib/src/bitrankw32int.cpp
        lzi_lib/src/bp_hb.cpp
        lzi_lib/src/deltacodes.cpp
        lzi_lib/src/dfuds.cpp
        lzi_lib/src/directcodes.cpp
        lzi_lib/src/extractor.cpp
        lzi_lib/src/hash.cpp
        lzi_lib/src/LZ77.cpp
        lzi_lib/src/LZend.cpp
        lzi_lib/src/LZparser.cpp
        lzi_lib/src/mapper.cpp
        #lzi_lib/src/maxh.cpp
        lzi_lib/src/patricia.cpp
        lzi_lib/src/patricia_node.cpp
        lzi_lib/src/perm2.cpp
        lzi_lib/src/perm.cpp
        lzi_lib/src/range.cpp
        lzi_lib/src/RMQ.cpp
        lzi_lib/src/RMQ_succinct.cpp
        lzi_lib/src/static_bitsequence_brw32.cpp
        lzi_lib/src/static_bitsequence_builder_brw32.cpp
        lzi_lib/src/static_bitsequence.cpp
        lzi_lib/src/static_doublebitmap.cpp
        lzi_lib/src/static_doublebitmap_s.cpp
        lzi_lib/src/static_permutation.cpp
        lzi_lib/src/static_permutation_mrrr2.cpp
        lzi_lib/src/static_permutation_mrrr.cpp
        lzi_lib/src/static_range_chazelle.cpp
        lzi_lib/src/static_range.cpp
        lzi_lib/src/static_range_none.cpp
        lzi_lib/src/static_selfindex.cpp
        lzi_lib/src/static_selfindex_lz77.cpp
        lzi_lib/src/static_selfindex_lzend.cpp
        lzi_lib/src/static_selfindex_none.cpp
        lzi_lib/src/static_sequence_wt.cpp
        lzi_lib/src/treelist.cpp
        lzi_lib/src/utils.cpp
        lzi_lib/src/utils_index.cpp
        lzi_lib/src/wt_node.cpp

        utils/mem_monitor.hpp

        )


# Benchmarks
set(benchmark_LIBS ${LIBS})

if (NOT TARGET benchmark)
    include(ConfigGBenchmark)
endif ()
list(APPEND benchmark_LIBS benchmark::benchmark benchmark::benchmark_main)

option(USE_MEM_MONITOR "Enter mem-monitor mode" OFF)
if (USE_MEM_MONITOR STREQUAL ON)
    add_definitions(-DMEM_MONITOR)
endif ()

option(USE_LZEND "using lz parsing" OFF)
if (USE_LZEND STREQUAL ON)
    add_definitions(-DLZEND)
endif ()

add_executable(test-lz-index main.cpp ${SOURCE_FILES})
target_link_libraries(test-lz-index ${benchmark_LIBS})

#add_executable(lzi_locate locate.cpp ${SOURCE_FILES})
#add_executable(lzi_display display.cpp ${SOURCE_FILES} bench/locate_pattern_len.cpp bench/display_pattern_len.cpp)


include(internal_utils)

cxx_executable_with_flags(display "" "${benchmark_LIBS}" bench/display.cpp ${SOURCE_FILES})
cxx_executable_with_flags(locate "" "${benchmark_LIBS}" bench/locate.cpp ${SOURCE_FILES})
cxx_executable_with_flags(locate_pattern_len "" "${benchmark_LIBS}" bench/bench_locate.cpp ${SOURCE_FILES})
cxx_executable_with_flags(display_pattern_len "" "${benchmark_LIBS}" bench/bench_display.cpp ${SOURCE_FILES})

#add_definitions(-DMEM-MONITOR)
#add_executable(test-lz-index-mem main.cpp ${SOURCE_FILES})

#target_link_libraries(lzi_locate cds)
#target_link_libraries(lzi_locate divsufsort)

#target_link_libraries(lzi_display cds)
#target_link_libraries(lzi_display divsufsort)

#target_link_libraries(lzi_rlcsa divsufsort64)

include(ConfigSDSL)
include(ConfigSRIBenchmark)

if (NOT TARGET gflags)
    include(ConfigGFlags)
endif ()
list(APPEND benchmark_LIBS gflags::gflags)
find_package(Threads)
list(APPEND benchmark_LIBS ${CMAKE_THREAD_LIBS_INIT})

add_executable(bm_build_items bench/bm_build_items.cpp ${SOURCE_FILES})
target_link_libraries(bm_build_items "${benchmark_LIBS}")

add_executable(bm_locate bench/bm_locate.cpp ${SOURCE_FILES})
target_link_libraries(bm_locate "${benchmark_LIBS}")
