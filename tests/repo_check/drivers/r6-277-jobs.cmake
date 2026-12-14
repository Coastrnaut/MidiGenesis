# Job driver of batch plan item 277 (MG-853); run as `cmake -P`. It runs the product programs a documentation check asks for
# (documented command examples, count queries, generated pages, sample regeneration, MGL example validation), because
# mg_repo_check itself starts no process (MG-836). Protocol: tools/repo_check/checks/doc_jobs.h.
# Inputs: MG_RC_EXE (mg_repo_check), MG_RC_CHECK (subcommand), MG_RC_ROOT (repository root), MG_RC_WORK (scratch folder,
# emptied first), MG_RC_ARGC and MG_RC_ARG0..N (one subcommand argument each).
# Each round calls `mg_repo_check <check> --root R --work W --round N <args>`. Exit 3 means jobs are pending in
# W/round-N/jobs.json: every job runs in order with execute_process (working folder, standard input file, timeout) and
# its stdout, stderr and exit code go to W/results/<id>.out, .err and .rc; then the next round starts. Exit 0 passes;
# any other exit fails the test. Portable: execute_process and string(JSON) only; no cmd or powershell.
cmake_minimum_required(VERSION 3.25)
foreach(v MG_RC_EXE MG_RC_CHECK MG_RC_ROOT MG_RC_WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r6-277-jobs.cmake: ${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${MG_RC_WORK}")
file(MAKE_DIRECTORY "${MG_RC_WORK}/results")
set(empty_input "${MG_RC_WORK}/empty.in")
file(WRITE "${empty_input}" "")

# A ';' inside one argument is escaped so the command list keeps it as one argument.
set(check_args "")
if(MG_RC_ARGC GREATER 0)
    math(EXPR last "${MG_RC_ARGC} - 1")
    foreach(i RANGE 0 ${last})
        string(REPLACE ";" "\\;" arg "${MG_RC_ARG${i}}")
        list(APPEND check_args "${arg}")
    endforeach()
endif()

foreach(round RANGE 0 99)
    execute_process(
        COMMAND "${MG_RC_EXE}" ${MG_RC_CHECK} --root "${MG_RC_ROOT}" --work "${MG_RC_WORK}" --round ${round} ${check_args}
        RESULT_VARIABLE rc)
    if(rc EQUAL 0)
        return()
    elseif(NOT rc EQUAL 3)
        message(FATAL_ERROR "mg_repo_check ${MG_RC_CHECK} exited with ${rc}")
    endif()
    file(READ "${MG_RC_WORK}/round-${round}/jobs.json" jobs_json)
    string(JSON job_count LENGTH "${jobs_json}" jobs)
    if(job_count EQUAL 0)
        message(FATAL_ERROR "mg_repo_check ${MG_RC_CHECK} reported pending jobs but listed none (round ${round})")
    endif()
    math(EXPR last_job "${job_count} - 1")
    foreach(j RANGE 0 ${last_job})
        string(JSON id GET "${jobs_json}" jobs ${j} id)
        string(JSON cwd GET "${jobs_json}" jobs ${j} cwd)
        string(JSON input GET "${jobs_json}" jobs ${j} stdin)
        string(JSON timeout GET "${jobs_json}" jobs ${j} timeout)
        string(JSON argc LENGTH "${jobs_json}" jobs ${j} argv)
        set(cmd "")
        math(EXPR last_arg "${argc} - 1")
        foreach(k RANGE 0 ${last_arg})
            string(JSON arg GET "${jobs_json}" jobs ${j} argv ${k})
            string(REPLACE ";" "\\;" arg "${arg}")
            list(APPEND cmd "${arg}")
        endforeach()
        if(input STREQUAL "")
            set(input "${empty_input}")
        endif()
        execute_process(
            COMMAND ${cmd}
            WORKING_DIRECTORY "${cwd}"
            INPUT_FILE "${input}"
            OUTPUT_FILE "${MG_RC_WORK}/results/${id}.out"
            ERROR_FILE "${MG_RC_WORK}/results/${id}.err"
            TIMEOUT ${timeout}
            RESULT_VARIABLE job_rc)
        file(WRITE "${MG_RC_WORK}/results/${id}.rc" "${job_rc}")
    endforeach()
endforeach()
message(FATAL_ERROR "mg_repo_check ${MG_RC_CHECK}: still pending after 100 rounds")
