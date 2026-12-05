# Shared step runner of the independent statistics oracles (MG-863, R6-287), included by StatsOracle.cmake and
# StatsParity.cmake (CMake script mode). The oracle writes <work>/plan.txt: one product step per line, TAB separated,
# first field the output file under <work> (or "-" to discard), then the tool arguments; a `;` inside an argument is
# written as %3B. Every step runs with execute_process and a timeout; a failing step stops the run and names the step.
# Portable: standard CMake only, no cmd or powershell.
include_guard(GLOBAL)

# stats_oracle_plan(<work> <kind> [plan options...]): fresh work folder, then `ORACLE plan <kind> <work> ...`.
function(stats_oracle_plan work kind)
    file(REMOVE_RECURSE "${work}")
    file(MAKE_DIRECTORY "${work}")
    execute_process(COMMAND "${ORACLE}" plan ${kind} "${work}" ${ARGN}
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
    if(NOT rc STREQUAL "0")
        message(FATAL_ERROR "stats oracle: step 'plan ${kind}' failed (${rc}): ${out}${err}")
    endif()
endfunction()

# stats_oracle_run_steps(<work> <tool> <program or "">): runs every planned product step.
function(stats_oracle_run_steps work tool program)
    file(STRINGS "${work}/plan.txt" steps)
    set(n 0)
    foreach(step IN LISTS steps)
        string(FIND "${step}" "\t" tab)
        if(tab LESS 1)
            message(FATAL_ERROR "stats oracle: malformed plan line '${step}'")
        endif()
        string(SUBSTRING "${step}" 0 ${tab} outfile)
        math(EXPR from "${tab} + 1")
        string(SUBSTRING "${step}" ${from} -1 rest)
        string(REPLACE "\t" ";" parts "${rest}")
        string(REPLACE "%3B" "\;" parts "${parts}")
        if(outfile STREQUAL "-")
            execute_process(COMMAND "${tool}" ${program} ${parts} RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 300)
        else()
            execute_process(COMMAND "${tool}" ${program} ${parts} RESULT_VARIABLE rc OUTPUT_FILE "${work}/${outfile}"
                ERROR_VARIABLE err TIMEOUT 300)
        endif()
        if(NOT rc STREQUAL "0")
            string(REPLACE "\t" " " shown "${rest}")
            message(FATAL_ERROR "stats oracle: product step '${program} ${shown}' failed (${rc}): ${err}")
        endif()
        math(EXPR n "${n} + 1")
    endforeach()
    message("stats oracle: ${n} product steps done")
endfunction()
