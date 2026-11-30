# cmake -P repository hygiene test (MG-002, MG-003, MG-125):
#  * no personal absolute paths in tracked build/source files
#  * no build-time network acquisition (FetchContent, ExternalProject, file(DOWNLOAD))
#  * mg_core sources include no Qt headers (MG-009 boundary)
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
file(GLOB_RECURSE files RELATIVE "${ROOT}"
    "${ROOT}/CMakeLists.txt" "${ROOT}/CMakePresets.json" "${ROOT}/cmake/*.cmake"
    "${ROOT}/src/*" "${ROOT}/include/*" "${ROOT}/tests/*.cpp" "${ROOT}/tests/*.txt" "${ROOT}/scripts/*")
set(errors "")
foreach(f IN LISTS files)
    # GLOB_RECURSE also descends into build trees and agent worktrees (.claude/worktrees); those are not
    # tracked sources and may change while the test runs.
    if(f MATCHES "repo_hygiene_test" OR f MATCHES "^(\.claude|build|out|\.git)/")
        continue()
    endif()
    file(READ "${ROOT}/${f}" content)
    if(content MATCHES "[A-Za-z]:[/\\][Uu]sers[/\\]|/home/[a-z]")
        list(APPEND errors "personal path in ${f}")
    endif()
    if(f MATCHES "(CMakeLists.txt|\.cmake)$" AND content MATCHES "FetchContent_|ExternalProject_Add|file[(]DOWNLOAD")
        list(APPEND errors "network acquisition in ${f}")
    endif()
    if(f MATCHES "^(src|include/midigenesis)/(core|midi|theory|generators|ai|analysis|evolution|export)/" AND content MATCHES "#include <Q|#include \"Q")
        list(APPEND errors "Qt include in core module ${f}")
    endif()
endforeach()
if(errors)
    string(REPLACE ";" "\n  " msg "${errors}")
    message(FATAL_ERROR "repository hygiene violations:\n  ${msg}")
endif()
list(LENGTH files n)
message(STATUS "repo_hygiene_test: ${n} files clean")
