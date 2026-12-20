cmake_minimum_required(VERSION 3.20)
project(crawler VERSION 0.1.0 LANGUAGES CXX)

if(NOT APPLE)
    message(FATAL_ERROR "Crawler builds on macOS only: it watches folders through FSEvents.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# sources.txt is the one list of core files; other builds read it too, so the core is compiled from it here.
file(STRINGS sources.txt CORE_LINES)
set(CORE_SOURCES)
set(CORE_DIRS ${CMAKE_SOURCE_DIR})

foreach(line IN LISTS CORE_LINES)
    if(line STREQUAL "" OR line MATCHES "^#")
        continue()
    endif()

    get_filename_component(line_dir ${line} DIRECTORY)
    list(APPEND CORE_DIRS ${CMAKE_SOURCE_DIR}/${line_dir})

    if(line MATCHES "\\.cpp$" AND NOT line STREQUAL "core/crawler_ffi.cpp")
        list(APPEND CORE_SOURCES ${line})
    endif()
endforeach()

list(REMOVE_DUPLICATES CORE_DIRS)

# Compiled once, linked into the library and the command line alike.
add_library(crawler_core OBJECT ${CORE_SOURCES})
target_include_directories(crawler_core PUBLIC ${CORE_DIRS})
# Local builds tune for this Mac; release builds target the M1 baseline so they run on every Apple Silicon Mac.
option(CRAWLER_PORTABLE_ARM64 "Target baseline Apple Silicon (M1) instead of this machine" OFF)

if(CRAWLER_PORTABLE_ARM64)
    set(CRAWLER_CPU_FLAG -mcpu=apple-m1)
else()
    set(CRAWLER_CPU_FLAG -mcpu=native)
endif()

target_compile_options(crawler_core PUBLIC ${CRAWLER_CPU_FLAG} -Wall -Wextra -Werror)
set_target_properties(crawler_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# libcrawler.dylib: crawl_repo / free_result / invalidate_cache for any language with a C FFI.
add_library(crawler_library SHARED core/crawler_ffi.cpp)
target_link_libraries(crawler_library PRIVATE crawler_core "-framework CoreServices")
set_target_properties(crawler_library PROPERTIES OUTPUT_NAME crawler)

# The crawl tool's MCP description is crawler_guide.md itself, compiled in, so the guide stays the one source.
file(READ "${CMAKE_SOURCE_DIR}/crawler_guide.md" CRAWL_GUIDE_TEXT)
string(REPLACE "\\" "\\\\" CRAWL_GUIDE_TEXT "${CRAWL_GUIDE_TEXT}")
string(REPLACE "\"" "\\\"" CRAWL_GUIDE_TEXT "${CRAWL_GUIDE_TEXT}")
string(STRIP "${CRAWL_GUIDE_TEXT}" CRAWL_GUIDE_TEXT)
string(REPLACE "\n" "\\n\"\n    \"" CRAWL_GUIDE_TEXT "${CRAWL_GUIDE_TEXT}")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/crawl_guide.hpp" CONTENT
    "#pragma once\n\n#include <string_view>\n\ninline constexpr std::string_view CRAWL_GUIDE =\n    \"@CRAWL_GUIDE_TEXT@\";\n"
    @ONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS crawler_guide.md)

# The MCP server: stdio JSON-RPC around the same request the library answers.
add_library(crawler_mcp OBJECT
    mcp/json_out/json_make.cpp
    mcp/json_out/json_writer.cpp
    mcp/protocol/mcp_handshake.cpp
    mcp/protocol/mcp_server.cpp
    mcp/tools/crawl_tool.cpp
)
target_include_directories(crawler_mcp PUBLIC
    mcp/json_out mcp/protocol mcp/tools "${CMAKE_BINARY_DIR}/generated"
)
target_compile_definitions(crawler_mcp PUBLIC CRAWLER_VERSION="${PROJECT_VERSION}")
target_link_libraries(crawler_mcp PUBLIC crawler_core)

add_executable(crawler cli/crawler_main.cpp cli/crawler_cli.cpp)
target_include_directories(crawler PRIVATE cli)
target_link_libraries(crawler PRIVATE crawler_mcp crawler_core "-framework CoreServices")

# ctest runs one test binary; it reads the language fixtures from the source tree and builds the rest in a temp folder.
enable_testing()
add_executable(crawler_tests
    tests/test_main.cpp
    tests/support/test_report.cpp
    tests/support/scratch_tree.cpp
    tests/unit/json_tests.cpp
    tests/unit/guard_tests.cpp
    tests/unit/registry_tests.cpp
    tests/unit/pool_tests.cpp
    tests/unit/refs_tests.cpp
    tests/slots/slot_tests.cpp
    tests/langs/langs_tests.cpp
    tests/security/security_tests.cpp
    tests/mcp/mcp_tests.cpp
    tests/mcp/json_writer_tests.cpp
)
target_include_directories(crawler_tests PRIVATE
    tests/support tests/unit tests/slots tests/langs tests/security tests/mcp
)
target_compile_definitions(crawler_tests PRIVATE CRAWLER_TESTS_DIR="${CMAKE_SOURCE_DIR}/tests")
target_link_libraries(crawler_tests PRIVATE crawler_mcp crawler_core "-framework CoreServices")
add_test(NAME crawler_tests COMMAND crawler_tests)
