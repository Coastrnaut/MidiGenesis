# MG-893 cli.r6_studio_export_originality: `studio export --format package --originality-screen` writes the studio
# window's bundle (BundleOptions.originalityScreen, no reference sources: outcome not_screened): originality_screen.json is
# written and listed in the bundle manifest.json, two runs are byte-identical, the run without the option has no such file,
# the option with another format is the usage error studio.usage.originality_screen (exit 2, nothing written) and
# --dry-run writes nothing. Byte equality with the window's own export path: cli.r6_parity_golden. Inputs: -DCORE=
# (midigenesis_studio_core) -DFIXTURES= -DWORK=. Offline.
cmake_minimum_required(VERSION 3.25)
foreach(v CORE FIXTURES WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r6_studio_export_originality: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
set(song "${FIXTURES}/r6/main/songs/main-01.mgl")

function(export_to out_var rc_var dir)
    file(MAKE_DIRECTORY "${dir}")
    execute_process(COMMAND "${CORE}" studio export --input "${song}" --out "${dir}" ${ARGN} --json
                    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 600)
    set(${out_var} "${_out}${_err}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

# Hash every file of a folder as "rel=sha" lines (sorted).
function(tree_hashes out_var dir)
    file(GLOB_RECURSE files RELATIVE "${dir}" "${dir}/*")
    list(SORT files)
    set(lines "")
    foreach(f IN LISTS files)
        file(SHA256 "${dir}/${f}" h)
        string(APPEND lines "${f}=${h}\n")
    endforeach()
    set(${out_var} "${lines}" PARENT_SCOPE)
endfunction()

# 1. With the option, twice.
foreach(i 1 2)
    export_to(o${i} rc${i} "${WORK}/on${i}" --format package --originality-screen)
    if(NOT rc${i} EQUAL 0)
        fail("package --originality-screen run ${i}: exit ${rc${i}}: ${o${i}}")
    endif()
endforeach()
set(bundle "${WORK}/on1/song")
if(NOT EXISTS "${bundle}/originality_screen.json")
    fail("no originality_screen.json in the bundle")
else()
    file(READ "${bundle}/originality_screen.json" scr)
    string(JSON schema ERROR_VARIABLE e GET "${scr}" schema)
    string(JSON outcome ERROR_VARIABLE e2 GET "${scr}" outcome)
    if(NOT schema STREQUAL "midigenesis.originality_screen/1" OR NOT outcome STREQUAL "not_screened")
        fail("originality_screen.json schema '${schema}' outcome '${outcome}', expected midigenesis.originality_screen/1 and not_screened")
    endif()
endif()
if(EXISTS "${bundle}/manifest.json")
    file(READ "${bundle}/manifest.json" man)
    if(NOT man MATCHES "originality_screen\\.json")
        fail("the bundle manifest.json does not list originality_screen.json")
    endif()
else()
    fail("no bundle manifest.json")
endif()
if(NOT o1 MATCHES "song/originality_screen\\.json")
    fail("the export result does not list song/originality_screen.json")
endif()
# The bundle folder (the export manifest beside it names the revision id, fresh per --input run).
tree_hashes(t1 "${WORK}/on1/song")
tree_hashes(t2 "${WORK}/on2/song")
if(NOT t1 STREQUAL t2)
    fail("two --originality-screen exports differ")
endif()

# 2. Without the option: no screen report.
export_to(o0 rc0 "${WORK}/off" --format package)
if(NOT rc0 EQUAL 0 OR EXISTS "${WORK}/off/song/originality_screen.json")
    fail("package without the option: exit ${rc0} or an originality_screen.json was written")
endif()

# 3. Another format: usage error, nothing written.
export_to(ou ru "${WORK}/mid" --format mid --originality-screen)
file(GLOB written "${WORK}/mid/*")
if(NOT ru EQUAL 2 OR NOT ou MATCHES "studio\\.usage\\.originality_screen" OR written)
    fail("--format mid --originality-screen: exit ${ru}, written '${written}', output ${ou}")
endif()

# 4. Dry run: nothing written.
export_to(od rd "${WORK}/dry" --format package --originality-screen --dry-run)
file(GLOB written "${WORK}/dry/*")
if(NOT rd EQUAL 0 OR written)
    fail("--dry-run: exit ${rd}, written '${written}'")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "r6_studio_export_originality: FAILED (${_failures})")
endif()
message(STATUS "r6_studio_export_originality: OK (screen not_screened, listed, repeatable; off unchanged; mid refused; dry run)")
