# sccache opt-in (owner process speed-ups, 2026-12-04): cmake/MidiGenesisCompilerCache.cmake in script mode plus the
# real configured tree. No compiler and no sccache are run.
#   cmake -DWORK=<scratch dir> -DREAL_CACHE=<build tree CMakeCache.txt> -P sccache_optin_test.cmake
# The "found" scenario uses a STUB: an empty file named like the cache program, written into WORK. It is only found,
# never executed.
cmake_minimum_required(VERSION 3.25)
function(_mg_fail msg)
    message(SEND_ERROR "${msg}")
    set_property(GLOBAL APPEND PROPERTY MG_BUILD_TEST_FAILURES "${msg}")
endfunction()
if(NOT WORK OR NOT REAL_CACHE)
    message(FATAL_ERROR "pass -DWORK=<dir> -DREAL_CACHE=<CMakeCache.txt>")
endif()
file(TO_CMAKE_PATH "${WORK}" WORK)
set(module "${CMAKE_CURRENT_LIST_DIR}/../../cmake/MidiGenesisCompilerCache.cmake")
set(stub_dir "${WORK}/stub-bin")
file(REMOVE_RECURSE "${stub_dir}")
file(MAKE_DIRECTORY "${stub_dir}")
set(stub_name mg_optin_stub_sccache)
file(WRITE "${stub_dir}/${stub_name}.exe" "")      # STUB, not a real program
file(WRITE "${stub_dir}/${stub_name}" "")          # STUB for non-Windows hosts
if(NOT CMAKE_HOST_WIN32)   # POSIX find_program skips files without the execute bit
    file(CHMOD "${stub_dir}/${stub_name}" FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endif()
set(MG_SCCACHE_NAMES mg_optin_no_such_cache_tool)
unset(ENV{MIDIGENESIS_SCCACHE})
include("${module}")

# 1. The default is off: the include-time decision without the environment variable is not-requested.
if(NOT MG_COMPILER_CACHE_STATUS STREQUAL "not-requested" OR MIDIGENESIS_SCCACHE)
    _mg_fail("sccache_optin: default decision is '${MG_COMPILER_CACHE_STATUS}' (MIDIGENESIS_SCCACHE=${MIDIGENESIS_SCCACHE}); expected not-requested/OFF")
endif()

function(decide label)
    cmake_parse_arguments(D "" "VAR;ENV;GENERATOR;NAMES;EXPECT_STATUS;EXPECT_LAUNCHER;EXPECT_DETAIL" "" ${ARGN})
    unset(MG_SCCACHE_PROGRAM CACHE)
    unset(MG_SCCACHE_PROGRAM)
    unset(MIDIGENESIS_SCCACHE CACHE)
    if(DEFINED D_VAR)
        set(MIDIGENESIS_SCCACHE ${D_VAR})
    else()
        unset(MIDIGENESIS_SCCACHE)
    endif()
    if(DEFINED D_ENV)
        set(ENV{MIDIGENESIS_SCCACHE} "${D_ENV}")
    else()
        unset(ENV{MIDIGENESIS_SCCACHE})
    endif()
    set(MIDIGENESIS_COMPILER_CACHE ON)
    set(CMAKE_GENERATOR "${D_GENERATOR}")
    set(CMAKE_CXX_COMPILER_ID MSVC)
    set(MG_SCCACHE_NAMES ${D_NAMES})
    set(CMAKE_PROGRAM_PATH "${stub_dir}")
    unset(CMAKE_CXX_COMPILER_LAUNCHER)
    unset(CMAKE_C_COMPILER_LAUNCHER)
    unset(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
    mg_configure_compiler_cache()
    set(got "status=${MG_COMPILER_CACHE_STATUS} launcher=${CMAKE_CXX_COMPILER_LAUNCHER} detail=${MG_COMPILER_CACHE_DETAIL}")
    if(NOT MG_COMPILER_CACHE_STATUS STREQUAL D_EXPECT_STATUS
       OR NOT "${CMAKE_CXX_COMPILER_LAUNCHER}" STREQUAL "${D_EXPECT_LAUNCHER}"
       OR (NOT D_EXPECT_STATUS STREQUAL "active" AND (DEFINED CMAKE_C_COMPILER_LAUNCHER OR DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT))
       OR (D_EXPECT_DETAIL AND NOT MG_COMPILER_CACHE_DETAIL MATCHES "${D_EXPECT_DETAIL}"))
        _mg_fail("sccache_optin: ${label}: got ${got}; expected status=${D_EXPECT_STATUS} launcher=${D_EXPECT_LAUNCHER} detail~${D_EXPECT_DETAIL}")
    else()
        message(STATUS "sccache_optin: ${label}: ${got}")
    endif()
endfunction()

if(CMAKE_HOST_WIN32)
    set(stub "${stub_dir}/${stub_name}.exe")
else()
    set(stub "${stub_dir}/${stub_name}")
endif()
# 2. Not opted in: nothing changes even when a cache program is present.
decide(not-requested-stub-present VAR OFF GENERATOR Ninja NAMES ${stub_name}
       EXPECT_STATUS not-requested EXPECT_LAUNCHER "" EXPECT_DETAIL "MIDIGENESIS_SCCACHE=ON")
# 3. Opted in (cache variable), sccache absent: no change, one status line.
decide(absent-cache-var VAR ON GENERATOR Ninja NAMES mg_optin_no_such_cache_tool
       EXPECT_STATUS absent EXPECT_LAUNCHER "" EXPECT_DETAIL "nothing changed")
# 4. Opted in through the environment variable only, absent.
decide(absent-env-var ENV ON GENERATOR "Visual Studio 18 2026" NAMES mg_optin_no_such_cache_tool
       EXPECT_STATUS absent EXPECT_LAUNCHER "")
# 5. Environment says ON but the cache variable says OFF: the cache variable wins.
decide(cache-var-wins VAR OFF ENV ON GENERATOR Ninja NAMES ${stub_name} EXPECT_STATUS not-requested EXPECT_LAUNCHER "")
# 6. Visual Studio generator with the program present: reported, never used, Ninja named.
decide(visual-studio-stub VAR ON GENERATOR "Visual Studio 18 2026" NAMES ${stub_name}
       EXPECT_STATUS unsupported-generator EXPECT_LAUNCHER "" EXPECT_DETAIL "Ninja")
# 7. Ninja with the program present: launcher set.
decide(ninja-stub VAR ON GENERATOR Ninja NAMES ${stub_name} EXPECT_STATUS active EXPECT_LAUNCHER "${stub}"
       EXPECT_DETAIL "SCCACHE_DIR")
unset(ENV{MIDIGENESIS_SCCACHE})

# 8. The module never runs, downloads or fetches anything, and writes no MSBuild props (no CLToolExe route).
file(READ "${module}" text)
string(REGEX REPLACE "(^|\n)#[^\n]*" "" code "${text}")
if(code MATCHES "execute_process|file[(]DOWNLOAD|ExternalProject|FetchContent|CLToolExe|CLToolPath|Directory\\.Build\\.props")
    _mg_fail("sccache_optin: the module must not run, download or fetch anything, nor write MSBuild compiler props")
endif()

# 9. The real configured tree: on a host without sccache (or without the opt-in) nothing changed.
file(STRINGS "${REAL_CACHE}" lines REGEX "^(MG_COMPILER_CACHE_STATUS|CMAKE_GENERATOR|MIDIGENESIS_SCCACHE|CMAKE_CXX_COMPILER_LAUNCHER|CMAKE_C_COMPILER_LAUNCHER):")
set(real_status "")
set(real_gen "")
set(real_launcher "")
foreach(l IN LISTS lines)
    if(l MATCHES "^MG_COMPILER_CACHE_STATUS:[A-Z]+=(.*)$")
        set(real_status "${CMAKE_MATCH_1}")
    elseif(l MATCHES "^CMAKE_GENERATOR:[A-Z]+=(.*)$")
        set(real_gen "${CMAKE_MATCH_1}")
    elseif(l MATCHES "^CMAKE_C(XX)?_COMPILER_LAUNCHER:[A-Z]+=(.+)$")
        set(real_launcher "${CMAKE_MATCH_2}")
    endif()
endforeach()
get_filename_component(real_dir "${REAL_CACHE}" DIRECTORY)
if(real_status STREQUAL "")
    _mg_fail("sccache_optin: MG_COMPILER_CACHE_STATUS missing from ${REAL_CACHE}")
elseif(real_status MATCHES "^(not-requested|absent|disabled)$" AND NOT real_launcher STREQUAL "")
    _mg_fail("sccache_optin: real tree status ${real_status} but a compiler launcher '${real_launcher}' is set")
elseif(real_gen MATCHES "Visual Studio" AND real_status STREQUAL "active")
    _mg_fail("sccache_optin: a Visual Studio tree cannot have an active compiler launcher")
elseif(EXISTS "${real_dir}/Directory.Build.props")
    _mg_fail("sccache_optin: ${real_dir}/Directory.Build.props exists; the build writes no MSBuild compiler props")
else()
    message(STATUS "sccache_optin: real tree (${real_gen}) status ${real_status}, no launcher, no MSBuild props")
endif()

# 10. CI is the only place that downloads sccache: the workflow pins a version, checks the archive's SHA-256 before use
#     and opts in through MIDIGENESIS_SCCACHE with the Ninja CI presets; no CMake file downloads it.
set(workflow "${CMAKE_CURRENT_LIST_DIR}/../../.github/workflows/windows-ci.yml")
if(EXISTS "${workflow}")
    file(READ "${workflow}" wf)
    foreach(re IN ITEMS "SCCACHE_VERSION: v[0-9]+[.][0-9]+[.][0-9]+"
                        "SCCACHE_ZIP_SHA256: [0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]"
                        "Get-FileHash -Algorithm SHA256"
                        "-ne [$]env:SCCACHE_ZIP_SHA256"
                        "MIDIGENESIS_SCCACHE: 'ON'"
                        "SCCACHE_GHA_ENABLED: 'true'"
                        "--preset windows-msvc-ci-ninja")
        if(NOT wf MATCHES "${re}")
            _mg_fail("sccache_optin: CI workflow lacks '${re}'")
        endif()
    endforeach()
endif()
file(GLOB_RECURSE cmake_files "${CMAKE_CURRENT_LIST_DIR}/../../cmake/*.cmake")
list(APPEND cmake_files "${CMAKE_CURRENT_LIST_DIR}/../../CMakeLists.txt")
foreach(f IN LISTS cmake_files)
    file(READ "${f}" t)
    if(t MATCHES "sccache[^\n]*(DOWNLOAD|https?://)|(DOWNLOAD|https?://)[^\n]*sccache")
        _mg_fail("sccache_optin: ${f} downloads sccache; only CI may")
    endif()
endforeach()

get_property(failures GLOBAL PROPERTY MG_BUILD_TEST_FAILURES)
list(LENGTH failures n)
if(n GREATER 0)
    message(FATAL_ERROR "sccache_optin: ${n} failure(s)")
endif()
message(STATUS "sccache_optin: OK")
