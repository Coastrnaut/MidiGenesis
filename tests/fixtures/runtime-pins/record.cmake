# Chore C48-2: record a runtime pin set on the runtime it is for (Linux glibc, macOS libsystem_m), then verify it.
#
#   cmake -DLABEL=<folder name> -DCORE_TESTS=<mg_core_tests> -DSTUDIO_CORE=<midigenesis_studio_core>
#         -DLEGACY=<midigenesis> [-DPYTHON=<CPython 3.12>] -P tests/fixtures/runtime-pins/record.cmake
#
# Without -DPYTHON (lead decision 2026-12-07: no CPython 3.12 on the host) only the C++ values are recorded (libm through
# mg_core_tests, midigenesis_studio_core and midigenesis): no stats-pins/ and no power_reference.json, and runtime.json
# "python" says "not recorded"; on that runtime the stats.py oracle checks then report Not Run (never pass or fail).
#
# Writes tests/fixtures/runtime-pins/<LABEL>/ (refused when it exists, or when this is the Windows pins' runtime):
#   runtime.json        the runtime name as mathRuntime() prints it (C++ and Python must agree), Python and OS
#   stats-pins/         make_pins.py --write --out (the stats.py oracle on this runtime; all files)
#   power_reference.json  power_reference.py on this runtime, only when it differs from tests/r6/stats/power_reference.json
#   metrics/baseline_v1.txt  metric_tool freeze, only when it differs from tests/fixtures/metrics/baseline_v1.txt
#   stats-captures/     the `studio stats` results (midigenesis_studio_core) that differ from tests/r6/stats/r7/captures
#   goldens/<path>      the outputs of cli.r6_studio_analyze_seeds, cli.r6_studio_analyze_composite and cli.r7_seam_table
#                       that differ from the Windows file <path> (runtime_pins.cmake; midigenesis_studio_core for both hosts)
# then runs the checks that read the set (make_pins check (with Python; without it the oracle checks must say Not Run), r7_stats_check python_math/python_rng/power/multiverse,
# metric_tool check, stats_cli for every group) and core.r7_stats_runtime_pins (every decision identical to the Windows
# files). A set is committed only when every check passes; a decision that differs is never pinned. Values come only
# from programs run here; nothing is typed in. Development and synthetic inputs only; offline.
cmake_minimum_required(VERSION 3.25)

foreach(_v LABEL CORE_TESTS STUDIO_CORE LEGACY)
    if(NOT ${_v})
        message(FATAL_ERROR "record: pass -D${_v}=...")
    endif()
endforeach()
# Every path argument must be absolute: a relative one resolves against whatever folder cmake runs in. LABEL is a
# folder name checked below, and the set folder is always tests/fixtures/runtime-pins/<LABEL>.
foreach(_v CORE_TESTS STUDIO_CORE LEGACY PYTHON)
    if(DEFINED ${_v} AND NOT "${${_v}}" STREQUAL "" AND NOT IS_ABSOLUTE "${${_v}}")
        message(FATAL_ERROR "record: -D${_v}=${${_v}} is a relative path; pass an absolute path")
    endif()
endforeach()
if(NOT LABEL MATCHES "^[a-z0-9][a-z0-9._-]*$")
    message(FATAL_ERROR "record: LABEL '${LABEL}' must be lower-case letters, digits, '.', '_' or '-'")
endif()
set(_nopy OFF)
if(NOT PYTHON)
    set(_nopy ON)
endif()
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(SET "${CMAKE_CURRENT_LIST_DIR}/${LABEL}")
set(R7 "${ROOT}/tests/r6/stats/r7")
if(EXISTS "${SET}")
    message(FATAL_ERROR "record: ${SET} exists; record into a new label (an existing set is never overwritten)")
endif()

execute_process(COMMAND "${CORE_TESTS}" r7_stats_check math_runtime OUTPUT_VARIABLE _cpp RESULT_VARIABLE _rc OUTPUT_STRIP_TRAILING_WHITESPACE)
file(READ "${R7}/pins/crt.json" _crt)
string(JSON _windows GET "${_crt}" math_runtime)
string(JSON _winpy GET "${_crt}" python)
string(REGEX MATCH "^[0-9]+\\.[0-9]+" _winpy "${_winpy}")
if(NOT _rc EQUAL 0 OR _cpp STREQUAL "")
    message(FATAL_ERROR "record: mg_core_tests r7_stats_check math_runtime failed (exit ${_rc})")
endif()
if(_nopy)
    cmake_host_system_information(RESULT _osn QUERY OS_NAME)
    cmake_host_system_information(RESULT _osr QUERY OS_RELEASE)
    cmake_host_system_information(RESULT _osp QUERY OS_PLATFORM)
    set(_os "${_osn} ${_osr} ${_osp}")
    set(_pyver "not recorded")
    set(_pyjson "not recorded: no CPython ${_winpy} on the host; the stats.py oracle checks are Not Run on this runtime")
else()
    execute_process(COMMAND "${PYTHON}" -I -c "import sys; sys.path.insert(0, sys.argv[1]); import evidence, platform; print(evidence.math_runtime()); print(platform.python_version()); print(platform.platform(terse=True))"
                            "${ROOT}/scripts/experiments" OUTPUT_VARIABLE _py RESULT_VARIABLE _rp OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REPLACE "\n" ";" _py "${_py}")
    list(GET _py 0 _pyrt)
    list(GET _py 1 _pyver)
    list(GET _py 2 _os)
    if(NOT _rp EQUAL 0 OR NOT _cpp STREQUAL _pyrt)
        message(FATAL_ERROR "record: the C++ runtime '${_cpp}' and Python's '${_pyrt}' must be read and equal")
    endif()
    # The stats.py oracle is pinned to the CPython version of the Windows pins (major.minor, lead decision 2026-12-07): a
    # set made with another CPython (3.15 changed math.lgamma) would pin the interpreter, not the C runtime: refused.
    string(REGEX MATCH "^[0-9]+\\.[0-9]+" _ourpy "${_pyver}")
    if(NOT _winpy STREQUAL _ourpy)
        message(FATAL_ERROR "record: Python ${_pyver}; the oracle is pinned to CPython ${_winpy} (pass -DPYTHON=<a CPython ${_winpy} interpreter>, or leave -DPYTHON out to record the C++ values only)")
    endif()
    set(_pyjson "${_pyver}")
endif()
if(_cpp STREQUAL _windows OR _cpp MATCHES "unknown$")
    message(FATAL_ERROR "record: runtime '${_cpp}' is the Windows pins' runtime or unnamed; no set is recorded for it")
endif()
message("record: math runtime ${_cpp}, Python ${_pyver}, ${_os} -> ${SET}")

file(MAKE_DIRECTORY "${SET}/stats-captures" "${SET}/metrics")
string(TIMESTAMP _day "%Y-%m-%d" UTC)
file(WRITE "${SET}/runtime.json" "{\n \"math_runtimes\": [\n  \"${_cpp}\"\n ],\n \"python\": \"${_pyjson}\",\n \"recorded\": \"${_day}, tests/fixtures/runtime-pins/record.cmake: ${_os}, Python ${_pyver}\",\n \"rule\": \"on a listed runtime every file here is compared exactly; every decision equals the Windows pins and expected files (core.r7_stats_runtime_pins); the Windows files and the 4 ULP rule of docs/lab/paper/v2/reproduction-rules.md section 2a are unchanged\",\n \"schema\": \"mg.runtime_pins/1\"\n}\n")

set(_bad 0)
macro(step label)
    execute_process(COMMAND ${ARGN} OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _r)
    if(NOT _r EQUAL 0)
        message("record: ${label}: FAIL (exit ${_r})\n${_o}${_e}")
        math(EXPR _bad "${_bad} + 1")
    else()
        message("record: ${label}: ok")
    endif()
endmacro()

# ---- recording ----
if(_nopy)
    message("record: no -DPYTHON: stats.py oracle files (stats-pins/, power_reference.json) not recorded")
else()
step("stats.py pins" "${PYTHON}" -I "${R7}/make_pins.py" --write --out "${SET}/stats-pins")
execute_process(COMMAND "${PYTHON}" -I -c "import sys, json; sys.path.insert(0, sys.argv[1]); import power_reference as P; sys.stdout.write(json.dumps(P.table(), indent=2, sort_keys=True) + '\\n')"
                        "${ROOT}/tests/r6/stats" OUTPUT_VARIABLE _pr RESULT_VARIABLE _r)
file(READ "${ROOT}/tests/r6/stats/power_reference.json" _prw)
string(REPLACE "\r\n" "\n" _prw "${_prw}")
if(NOT _r EQUAL 0)
    message("record: power_reference.py: FAIL")
    math(EXPR _bad "${_bad} + 1")
elseif(NOT _pr STREQUAL _prw)
    file(WRITE "${SET}/power_reference.json" "${_pr}")
    message("record: power_reference.json differs on this runtime: recorded")
endif()
endif()
step("metric baseline" "${CORE_TESTS}" metric_tool freeze "${SET}/metrics/baseline_v1.txt")
file(READ "${SET}/metrics/baseline_v1.txt" _mb)
file(READ "${ROOT}/tests/fixtures/metrics/baseline_v1.txt" _mbw)
string(REPLACE "\r\n" "\n" _mbw "${_mbw}")
string(REPLACE "\r\n" "\n" _mb "${_mb}")
if(_mb STREQUAL _mbw)
    file(REMOVE_RECURSE "${SET}/metrics")
else()
    message("record: metrics/baseline_v1.txt differs on this runtime: recorded")
endif()
set(_groups describe paired proportion association adjust bootstrap power multiverse validate)
foreach(_g IN LISTS _groups)
    # the result is recorded wherever it differs from the Windows capture; this pass may report those differences
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DWS=${STUDIO_CORE}" "-DCORE=${STUDIO_CORE}" -DGROUP=${_g} "-DRECORD_SET=${SET}"
                            "-DWORK=${SET}/../.record-work/${_g}" -P "${R7}/stats_cli.cmake" OUTPUT_QUIET ERROR_QUIET)
endforeach()
set(_fx "${ROOT}/tests/fixtures")
set(_golden_scripts
    "seeds|${ROOT}/tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake"
    "composite|${ROOT}/tests/cli/studio/album_export/r6_studio_analyze_composite.cmake"
    "seam|${ROOT}/tests/cli/studio/analyze_outputs/seam_table_cli.cmake")
foreach(_gs IN LISTS _golden_scripts)
    string(REPLACE "|" ";" _gs "${_gs}")
    list(GET _gs 0 _gn)
    list(GET _gs 1 _gp)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DWS=${STUDIO_CORE}" "-DCORE=${STUDIO_CORE}" "-DLEGACY=${LEGACY}" "-DFIXTURES=${_fx}"
                            "-DGOLDEN_DIR=${_fx}/r6_registry_report" "-DRECORD_SET=${SET}" "-DSONG_MAKER=${CORE_TESTS}"
                            "-DWORK=${SET}/../.record-work/${_gn}" -P "${_gp}"
                            OUTPUT_QUIET ERROR_QUIET)
endforeach()
file(REMOVE_RECURSE "${SET}/../.record-work")
file(GLOB_RECURSE _golds "${SET}/goldens/*")
list(LENGTH _golds _ngolds)
message("record: ${_ngolds} cmake-test goldens differ on this runtime: recorded")
file(GLOB _caps "${SET}/stats-captures/*.json")
list(LENGTH _caps _ncaps)
message("record: ${_ncaps} studio stats captures differ on this runtime: recorded")

# ---- verification (reads the set) ----
# without -DPYTHON the oracle checks must say Not Run for this set (never compare with the Windows pins or pass)
macro(oracle_step label)
    if(_nopy)
        execute_process(COMMAND ${ARGN} OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _r)
        if(_r EQUAL 0 AND _o MATCHES ": Not Run \\(runtime pin set ${LABEL} ")
            message("record: ${label}: Not Run (no stats.py oracle files), as required")
        else()
            message("record: ${label}: FAIL (expected Not Run for set ${LABEL}; exit ${_r})\n${_o}${_e}")
            math(EXPR _bad "${_bad} + 1")
        endif()
    else()
        step("${label}" ${ARGN})
    endif()
endmacro()
if(NOT _nopy)
    step("make_pins.py check" "${PYTHON}" -I "${R7}/make_pins.py")
endif()
oracle_step("r7_stats_check python_math" "${CORE_TESTS}" r7_stats_check python_math "${R7}/pins")
oracle_step("r7_stats_check python_math --crt (forged)" "${CORE_TESTS}" r7_stats_check python_math "${R7}/pins" --crt "ucrtbase 0.0.0.0")
oracle_step("r7_stats_check python_rng" "${CORE_TESTS}" r7_stats_check python_rng "${R7}/pins")
step("r7_stats_check draw_order" "${CORE_TESTS}" r7_stats_check draw_order "${R7}/pins")
oracle_step("r7_stats_check power" "${CORE_TESTS}" r7_stats_check power "${R7}/pins" "${ROOT}/tests/r6/stats/power_reference.json")
oracle_step("r7_stats_check multiverse" "${CORE_TESTS}" r7_stats_check multiverse "${R7}/pins" "${ROOT}/tests/r6/stats/multiverse_reference.json" "${R7}/data")
step("metric_tool check" "${CORE_TESTS}" metric_tool check "${ROOT}")
foreach(_g IN LISTS _groups)
    step("stats_cli ${_g}" "${CMAKE_COMMAND}" "-DWS=${STUDIO_CORE}" "-DCORE=${STUDIO_CORE}" -DGROUP=${_g} "-DCORE_TESTS=${CORE_TESTS}"
         "-DWORK=${SET}/../.record-work/${_g}" -P "${R7}/stats_cli.cmake")
endforeach()
foreach(_gs IN LISTS _golden_scripts)
    string(REPLACE "|" ";" _gs "${_gs}")
    list(GET _gs 0 _gn)
    list(GET _gs 1 _gp)
    step("${_gn} goldens" "${CMAKE_COMMAND}" "-DWS=${STUDIO_CORE}" "-DCORE=${STUDIO_CORE}" "-DLEGACY=${LEGACY}" "-DFIXTURES=${_fx}"
         "-DGOLDEN_DIR=${_fx}/r6_registry_report" "-DCORE_TESTS=${CORE_TESTS}" "-DWORK=${SET}/../.record-work/${_gn}" -P "${_gp}")
endforeach()
file(REMOVE_RECURSE "${SET}/../.record-work")
step("decisions identical to the Windows files (core.r7_stats_runtime_pins)" "${CORE_TESTS}" r7_stats_check runtime_pins "${ROOT}")
message("${_o}")
if(_bad GREATER 0)
    message(FATAL_ERROR "record: ${_bad} step(s) failed; do not commit ${SET} (send the whole output instead)")
endif()
message("record: OK; commit or send the whole folder ${SET}")
