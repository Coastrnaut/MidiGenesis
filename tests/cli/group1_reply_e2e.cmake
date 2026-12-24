# Group 1 end-to-end (MG-3386, brief step 3b): the real `midigenesis` program on a person's way. A three-cell mock factory
# run replies; one cell's attempt is left "sending" as a runner killed after its booked step leaves it, and another cell's
# reply file is deleted. The status names both cells with their rerun advice; starting the runner again sends nothing
# (no new attempt folder, the replies on disk unchanged) and ends incomplete (exit 3); `factory rerun --cell 1` makes
# attempt 2 and the cell is replied again. Mock route only: no program is started, nothing leaves the computer.
cmake_minimum_required(VERSION 3.25)
if(NOT EXE OR NOT DIR)
    message(FATAL_ERROR "EXE and DIR are required")
endif()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "Expected exit ${expected}, got ${status} for ${ARGN}: ${err}${reply}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(all "${reply}${err}" PARENT_SCOPE)
endfunction()
function(attempts_on_disk var)
    file(GLOB_RECURSE records LIST_DIRECTORIES false "${DIR}/run/cells/*/record.json")
    list(LENGTH records n)
    set(${var} ${n} PARENT_SCOPE)
endfunction()

file(WRITE "${DIR}/mock.json" "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"}}")
file(WRITE "${DIR}/arm.json" "{\"schema\":\"mg.factory.arm/1\",\"route\":\"mock\",\"model\":\"mock-model\",\"mock\":\"mock.json\"}")
set(cells "")
foreach(n 1 2 3)
    string(APPEND cells "{\"number\":${n},\"title\":\"Song ${n}\",\"brief\":\"A short funk song number ${n}.\",\"seed\":${n}},")
endforeach()
string(REGEX REPLACE ",$" "" cells "${cells}")
file(WRITE "${DIR}/pool.json" "{\"schema\":\"mg.factory.cells/1\",\"cells\":[${cells}]}")
set(args --arm "${DIR}/arm.json" --pool "${DIR}/pool.json" --run "${DIR}/run")

# 1. Input: three cells. Visible: the run is done. Stored: one replied attempt per cell, each with its reply file.
run(0 factory run ${args})
run(0 factory status --run "${DIR}/run" --json)
foreach(i 0 1 2)
    string(JSON st GET "${out}" cells ${i} state)
    if(NOT st STREQUAL "replied")
        message(FATAL_ERROR "step 1: cell ${i} is ${st}: ${out}")
    endif()
endforeach()

# 2. Cell 3 is left as a runner killed after its booked step leaves it (attempt 2 sending); cell 1's reply file is lost.
file(READ "${DIR}/run/cells/003/attempt-1/record.json" rec3)
string(JSON req GET "${rec3}" request_sha256)
string(TIMESTAMP now "%s" UTC)
file(WRITE "${DIR}/run/cells/003/attempt-2/record.json"
    "{\"schema\":\"mg.factory.attempt/1\",\"state\":\"sending\",\"cell\":3,\"attempt\":2,\"started_at\":${now},\"request_sha256\":\"${req}\"}")
file(REMOVE "${DIR}/run/cells/001/attempt-1/reply.txt")
file(READ "${DIR}/run/cells/002/attempt-1/reply.txt" reply2)

# 3. Visible: the status names both open cells with their rerun advice; the replied cell stays replied.
run(0 factory status --run "${DIR}/run")
if(NOT out MATCHES "1 incomplete attempt 1 factory.reply_missing class incomplete" OR
   NOT out MATCHES "the reply file is missing; factory rerun --cell 1 makes a new attempt" OR
   NOT out MATCHES "3 uncertain attempt 2" OR NOT out MATCHES "factory rerun --cell 3")
    message(FATAL_ERROR "step 3: the status must name cells 1 and 3 with their advice:\n${out}")
endif()
run(0 factory status --run "${DIR}/run" --attention)
if(NOT out MATCHES "cell 1 is incomplete" OR NOT out MATCHES "cell 3 is uncertain")
    message(FATAL_ERROR "step 3: both cells need a person:\n${out}")
endif()

# 4. Restart: the runner on the same folder sends nothing, stores no new attempt and ends incomplete (exit 3).
attempts_on_disk(before)
run(3 factory run ${args})
attempts_on_disk(after)
file(READ "${DIR}/run/cells/002/attempt-1/reply.txt" reply2_after)
if(NOT before EQUAL after OR NOT reply2 STREQUAL reply2_after OR EXISTS "${DIR}/run/cells/001/attempt-1/reply.txt")
    message(FATAL_ERROR "step 4: the restart sent or stored something (${before} -> ${after} attempts)")
endif()
if(NOT all MATCHES "2 cells are pending, uncertain, refused, failed or incomplete")
    message(FATAL_ERROR "step 4: the run must count the two open cells:\n${all}")
endif()

# 5. Only the person's rerun makes a new attempt: cell 1 attempt 2 replies, attempt 1 is kept. Cell 3 is still uncertain,
# so the rerun ends incomplete (exit 3) and counts one open cell; it sent exactly one request.
run(3 factory rerun ${args} --cell 1)
if(NOT all MATCHES "1 cells are pending, uncertain, refused, failed or incomplete" OR NOT all MATCHES "sends 1")
    message(FATAL_ERROR "step 5: the rerun must send one request and leave cell 3 open:\n${all}")
endif()
run(0 factory status --run "${DIR}/run" --json)
string(JSON st GET "${out}" cells 0 state)
string(JSON at GET "${out}" cells 0 attempt)
if(NOT st STREQUAL "replied" OR NOT at EQUAL 2 OR NOT EXISTS "${DIR}/run/cells/001/attempt-1/record.json")
    message(FATAL_ERROR "step 5: rerun must make attempt 2 and keep attempt 1: ${st} ${at}")
endif()
message(STATUS "cli.group1_reply_e2e: OK")
