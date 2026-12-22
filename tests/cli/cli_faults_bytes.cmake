# Branch fix/cli-chart-faults (MG-4141, MG-4142, MG-4143, MG-4144, MG-4115): every chart export and every written chart
# of a fixed corpus keeps its bytes. The expected file was recorded once with -DRECORD=ON by the midigenesis executable
# of the batch-P gate on fb5dd0b012 (the base of the branch), copied out of the gate worktree; it is never re-recorded
# to make this test pass (on a mismatch, stop and report).
# One line per step: name, exit status, and the SHA-256 of the file the step writes ("-" when it writes none).
# Inputs: -DEXE= (midigenesis) -DSRC= (repo root) -DEXPECTED= (the .tsv) -DWORK= ; -DRECORD=ON writes EXPECTED.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(F "${SRC}/tests/fixtures/chart")
set(rows "")
# step(NAME OUTPUT command args...): runs midigenesis and records the exit status and the hash of OUTPUT.
function(step name output)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    set(hash "-")
    if(EXISTS "${output}")
        file(SHA256 "${output}" hash)
    endif()
    set(rows "${rows}${name}\t${status}\t${hash}\n" PARENT_SCOPE)
    set(reply "${reply}" PARENT_SCOPE)
endfunction()

# 1. midi-export of every fixture chart, plain and with the SOUND programs.
foreach(entry "funk-002|${F}/funk-002.mgchart|funk" "industrial-035|${F}/industrial-035.mgchart|industrial"
              "parent|${F}/identity/parent.mgchart|funk")
    string(REPLACE "|" ";" parts "${entry}")
    list(GET parts 0 name)
    list(GET parts 1 chart)
    list(GET parts 2 dialect)
    step("export.${name}" "${WORK}/${name}.mid" midi-export "${chart}" --dialect ${dialect} --out "${WORK}/${name}.mid")
    step("export.${name}.programs" "${WORK}/${name}-p.mid" midi-export "${chart}" --dialect ${dialect} --sound-programs
         --out "${WORK}/${name}-p.mid")
endforeach()

# 2. chart-write of an extracted section: unchanged, transposed by 0 and by 2, then exported.
set(funk "${F}/funk-002.mgchart")
step("extract.bass3" "${WORK}/bass3.json" chart-extract "${funk}" --dialect funk --section 3 --lane BASS
     --boundary-policy preserve --out "${WORK}/bass3.json")
step("write.same" "${WORK}/same.mgchart" chart-write "${WORK}/bass3.json" --base "${funk}" --out "${WORK}/same.mgchart")
foreach(n 0 2)
    step("write.transpose${n}" "${WORK}/t${n}.mgchart" chart-write "${WORK}/bass3.json" --base "${funk}" --transpose ${n}
         --out "${WORK}/t${n}.mgchart")
    step("write.transpose${n}.mid" "${WORK}/t${n}.mid" midi-export "${WORK}/t${n}.mgchart" --dialect funk --out "${WORK}/t${n}.mid")
endforeach()

# 3. chart-replace: the --help example filled from the extraction, then exported.
step("replace.help" "-" chart-replace --help)
string(REGEX MATCH "request: ([^\n]*)" line "${reply}")
set(example "${CMAKE_MATCH_1}")
file(SHA256 "${funk}" sha)
execute_process(COMMAND "${EXE}" chart-extract "${funk}" --dialect funk --section 3 --lane BASS --boundary-policy preserve
                OUTPUT_VARIABLE extracted ERROR_QUIET)
string(JSON notes ERROR_VARIABLE bad GET "${extracted}" request notes)
string(REPLACE "\"SHA\"" "\"${sha}\"" example "${example}")
string(REPLACE "NOTES" "${notes}" example "${example}")
file(WRITE "${WORK}/replace.json" "${example}")
step("replace.example" "${WORK}/replaced.mgchart" chart-replace "${WORK}/replace.json" --base "${funk}" --out "${WORK}/replaced.mgchart")
step("replace.example.mid" "${WORK}/replaced.mid" midi-export "${WORK}/replaced.mgchart" --dialect funk --out "${WORK}/replaced.mid")

if(RECORD)
    file(WRITE "${EXPECTED}" "${rows}")
    message(STATUS "cli_faults_bytes: recorded")
    return()
endif()
file(WRITE "${WORK}/actual.tsv" "${rows}")
file(READ "${EXPECTED}" expected)
if(NOT rows STREQUAL expected)
    message(FATAL_ERROR "cli_faults_bytes: the corpus differs from the base recording\nexpected:\n${expected}\nactual:\n${rows}")
endif()
message(STATUS "cli_faults_bytes: OK")
