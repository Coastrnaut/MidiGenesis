# MG-3665 (runner half): midigenesis factory ask "make 12 funk songs ..." plans 12 cells with a pilot of 4 and sends
# nothing; factory run sends the 4 pilot songs and waits; a second run sends none; after factory release the other 8
# are sent. The person's other words reach every brief. Refusals: a count over 1000, a sentence that is not a batch, a
# folder that is not empty. Scripted mock route only (no provider, no network); synthetic data only.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "Expected exit ${expected}, got ${status} for ${ARGN}: ${err}${reply}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()

file(WRITE "${DIR}/mock.json" "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"}}")
file(WRITE "${DIR}/arm.json" "{\"schema\":\"mg.factory.arm/1\",\"route\":\"mock\",\"model\":\"mock-model\",\"mock\":\"mock.json\"}")
set(R "${DIR}/run12")

# 1. One sentence -> a plan of 12 with a pilot of 4; nothing sent.
run(0 factory ask --arm "${DIR}/arm.json" --run "${R}" --sentence "make 12 funk songs with a long intro" --seed 7)
if(NOT out MATCHES "songs 12 \\(funk\\), note: with a long intro" OR NOT out MATCHES "pilot 4; the other 8 wait for factory release"
   OR NOT out MATCHES "nothing was sent")
    message(FATAL_ERROR "ask: ${out}")
endif()
string(REGEX MATCH "plan sha256 ([0-9a-f]+)" _ "${out}")
set(sha "${CMAKE_MATCH_1}")
file(GLOB sent "${R}/cells/*/attempt-*")
if(sent)
    message(FATAL_ERROR "ask sent something: ${sent}")
endif()
file(READ "${R}/cells.json" cells)
string(REGEX MATCHALL "The person also said: with a long intro" notes "${cells}")
list(LENGTH notes n)
if(NOT n EQUAL 12)
    message(FATAL_ERROR "the note reached ${n} of 12 briefs")
endif()

# 2. Approve once; the pilot sends 4 and waits for release; a second run sends none.
run(0 factory consent --run "${R}" --plan-sha256 "${sha}")
run(4 factory run --arm "${DIR}/arm.json" --pool "${R}/cells.json" --run "${R}")
if(NOT out MATCHES "\\(sends 4\\)")
    message(FATAL_ERROR "pilot: ${out}")
endif()
run(4 factory run --arm "${DIR}/arm.json" --pool "${R}/cells.json" --run "${R}")
if(NOT out MATCHES "\\(sends 0\\)")
    message(FATAL_ERROR "no release, yet sent: ${out}")
endif()

# 3. Release: the other 8.
run(0 factory release --run "${R}" --author tester)
run(0 factory run --arm "${DIR}/arm.json" --pool "${R}/cells.json" --run "${R}")
if(NOT out MATCHES "\\(sends 8\\)")
    message(FATAL_ERROR "release: ${out}")
endif()

# 4. Three songs: the pilot is all of them, no release step.
run(0 factory ask --arm "${DIR}/arm.json" --run "${DIR}/run3" --sentence "make 3 funk songs" --seed 7)
if(NOT out MATCHES "pilot 3; no release step")
    message(FATAL_ERROR "three: ${out}")
endif()

# 5. Refusals: nothing planned.
run(2 factory ask --arm "${DIR}/arm.json" --run "${DIR}/big" --sentence "make 2000 funk songs")
if(NOT err MATCHES "factory.ask.count" OR EXISTS "${DIR}/big")
    message(FATAL_ERROR "2000: ${err}")
endif()
run(2 factory ask --arm "${DIR}/arm.json" --run "${DIR}/one" --sentence "a funk song at 104 BPM")
if(NOT err MATCHES "factory.ask.not_batch" OR EXISTS "${DIR}/one")
    message(FATAL_ERROR "not a batch: ${err}")
endif()
run(2 factory ask --arm "${DIR}/arm.json" --run "${R}" --sentence "make 12 funk songs")
if(NOT err MATCHES "factory.ask.exists")
    message(FATAL_ERROR "existing folder: ${err}")
endif()
message("cli.factory_ask: OK")
