# MG-2705 cli.studio_critique_sources: `studio critique check --sources --tool-results` and `studio critique rates` through
# the executable. Offline, planted fixtures only. Ends with an error when a check fails.
# Inputs: -DWS=<midigenesis_ws> -DREPO=<source root> -DWORK=<folder>
cmake_minimum_required(VERSION 3.25)

set(_dir "${REPO}/tests/r6/critique/check")
set(_set "${REPO}/tests/r6/critique/validation_set")
set(_check critique check --critique "${_dir}/planted.txt" --facts "${_dir}/facts.json")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/results.json" "[\"r1\", {\"id\": \"r2\"}]")
file(WRITE "${WORK}/twice.json" "[\"r1\", \"r1\"]")
file(WRITE "${WORK}/broken.json" "[")
file(WRITE "${WORK}/broken.jsonl" "{\"id\": \"a\"}\n")

function(studio wanted_exit out_var)
    execute_process(COMMAND "${WS}" studio ${ARGN} --json OUTPUT_VARIABLE _out RESULT_VARIABLE _exit WORKING_DIRECTORY "${WORK}")
    if(NOT _exit EQUAL wanted_exit)
        message(FATAL_ERROR "studio ${ARGN}: exit ${_exit}, wanted ${wanted_exit}\n${_out}")
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()

function(expect json wanted)
    string(JSON _got ERROR_VARIABLE _problem GET "${json}" ${ARGN})
    if(_problem OR NOT _got STREQUAL wanted)
        message(FATAL_ERROR "${ARGN}: '${_got}', wanted '${wanted}' ${_problem}")
    endif()
endfunction()

function(expect_refusal wanted_exit code)
    studio(${wanted_exit} _out ${ARGN})
    expect("${_out}" "${code}" error code)
endfunction()

# Without the options neither view is there.
studio(0 _plain ${_check})
foreach(_name sources citations)
    string(JSON _ignored ERROR_VARIABLE _problem GET "${_plain}" result ${_name})
    if(NOT _problem)
        message(FATAL_ERROR "${_name} is there without being asked for")
    endif()
endforeach()

# The third planted statement is about the hook in CHORUS_1, bars 9 to 16.
studio(0 _asked ${_check} --sources --tool-results "${WORK}/results.json")
expect("${_asked}" "mg.critique.sources/1" result sources schema)
expect("${_asked}" "F-L2" result sources entries 2 fact_id)
expect("${_asked}" "9" result sources entries 2 first_bar)
expect("${_asked}" "16" result sources entries 2 last_bar)
expect("${_asked}" "2" result citations recorded)
expect("${_asked}" "5" result citations uncited)
string(JSON _marked GET "${_plain}" result marked)
expect("${_asked}" "${_marked}" result marked)

# MG-4291: a fact with bars. The second of two findings in one section is found by its bars; one bar further it is not.
file(WRITE "${WORK}/bars.json" "{\"facts\": [
  {\"id\": \"F1\", \"kind\": \"located\", \"metric\": \"song.hook_recurrence\", \"value\": 0.3, \"section\": \"VERSE\", \"first_bar\": 2, \"last_bar\": 2},
  {\"id\": \"F2\", \"kind\": \"located\", \"metric\": \"song.hook_recurrence\", \"value\": 0.5, \"section\": \"VERSE\", \"first_bar\": 5, \"last_bar\": 6}],
  \"sections\": [{\"id\": \"S1\", \"name\": \"VERSE\", \"start_bar\": 1, \"end_bar\": 8}]}")
file(WRITE "${WORK}/bars.txt" "song.hook_recurrence is 0.50 in bars 5-6.\nsong.hook_recurrence is 0.50 in bars 6-7.\nsong.hook_recurrence is 0.90 in bars 6-7.\n")
studio(0 _bars critique check --critique "${WORK}/bars.txt" --facts "${WORK}/bars.json" --sources)
expect("${_bars}" "2" result checker_version)
expect("${_bars}" "supported" result matches 0 label)
expect("${_bars}" "F2" result matches 0 fact_id)
expect("${_bars}" "locator" result matches 1 reason)
expect("${_bars}" "unsupported" result matches 2 label)
expect("${_bars}" "no_finding_at_place" result matches 2 reason)
expect("${_bars}" "5" result sources entries 0 first_bar)
expect("${_bars}" "6" result sources entries 0 last_bar)

expect_refusal(2 studio.usage.critique_check ${_check} --tool-results "${WORK}/twice.json")
expect_refusal(3 studio.io.tool_results ${_check} --tool-results "${WORK}/missing.json")
expect_refusal(4 studio.parse.tool_results ${_check} --tool-results "${WORK}/broken.json")

# The checker on the 600 labelled statements.
studio(0 _rates critique rates --labelled "${_set}/statements.jsonl" --facts "${_set}/facts.json")
expect("${_rates}" "600" result statements)
expect("${_rates}" "2" result checker_version)  # MG-4291
expect("${_rates}" "200" result false_accept total)
expect("${_rates}" "0" result false_accept count)
expect("${_rates}" "0" result false_reject count)
expect("${_rates}" "0" result abstain count)

expect_refusal(2 studio.usage.critique_rates critique rates --facts "${_set}/facts.json")
expect_refusal(3 studio.io.labelled critique rates --labelled "${WORK}/missing.jsonl" --facts "${_set}/facts.json")
expect_refusal(4 studio.parse.labelled critique rates --labelled "${WORK}/broken.jsonl" --facts "${_set}/facts.json")
expect_refusal(4 studio.parse.facts critique rates --labelled "${_set}/statements.jsonl" --facts "${_dir}/facts.json")
message("cli.studio_critique_sources: OK")
