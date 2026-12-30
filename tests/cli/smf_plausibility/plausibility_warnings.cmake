# MG-879 (RP-178 F3-09): each planted SMF file gives exactly one named plausibility warning, with its location and
# value, through `midigenesis validate`, `midigenesis_ws import`, `midigenesis_ws import --json` and a studio command with
# `--input FILE.mid`; a generated plausible song gives none.
#   cmake -DMG=<midigenesis> -DWS=<midigenesis_ws> -DREPO=<repo> -DWORK=<dir> -P plausibility_warnings.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
foreach(v MG WS REPO WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "plausibility_warnings: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(FIX "${REPO}/tests/fixtures/r6/smf_plausibility")
set(CODES import.tempo_out_of_range import.meter_zero_numerator import.meter_denominator_out_of_range import.too_long)

# count_matches(<text> <regex> <outvar>)
function(count_matches text regex outvar)
    string(REGEX MATCHALL "${regex}" m "${text}")
    list(LENGTH m n)
    set(${outvar} ${n} PARENT_SCOPE)
endfunction()

# run_all(<label> <file>): sets VALIDATE, IMPORT, JSON outputs.
function(run_all label file)
    execute_process(COMMAND "${MG}" validate "${file}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    if(NOT rc EQUAL 0 AND NOT rc EQUAL 5)
        message(FATAL_ERROR "${label}: validate exited ${rc}\n${out}${err}")
    endif()
    set(VALIDATE "${out}" PARENT_SCOPE)
    execute_process(COMMAND "${WS}" import "${file}" --into "${WORK}/${label}_text" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 300)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "${label}: import exited ${rc}\n${out}${err}")
    endif()
    set(IMPORT "${out}" PARENT_SCOPE)
    execute_process(COMMAND "${WS}" import "${file}" --into "${WORK}/${label}_json" --json RESULT_VARIABLE rc OUTPUT_VARIABLE out
                    ERROR_VARIABLE err TIMEOUT 300)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "${label}: import --json exited ${rc}\n${out}${err}")
    endif()
    set(JSON "${out}" PARENT_SCOPE)
    # The warnings of --input stand on standard error, whatever the command then says about the song.
    execute_process(COMMAND "${WS}" studio metrics --input "${file}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 300)
    set(INPUT "${err}" PARENT_SCOPE)
endfunction()

set(n 0)
foreach(pair "tempo_1us|import.tempo_out_of_range|at track 1 tick 0: value 1 us/quarter"
             "meter_num0|import.meter_zero_numerator|at track 1 tick 0: value 0/2"
             "meter_den9|import.meter_denominator_out_of_range|at track 1 tick 0: value 2.9"
             "too_long|import.too_long|at end tick [0-9]+: value 2001 bars")
    string(REPLACE "|" ";" pair "${pair}")
    list(GET pair 0 name)
    list(GET pair 1 code)
    list(GET pair 2 where)
    string(REPLACE "." "[.]" code_re "${code}")
    run_all(${name} "${FIX}/${name}.mid")
    count_matches("${VALIDATE}" "warning ${code_re} ${where}" v)
    count_matches("${IMPORT}" "warning: ${code_re} ${where}" i)
    count_matches("${JSON}" "\"${code_re} ${where}" j)
    count_matches("${INPUT}" "warning: input: ${code_re} ${where}" s)
    if(NOT s EQUAL 1)
        message(FATAL_ERROR "${name}: expected one '${code} ${where}' from studio --input, got ${s}\n${INPUT}")
    endif()
    if(NOT v EQUAL 1 OR NOT i EQUAL 1 OR NOT j EQUAL 1)
        message(FATAL_ERROR "${name}: expected one '${code} ${where}' per output, got validate=${v} import=${i} json=${j}\n"
                            "${VALIDATE}\n---\n${IMPORT}\n---\n${JSON}")
    endif()
    # No other plausibility code in any output.
    foreach(other ${CODES})
        if(NOT other STREQUAL code)
            string(FIND "${VALIDATE}${IMPORT}${JSON}${INPUT}" "${other}" at)
            if(at GREATER -1)
                message(FATAL_ERROR "${name}: unexpected ${other}\n${VALIDATE}${IMPORT}${JSON}${INPUT}")
            endif()
        endif()
    endforeach()
    math(EXPR n "${n} + 1")
endforeach()

execute_process(COMMAND "${MG}" generate --preset progressive_trance --seed 104 --out "${WORK}/plausible.mid"
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 600)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "generate failed (${rc}): ${err}")
endif()
run_all(plausible "${WORK}/plausible.mid")
foreach(code ${CODES})
    string(FIND "${VALIDATE}${IMPORT}${JSON}${INPUT}" "${code}" at)
    if(at GREATER -1)
        message(FATAL_ERROR "plausible song: unexpected ${code}\n${VALIDATE}${IMPORT}${JSON}${INPUT}")
    endif()
endforeach()
message("cli.r6_smf_plausibility_warnings: OK planted=${n} plausible=0")
