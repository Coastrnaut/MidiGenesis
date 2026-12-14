# MG-835 (plan item 259, RP-178 F7-01): the documented exit codes of the CLI error paths (docs/cli/README.md: 2 usage, 3 I/O,
# 4 parse, 5 validation), one table for the nine converted tests and cli.r6_exit_codes_exact.
#   cmake -DCLI=<midigenesis> -DWORK=<dir> -DCASE=<name> [-DPLANT_CODE=<n>] -P exit_codes.cmake   one case (test cli.<name>)
#   cmake -DCLI=<midigenesis> -DWORK=<dir> -P exit_codes.cmake                                    every case plus a plant
# Change note (MG-878, 2026-12-06): midi_export_missing_input was pinned at the observed 4 by MG-835; midi-export now
# exits 3 (I/O) for an input it cannot read, as the reference lists, and keeps 4 for a file that is not a song.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/expect_exit.cmake")
if(NOT CLI OR NOT WORK)
    message(FATAL_ERROR "exit_codes: CLI and WORK are required")
endif()
file(MAKE_DIRECTORY "${WORK}")

set(CASES usage_exit_code bad_preset missing_file generate_strategy_unknown_id generate_strategy_unknown_role
    generate_strategy_malformed campaign_resume_missing midi_export_usage midi_export_missing_input)
set(usage_exit_code 2 "usage:")
set(bad_preset 5 "error: unknown preset 'nope'" generate --preset nope --out "${WORK}/x.mid")
set(missing_file 3 "error: cannot read" analyze "${WORK}/does-not-exist.mgproj")
set(generate_strategy_unknown_id 5 "error: .*unknown strategy" generate --strategy lead=no_such_strategy --out "${WORK}/x.mid")
set(generate_strategy_unknown_role 5 "error: .*unknown role 'kazoo'" generate --strategy kazoo=arp_up --out "${WORK}/x.mid")
set(generate_strategy_malformed 5 "error: .*must be ROLE=ID" generate --strategy arp_up --out "${WORK}/x.mid")
set(campaign_resume_missing 3 "[[]campaign[.]no_campaign[]]" campaign --resume "${WORK}/no-such-campaign")
set(midi_export_usage 2 "usage:" midi-export)
set(midi_export_missing_input 3 "cannot read" midi-export "${WORK}/no-such-piece.mgproj" --dir "${WORK}")

macro(run_case name)
    if(NOT DEFINED ${name})
        message(FATAL_ERROR "exit_codes: unknown case '${name}'")
    endif()
    set(_spec ${${name}})
    list(POP_FRONT _spec _code _regex)
    mg_expect_exit(${name} ${_code} "${_regex}" "${CLI}" ${_spec})
endmacro()

if(DEFINED CASE AND NOT CASE STREQUAL "")
    run_case(${CASE})
    return()
endif()

foreach(c IN LISTS CASES)
    run_case(${c})
endforeach()
list(LENGTH CASES n)
# Planted defect: the product returns 1 instead of 5 on an unknown preset. The same check must fail.
execute_process(COMMAND "${CMAKE_COMMAND}" "-DCLI=${CLI}" "-DWORK=${WORK}" -DCASE=bad_preset -DPLANT_CODE=1
                        -P "${CMAKE_CURRENT_LIST_FILE}"
                RESULT_VARIABLE prc OUTPUT_VARIABLE pout ERROR_VARIABLE perr)
if(prc EQUAL 0 OR NOT "${pout}${perr}" MATCHES "FAIL bad_preset: exit 1, expected 5")
    message(FATAL_ERROR "r6_exit_codes_exact: planted wrong exit code not detected (exit ${prc})\n${pout}${perr}")
endif()
message("r6_exit_codes_exact: OK cases=${n} planted=1")
