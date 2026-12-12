# MG-722 (R6-139) cli.r6_validity_outcomes: outcomes and exit codes of `studio validity` through the one R6-061 table.
#  - usage errors exit 2 with a studio.usage.* code: unknown metric, relation, component, construct; --cases 0, 10001
#    and x; level 6; an empty metric list; --metrics with --component canary; a positional word; levels and matrix
#    without a song;
#  - a missing input file exits 3, an unparsable request envelope exits 4, a song plan with errors exits 5
#    (ws.import.plan), an existing counterexample file without --overwrite exits 7, a missing --out folder exits 3;
#  - levels (one construct, six levels) and matrix on a fixture song: exit 0, outcome pass, the table shapes of the
#    contract, two runs byte-identical;
#  - offline: the handler source includes no network, process or provider header, and the catalog records side
#    effect read with no consent or budget need.
# Inputs: -DWS=<midigenesis_ws> -DSONG=<a main fixture .mgl> -DSOURCE=<src/cli/studio/studio_validity.cpp> -DWORK=<dir>.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/validity_common.cmake")

# ---- usage errors ----
expect_rc("unknown metric" 2 studio.usage.metric validity metamorphic --metrics no.such_metric --json)
expect_rc("unknown relation" 2 studio.usage.relation validity metamorphic --relation rotate --json)
expect_rc("unknown component" 2 studio.usage.params validity metamorphic --component engine --json)
expect_rc("cases 0" 2 studio.usage.cases validity metamorphic --cases 0 --json)
expect_rc("cases 10001" 2 studio.usage.cases validity metamorphic --cases 10001 --json)
expect_rc("cases x" 2 studio.usage.cases validity metamorphic --cases x --json)
expect_rc("empty metric list" 2 studio.usage.metric validity metamorphic --metrics , --json)
expect_rc("metrics with canary" 2 studio.usage.component validity metamorphic --component canary --metrics melody.stepwise_ratio --json)
expect_rc("positional word" 2 studio.usage.params validity metamorphic extra --json)
expect_rc("unknown construct" 2 studio.usage.construct validity levels --input "${SONG}" --construct swing --json)
expect_rc("level 6" 2 studio.usage.level validity levels --input "${SONG}" --levels 6 --json)
expect_rc("levels without song" 2 studio.usage.song validity levels --json)
expect_rc("matrix without song" 2 studio.usage.song validity matrix --json)
expect_rc("matrix unknown metric" 2 studio.usage.metric validity matrix --input "${SONG}" --metrics no.such_metric --json)

# ---- input and output errors ----
expect_rc("missing input" 3 "" validity matrix --input "${WORK}/no-such-song.mgl" --json)
file(WRITE "${WORK}/bad-request.json" "{\"command\": ")
expect_rc("unparsable request" 4 studio.parse.json --request "${WORK}/bad-request.json" --json)
file(WRITE "${WORK}/bad-plan.mgl" "SONG \"x\"\nTRACK ((( broken\n")
expect_rc("plan with errors" 5 ws.import.plan validity matrix --input "${WORK}/bad-plan.mgl" --json)
expect_rc("missing out folder" 3 studio.io.output validity metamorphic --component canary --out "${WORK}/no-such-folder" --json)
file(MAKE_DIRECTORY "${WORK}/cx")
expect_rc("first canary" 0 "" validity metamorphic --component canary --out "${WORK}/cx" --json)
expect_rc("existing file" 7 studio.output.exists validity metamorphic --component canary --out "${WORK}/cx" --json)
expect_rc("dry run over existing" 7 studio.output.exists validity metamorphic --component canary --out "${WORK}/cx" --dry-run --json)
file(MAKE_DIRECTORY "${WORK}/dry")
expect_rc("dry run" 0 "" validity metamorphic --component canary --out "${WORK}/dry" --dry-run --json)
file(GLOB _dry "${WORK}/dry/*")
if(_dry)
    fail("dry run wrote ${_dry}")
endif()

# ---- levels ----
set(_largs validity levels --input "${SONG}" --construct repetition --metrics melody.stepwise_ratio,harmony.scale_alignment --seed 7 --clock 2026-01-01T00:00:00Z --json)
run_ws(_l1 _rc ${_largs})
run_ws(_l2 _rc2 ${_largs})
if(NOT _rc EQUAL 0 OR NOT _rc2 EQUAL 0 OR NOT _l1 STREQUAL _l2)
    fail("levels: exit ${_rc}/${_rc2} or JSON differs between two runs")
endif()
result_get(_outcome "${_l1}" outcome)
result_get(_pieces "${_l1}" pieces)
string(JSON _np LENGTH "${_pieces}")
if(NOT _outcome STREQUAL "pass" OR NOT _np EQUAL 6)
    fail("levels: outcome '${_outcome}', ${_np} pieces (expected pass and 6)")
endif()
result_get(_l0 "${_l1}" pieces 0 piece_sha256)
result_get(_in "${_l1}" input_sha256)
if(NOT _l0 STREQUAL _in)
    fail("levels: level 0 piece ${_l0} differs from the input ${_in}")
endif()
result_get(_series "${_l1}" song repetition melody.stepwise_ratio)
string(JSON _ns ERROR_VARIABLE _e LENGTH "${_series}")
if(_e OR NOT _ns EQUAL 6)
    fail("levels: song table series has '${_ns}' values, expected 6")
endif()
result_get(_nv "${_l1}" pieces 5 values)
string(JSON _nvn LENGTH "${_nv}")
if(NOT _nvn EQUAL 2)
    fail("levels: piece row has ${_nvn} values, expected 2 (one per column)")
endif()

# ---- matrix ----
run_ws(_x1 _rc validity matrix --input "${SONG}" --seed 7 --clock 2026-01-01T00:00:00Z --json)
run_ws(_x2 _rc2 validity matrix --input "${SONG}" --seed 7 --clock 2026-01-01T00:00:00Z --json)
if(NOT _rc EQUAL 0 OR NOT _x1 STREQUAL _x2)
    fail("matrix: exit ${_rc} or JSON differs between two runs")
endif()
result_get(_outcome "${_x1}" outcome)
result_get(_cols "${_x1}" columns)
result_get(_vals "${_x1}" pieces 0 values)
result_get(_song "${_x1}" song values)
string(JSON _nc LENGTH "${_cols}")
string(JSON _nv LENGTH "${_vals}")
if(NOT _outcome STREQUAL "pass" OR _nc LESS 100 OR NOT _nc EQUAL _nv OR NOT _song STREQUAL _vals)
    fail("matrix: outcome '${_outcome}', ${_nc} columns, ${_nv} values, song row equal: ${_song} vs ${_vals}")
endif()

# ---- offline ----
file(READ "${SOURCE}" _src)
foreach(_bad winsock WinHttp wininet QNetwork QTcp QProcess CreateProcess ShellExecute curl popen)
    string(FIND "${_src}" "${_bad}" _p)
    if(NOT _p EQUAL -1)
        fail("offline: handler source mentions ${_bad}")
    endif()
endforeach()
string(REGEX MATCHALL "#include [<\"][^>\"]+[>\"]" _incs "${_src}")
foreach(_i IN LISTS _incs)
    if(_i MATCHES "provider|network|http|process|ai/")
        fail("offline: handler includes ${_i}")
    endif()
endforeach()
foreach(_cmd metamorphic levels matrix)
    run_ws(_h _rc validity ${_cmd} --help --json)
    string(JSON _cmds ERROR_VARIABLE _e GET "${_h}" result commands)
    string(JSON _se ERROR_VARIABLE _e GET "${_cmds}" 0 side_effect)
    string(JSON _nc ERROR_VARIABLE _e2 GET "${_cmds}" 0 needs consent)
    string(JSON _nb ERROR_VARIABLE _e3 GET "${_cmds}" 0 needs budget)
    if(NOT _se STREQUAL "read" OR NOT _nc STREQUAL "OFF" OR NOT _nb STREQUAL "OFF")
        fail("catalog: validity ${_cmd} side effect '${_se}', consent '${_nc}', budget '${_nb}'")
    endif()
endforeach()

finish(r6_validity_outcomes)
