# MG-1646 backlog.cap_0232.ac04_repeated_option_rule: every song command line refuses an option given twice (exit 2, the
# message names the option and says "more than once", nothing is written), except the options documented as repeatable.
# cmake -DEXE=<midigenesis> -DSTUDIO=<midigenesis_studio_core> [-DWS=<midigenesis_ws>] -DDIR=<work dir> -P repeated_option_rule.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")

execute_process(COMMAND "${EXE}" generate --preset house --seed 5 --bars 8 --out "${DIR}/song.mid" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE e)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "the song for the test could not be made: ${e}")
endif()

# refused(OPTION OUTFILE PROGRAM ARG...): exit 2, --OPTION and "more than once" in the output, OUTFILE ("-" = none) absent.
function(refused option outfile)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(text "${out}${err}")
    if(NOT rc EQUAL 2)
        message(FATAL_ERROR "${ARGN}\nexit ${rc}, expected 2:\n${text}")
    endif()
    string(FIND "${text}" "--${option}" at_name)
    string(FIND "${text}" "more than once" at_rule)
    if(at_name EQUAL -1 OR at_rule EQUAL -1)
        message(FATAL_ERROR "${ARGN}\nthe refusal does not name --${option} as given more than once:\n${text}")
    endif()
    if(NOT outfile STREQUAL "-" AND EXISTS "${outfile}")
        message(FATAL_ERROR "${ARGN}\nthe refused line wrote ${outfile}")
    endif()
endfunction()
# accepted(PROGRAM ARG...): whatever the exit code, the repetition itself is not what is refused.
function(accepted)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(FIND "${out}${err}" "more than once" at)
    if(NOT at EQUAL -1)
        message(FATAL_ERROR "${ARGN}\na documented repeatable option was refused:\n${out}${err}")
    endif()
endfunction()

# midigenesis: table commands, --brief and --prompt, a flag, the same value twice, commands with their own parsers.
refused(tempo "${DIR}/a.mid" "${EXE}" generate --preset house --tempo 90 --tempo 140 --out "${DIR}/a.mid")
refused(tempo "${DIR}/b.mid" "${EXE}" generate --preset house --tempo 90 --tempo 90 --out "${DIR}/b.mid")
refused(prompt "${DIR}/c.mid" "${EXE}" generate --prompt "dark funk" --prompt "bright funk" --out "${DIR}/c.mid")
refused(brief - "${EXE}" analyze "${DIR}/song.mid" --brief funk --brief metal)
refused(all - "${EXE}" analyze "${DIR}/song.mid" --all --all)
refused(prompt - "${EXE}" adherence "${DIR}/song.mid" --prompt "a funk song" --prompt "a metal song")
refused(brief - "${EXE}" adherence "${DIR}/song.mid" --brief "${DIR}/x.mgl" --brief "${DIR}/y.mgl")
refused(set - "${EXE}" judge flip --set a.json --set b.json --mock all)
refused(rules "${DIR}/t.json" "${EXE}" target "${DIR}/song.mid" --rules a --rules b --out "${DIR}/t.json")
refused(run - "${EXE}" factory status --run "${DIR}/r1" --run "${DIR}/r2")
refused(out - "${EXE}" mgl format "${DIR}/x.mgl" --out "${DIR}/o1.mgl" --out "${DIR}/o2.mgl")

# The studio command family (Qt-free host): a value option, a flag, a yes/no option, the same value twice.
refused(mode - "${STUDIO}" studio theory key --input "${DIR}/song.mid" --mode notes_only --mode notes_only --json)
refused(json - "${STUDIO}" studio theory key --input "${DIR}/song.mid" --json --json)
refused(input - "${STUDIO}" studio theory key --input "${DIR}/song.mid" --input "${DIR}/song.mid" --json)
# A list-typed parameter is documented as repeatable in the catalogue.
accepted("${STUDIO}" studio range gate --set a=b,c --set d=e,f --json)
# --help twice is still the help.
execute_process(COMMAND "${STUDIO}" studio --help --help RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "studio --help --help: exit ${rc}")
endif()
# midigenesis factory record event: --file is documented as repeatable.
accepted("${EXE}" factory record event "${DIR}/nofactory" --kind note --file a.txt --file b.txt)

if(WS)
    refused(json - "${WS}" info "${DIR}/nows" --json --json)
    refused(title "${DIR}/new" "${WS}" create "${DIR}/new" --title A --title B)
    refused(mode - "${WS}" studio theory key --input "${DIR}/song.mid" --mode notes_only --mode kk --json)
    refused(run - "${WS}" factory status --run "${DIR}/r1" --run "${DIR}/r2")
    accepted("${WS}" library rebuild --index "${DIR}/lib.json" --root "${DIR}/r1" --root "${DIR}/r2" --json)
endif()
message(STATUS "repeated option rule: ok")
