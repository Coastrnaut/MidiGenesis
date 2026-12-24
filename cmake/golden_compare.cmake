# Golden compare (owner decision 446, dialogue A, item A9; B12.1, B12.3, B20.1): does a new build still make the golden
# songs, byte for byte? Report only: research judges each changed hash as a fault or a named change.
#
#   cmake -DBIN=<folder with midigenesis.exe> -DSHA=<commit the binaries were built from>
#         [-DOUT=C:/GIT/MidiGenesis-tmp/golden] [-DMUSIC=<Music's golden folder>] [-DRESEARCH=<research's golden folder>]
#         [-DTIMEOUT=120] -P cmake/golden_compare.cmake
#
# MUSIC defaults to C:/GIT/MidiGenesis-out/runs/info/golden and RESEARCH to C:/GIT/MidiGenesis-out/golden/research-combined.
# Both are read only: the script opens only the files named below and writes nothing there.
#
# First the script copies midigenesis.exe and every .dll beside it into OUT/bin-<SHA>/ and runs only that copy (never
# a program in a gate worktree or a slot build). A bin-<SHA> folder that already holds another midigenesis.exe is
# refused. Every program runs with QT_QPA_PLATFORM=offscreen, a PATH of the copy folder and the Windows folder only (so
# no claude program can be found), the API-key variables removed, and a time bound of TIMEOUT seconds. Nothing here
# connects, sends or pays: the only programs are `mgl compile`, `midi-export` and `factory plan` (which sends nothing).
# While the build-token folder (MG_BUILD_TOKEN_DIR, default <repo>/.claude/worktrees/build-tokens) holds QUIET, the
# script refuses to start (exit 2).
#
# What each list says, and what the script re-makes from it:
#   Music, golden.tsv (what, chart, dialect, chart_sha256, midi_sha256, build_sha256, note): one item per chart.
#     The chart's own bytes must still have chart_sha256, or the item is an error. With dialect funk or industrial,
#     `midigenesis midi-export CHART --dialect D --out OUT.mid` (golden.tsv names no other option, so none is given) and
#     the MIDI is compared with midi_sha256. Any other dialect text (for example "(as its run.json)") does not say how
#     the MIDI was made: refused. A row with no midi_sha256 (a held chart) is exported, or refused when the program
#     refuses it; it has nothing to compare. build_sha256 is reported in the reason column only.
#   Music, plan/expected.json: `midigenesis factory plan --arm arm.json --pool pool.json --run <new folder>` with copies
#     of the three plan files (each must still have its files_sha256). The run.json it writes gives pool_sha256 and the
#     first cell's request_sha256, brief_sha256 and system_sha256; each is one item.
#   Research, SHA256SUMS: one item per .mid. Its README says how they were made only for these:
#     NAME.mid with NAME.mgl beside it: "compiled with seed 1", so `midigenesis mgl compile NAME.mgl --out OUT.mid
#     --seed 1`; s4-chart-bend-ring.mid: "s4-chart-bend-ring.mgchart (funk, CHART 3)" and "Chart lint and export", so
#     `midi-export s4-chart-bend-ring.mgchart --dialect funk`. s6-drums-swing-tempo.mid was made with beat-feel, whose
#     --track the README does not name, and the README does not say which file and options made each other file
#     (the s3 bases and plans, the s6 straight and delay files): refused.
#
# Results, one row each in OUT/compare-<SHA>.tsv (list, item, expected, got, result, reason):
#   same      the new output has the recorded hash
#   changed   it has another hash
#   refused   not re-made: the list does not say how it was made (the reason says what is missing), or, for a row with
#             nothing recorded to compare, the program refused it
#   exported  made, but the list records no hash to compare it with (the output stays in the work folder)
#   missing   an input the list names is not there, or the program ended well but wrote no output
#   error     the program failed or ran over its time bound, or an input no longer has its recorded hash
# The last line printed, also written to OUT/compare-<SHA>-summary.txt, is
#   "golden compare <SHA>: N items, S same, C changed, R refused, X exported, M missing, E error".
# Outputs: OUT/bin-<SHA>/, OUT/work-<SHA>/ (made again on every run) and the two files above. Nothing else is written.
# Exit codes: 0 nothing changed, missing or in error; 1 something changed or is missing; 3 an error; 2 a usage error or
# QUIET, before anything runs.
# Portable rule: standard CMake only (execute_process); no shell.

cmake_minimum_required(VERSION 3.29)

set(_gc_repo "${CMAKE_CURRENT_LIST_DIR}/..")
get_filename_component(_gc_repo "${_gc_repo}" ABSOLUTE)

function(_gc_usage msg)
    message("golden compare: usage error: ${msg}")
    cmake_language(EXIT 2)
endfunction()

foreach(_v BIN SHA)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        _gc_usage("-D${_v} is required")
    endif()
endforeach()
if(NOT SHA MATCHES "^[0-9a-f]+$")
    _gc_usage("-DSHA is a commit in lower-case hex, not '${SHA}'")
endif()
if(NOT DEFINED OUT)
    set(OUT "C:/GIT/MidiGenesis-tmp/golden")
endif()
if(NOT DEFINED MUSIC)
    set(MUSIC "C:/GIT/MidiGenesis-out/runs/info/golden")
endif()
if(NOT DEFINED RESEARCH)
    set(RESEARCH "C:/GIT/MidiGenesis-out/golden/research-combined")
endif()
if(NOT DEFINED TIMEOUT)
    set(TIMEOUT 120)
endif()
foreach(_v OUT MUSIC RESEARCH BIN)
    get_filename_component(${_v} "${${_v}}" ABSOLUTE)
endforeach()
if(NOT EXISTS "${BIN}/midigenesis.exe")
    _gc_usage("no midigenesis.exe in ${BIN}")
endif()
foreach(_in IN ITEMS "${_gc_repo}" "${MUSIC}" "${RESEARCH}")
    string(FIND "${OUT}/" "${_in}/" _p)
    if(_p EQUAL 0)
        _gc_usage("OUT ${OUT} lies inside ${_in}; outputs stay outside the repository and the lists")
    endif()
endforeach()
set(_gc_tokens "$ENV{MG_BUILD_TOKEN_DIR}")
if(_gc_tokens STREQUAL "")
    set(_gc_tokens "${_gc_repo}/.claude/worktrees/build-tokens")
    if(NOT EXISTS "${_gc_tokens}")  # a work copy under .claude/worktrees/<name>: the main checkout's folder
        get_filename_component(_gc_tokens "${_gc_repo}/../build-tokens" ABSOLUTE)
    endif()
endif()
if(EXISTS "${_gc_tokens}/QUIET")
    message("golden compare: refused: ${_gc_tokens}/QUIET is there (a quiet window); nothing was run")
    cmake_language(EXIT 2)
endif()

# ---- copy the programs out
set(_gc_bin "${OUT}/bin-${SHA}")
file(SHA256 "${BIN}/midigenesis.exe" _gc_exe_sha)
if(EXISTS "${_gc_bin}/midigenesis.exe")
    file(SHA256 "${_gc_bin}/midigenesis.exe" _h)
    if(NOT _h STREQUAL _gc_exe_sha)
        _gc_usage("${_gc_bin} already holds another midigenesis.exe (${_h}); use another SHA or remove it")
    endif()
else()
    file(MAKE_DIRECTORY "${_gc_bin}")
    file(GLOB _gc_dlls "${BIN}/*.dll")
    file(COPY "${BIN}/midigenesis.exe" ${_gc_dlls} DESTINATION "${_gc_bin}")
endif()
set(_gc_exe "${_gc_bin}/midigenesis.exe")
set(_gc_windows "$ENV{SystemRoot}")
if(_gc_windows STREQUAL "")
    set(_gc_windows "C:/Windows")
endif()
file(TO_NATIVE_PATH "${_gc_bin}" _gc_bin_native)
file(TO_NATIVE_PATH "${_gc_windows}/System32" _gc_sys_native)
set(_gc_env "${CMAKE_COMMAND}" -E env "PATH=${_gc_bin_native}\;${_gc_sys_native}" QT_QPA_PLATFORM=offscreen
    --unset=ANTHROPIC_API_KEY --unset=ANTHROPIC_AUTH_TOKEN --unset=CLAUDE_API_KEY --unset=OPENAI_API_KEY)

set(_gc_work "${OUT}/work-${SHA}")
file(REMOVE_RECURSE "${_gc_work}")
file(MAKE_DIRECTORY "${_gc_work}")

set(_gc_rows "list\titem\texpected\tgot\tresult\treason\n")
foreach(_r same changed refused exported missing error)
    set(_gc_n_${_r} 0)
endforeach()

# _gc_row(list item expected got result reason)
macro(_gc_row list item expected got result reason)
    string(REPLACE "\t" " " _reason "${reason}")
    string(REPLACE "\n" " " _reason "${_reason}")
    string(APPEND _gc_rows "${list}\t${item}\t${expected}\t${got}\t${result}\t${_reason}\n")
    math(EXPR _gc_n_${result} "${_gc_n_${result}} + 1")
    message("golden compare: ${result}  ${list}  ${item}")
endmacro()

# _gc_run(dir cmd...): runs the copied program in dir; sets _gc_rc and _gc_msg (the first line of its error output)
function(_gc_run dir)
    file(MAKE_DIRECTORY "${dir}")
    execute_process(COMMAND ${_gc_env} "${_gc_exe}" ${ARGN} WORKING_DIRECTORY "${dir}" TIMEOUT ${TIMEOUT}
        RESULT_VARIABLE rc OUTPUT_FILE "${dir}/stdout.txt" ERROR_FILE "${dir}/stderr.txt")
    set(msg "")
    if(EXISTS "${dir}/stderr.txt")
        file(STRINGS "${dir}/stderr.txt" lines LIMIT_COUNT 1)
        string(SUBSTRING "${lines}" 0 200 msg)
    endif()
    set(_gc_rc "${rc}" PARENT_SCOPE)
    set(_gc_msg "${msg}" PARENT_SCOPE)
endfunction()

# _gc_compare(list item expected file): one row for a made file
macro(_gc_compare list item expected file note)
    if(NOT _gc_rc STREQUAL "0")
        if("${expected}" STREQUAL "")
            _gc_row("${list}" "${item}" "" "" refused "program exit ${_gc_rc}: ${_gc_msg} ${note}")
        else()
            _gc_row("${list}" "${item}" "${expected}" "" error "program exit ${_gc_rc}: ${_gc_msg} ${note}")
        endif()
    elseif(NOT EXISTS "${file}")
        _gc_row("${list}" "${item}" "${expected}" "" missing "the program ended well but wrote no ${file} ${note}")
    else()
        file(SHA256 "${file}" _got)
        if("${expected}" STREQUAL "")
            _gc_row("${list}" "${item}" "" "${_got}" exported "no hash recorded; kept in ${file} ${note}")
        elseif(_got STREQUAL "${expected}")
            _gc_row("${list}" "${item}" "${expected}" "${_got}" same "${note}")
        else()
            _gc_row("${list}" "${item}" "${expected}" "${_got}" changed "${note}")
        endif()
    endif()
endmacro()

# ---- Music: golden.tsv
set(_gc_list music)
if(NOT EXISTS "${MUSIC}/golden.tsv")
    _gc_row(music golden.tsv "" "" missing "${MUSIC}/golden.tsv not found")
else()
    file(STRINGS "${MUSIC}/golden.tsv" _gc_lines)
    list(POP_FRONT _gc_lines)  # header
    set(_i 0)
    foreach(_line IN LISTS _gc_lines)
        math(EXPR _i "${_i} + 1")
        string(REPLACE ";" "," _line "${_line}")
        string(REPLACE "\t" ";" _f "${_line}")
        list(LENGTH _f _n)
        while(_n LESS 7)
            list(APPEND _f "")
            math(EXPR _n "${_n} + 1")
        endwhile()
        list(GET _f 1 _chart)
        list(GET _f 2 _dialect)
        list(GET _f 3 _chart_sha)
        list(GET _f 4 _midi_sha)
        list(GET _f 5 _build_sha)
        set(_note "")
        if(NOT _build_sha STREQUAL "")
            set(_note "(build_sha256 of record ${_build_sha})")
        endif()
        if(NOT EXISTS "${MUSIC}/${_chart}")
            _gc_row(music "${_chart}" "${_midi_sha}" "" missing "the chart is not in ${MUSIC}")
            continue()
        endif()
        file(SHA256 "${MUSIC}/${_chart}" _h)
        if(NOT _h STREQUAL _chart_sha)
            _gc_row(music "${_chart}" "${_midi_sha}" "" error "the chart's bytes changed: ${_h}, recorded ${_chart_sha}")
            continue()
        endif()
        if(NOT _dialect MATCHES "^(funk|industrial)$")
            _gc_row(music "${_chart}" "${_midi_sha}" "" refused "golden.tsv gives the dialect as '${_dialect}', not funk or industrial, so it does not say how the MIDI was made")
            continue()
        endif()
        set(_dir "${_gc_work}/music/chart-${_i}")
        _gc_run("${_dir}" midi-export "${MUSIC}/${_chart}" --dialect "${_dialect}" --out "${_dir}/out.mid")
        _gc_compare(music "${_chart}" "${_midi_sha}" "${_dir}/out.mid" "${_note}")
    endforeach()
endif()

# ---- Music: plan/expected.json
set(_gc_plan "${MUSIC}/plan")
if(NOT EXISTS "${_gc_plan}/expected.json")
    _gc_row(music plan/expected.json "" "" missing "${_gc_plan}/expected.json not found")
else()
    file(READ "${_gc_plan}/expected.json" _exp)
    set(_dir "${_gc_work}/music/plan")
    file(MAKE_DIRECTORY "${_dir}/in")
    set(_plan_ok ON)
    foreach(_name arm.json pool.json sheet.json)
        string(JSON _want ERROR_VARIABLE _e GET "${_exp}" files_sha256 "${_name}")
        if(NOT EXISTS "${_gc_plan}/${_name}")
            _gc_row(music "plan/${_name}" "${_want}" "" missing "not in ${_gc_plan}")
            set(_plan_ok OFF)
            continue()
        endif()
        file(SHA256 "${_gc_plan}/${_name}" _h)
        if(NOT _h STREQUAL _want)
            _gc_row(music "plan/${_name}" "${_want}" "${_h}" error "the plan file's bytes changed")
            set(_plan_ok OFF)
        endif()
        file(COPY "${_gc_plan}/${_name}" DESTINATION "${_dir}/in")
    endforeach()
    set(_keys pool_sha256 request_sha256 brief_sha256 system_sha256)
    if(_plan_ok)
        _gc_run("${_dir}" factory plan --arm "${_dir}/in/arm.json" --pool "${_dir}/in/pool.json" --run "${_dir}/run")
    endif()
    set(_run "")
    if(_plan_ok AND _gc_rc STREQUAL "0" AND EXISTS "${_dir}/run/run.json")
        file(READ "${_dir}/run/run.json" _run)
    endif()
    foreach(_k IN LISTS _keys)
        string(JSON _want ERROR_VARIABLE _e GET "${_exp}" "${_k}")
        if(NOT _plan_ok)
            _gc_row(music "plan/${_k}" "${_want}" "" error "a plan file is missing or changed; factory plan was not run")
        elseif(NOT _gc_rc STREQUAL "0")
            _gc_row(music "plan/${_k}" "${_want}" "" error "factory plan exit ${_gc_rc}: ${_gc_msg}")
        elseif(_run STREQUAL "")
            _gc_row(music "plan/${_k}" "${_want}" "" missing "factory plan wrote no run.json")
        else()
            if(_k STREQUAL "pool_sha256")
                string(JSON _got ERROR_VARIABLE _e GET "${_run}" pool_sha256)
            else()
                string(JSON _got ERROR_VARIABLE _e GET "${_run}" cells 0 "${_k}")
            endif()
            if(_e OR _got MATCHES "NOTFOUND$")
                _gc_row(music "plan/${_k}" "${_want}" "" missing "run.json has no ${_k}")
            elseif(_got STREQUAL _want)
                _gc_row(music "plan/${_k}" "${_want}" "${_got}" same "")
            else()
                _gc_row(music "plan/${_k}" "${_want}" "${_got}" changed "")
            endif()
        endif()
    endforeach()
endif()

# ---- Research: SHA256SUMS
if(NOT EXISTS "${RESEARCH}/SHA256SUMS")
    _gc_row(research SHA256SUMS "" "" missing "${RESEARCH}/SHA256SUMS not found")
else()
    file(STRINGS "${RESEARCH}/SHA256SUMS" _gc_sums)
    foreach(_line IN LISTS _gc_sums)
        if(NOT _line MATCHES "^([0-9a-f]+) [ *]?(.+)$")
            continue()
        endif()
        set(_want "${CMAKE_MATCH_1}")
        set(_mid "${CMAKE_MATCH_2}")
        string(REGEX REPLACE "\\.mid$" "" _name "${_mid}")
        set(_dir "${_gc_work}/research/${_name}")
        if(_name STREQUAL "s6-drums-swing-tempo")
            _gc_row(research "${_mid}" "${_want}" "" refused "the README says it was made with beat-feel --regions 1-4:0.6,5-8:0.66 but names no --track or input file")
        elseif(_name STREQUAL "s4-chart-bend-ring")
            if(NOT EXISTS "${RESEARCH}/${_name}.mgchart")
                _gc_row(research "${_mid}" "${_want}" "" missing "${_name}.mgchart not found")
            else()
                _gc_run("${_dir}" midi-export "${RESEARCH}/${_name}.mgchart" --dialect funk --out "${_dir}/out.mid")
                _gc_compare(research "${_mid}" "${_want}" "${_dir}/out.mid" "")
            endif()
        elseif(EXISTS "${RESEARCH}/${_name}.mgl")
            _gc_run("${_dir}" mgl compile "${RESEARCH}/${_name}.mgl" --out "${_dir}/out.mid" --seed 1)
            _gc_compare(research "${_mid}" "${_want}" "${_dir}/out.mid" "")
        else()
            _gc_row(research "${_mid}" "${_want}" "" refused "the README does not say which file and options made it")
        endif()
    endforeach()
endif()

# ---- write the table and the summary
math(EXPR _gc_total "${_gc_n_same} + ${_gc_n_changed} + ${_gc_n_refused} + ${_gc_n_exported} + ${_gc_n_missing} + ${_gc_n_error}")
set(_gc_summary "golden compare ${SHA}: ${_gc_total} items, ${_gc_n_same} same, ${_gc_n_changed} changed, ${_gc_n_refused} refused, ${_gc_n_exported} exported, ${_gc_n_missing} missing, ${_gc_n_error} error")
file(WRITE "${OUT}/compare-${SHA}.tsv" "${_gc_rows}")
file(WRITE "${OUT}/compare-${SHA}-summary.txt" "${_gc_summary}\n")
message("${_gc_summary}")
if(_gc_n_error GREATER 0)
    cmake_language(EXIT 3)
elseif(_gc_n_changed GREATER 0 OR _gc_n_missing GREATER 0)
    cmake_language(EXIT 1)
endif()
