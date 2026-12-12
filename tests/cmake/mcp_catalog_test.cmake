# MG-200: `midigenesis_mcp --print-catalog` must print exactly tests/resources/generated/mcp/tool-catalog.md (CR ignored), so the committed catalog
# and its counts cannot go stale. Usage: cmake -DEXE=<midigenesis_mcp> -DDOC=<tool-catalog.md> -P mcp_catalog_test.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
execute_process(COMMAND "${EXE}" --print-catalog RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "--print-catalog exited ${rc}: ${err}")
endif()
file(READ "${DOC}" doc)
string(REPLACE "\r" "" doc "${doc}")
string(REPLACE "\r" "" out "${out}")
if(NOT out STREQUAL doc)
    message(FATAL_ERROR "tests/resources/generated/mcp/tool-catalog.md is stale; regenerate it with: midigenesis_mcp --print-catalog > tests/resources/generated/mcp/tool-catalog.md")
endif()
string(FIND "${out}" "Aliases: 0" _alias)
if(_alias EQUAL -1)
    message(FATAL_ERROR "the catalog reports aliases")
endif()
message(STATUS "mcp_catalog: OK")
