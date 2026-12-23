# Branch fix/cli-chart-faults (MG-4141, MG-4142, MG-4143, MG-4144, MG-4115): every chart export and every written chart

# of a fixed corpus keeps its bytes. The expected file was recorded once with -DRECORD=ON, on 2026-12-22, by the gated
# midigenesis executable of fb5dd0b012 (the base of the branch, read from MidiGenesis-tmp/studio-fb5dd0b012/bin); it is
# never re-recorded to make this test pass (on a mismatch, stop and report).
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

# 4. chart-morph (MG-4141): a transpose by 0 (no note changes) and by 12, each previewed, approved and written, then
#    exported.
foreach(n 0 12)
    step("morph.transpose${n}.preview" "-" chart-morph "${funk}" --dialect funk --lane BASS --section 3
         --policy "{\"transpose\":${n}}")
    string(JSON approved ERROR_VARIABLE bad GET "${reply}" source_sha256)
    step("morph.transpose${n}" "${WORK}/m${n}.mgchart" chart-morph "${funk}" --dialect funk --lane BASS --section 3
         --policy "{\"transpose\":${n}}" --approve-sha256 "${approved}" --out "${WORK}/m${n}.mgchart")
    step("morph.transpose${n}.mid" "${WORK}/m${n}.mid" midi-export "${WORK}/m${n}.mgchart" --dialect funk --out "${WORK}/m${n}.mid")
endforeach()

# 5. Occurrence sidecars and a join by position written with --out (MG-4143, MG-4144).
step("occ.before" "${WORK}/occ-a.json" midi-export "${funk}" --dialect funk --out "${WORK}/occ-a.mid" --occurrences "${WORK}/occ-a.json")
step("occ.after" "${WORK}/occ-b.json" midi-export "${WORK}/t2.mgchart" --dialect funk --out "${WORK}/occ-b.mid"
     --occurrences "${WORK}/occ-b.json")
step("occ.join" "${WORK}/join.json" occurrences join --by-position --before "${WORK}/occ-a.json" --after "${WORK}/occ-b.json"
     --before-midi "${WORK}/occ-a.mid" --after-midi "${WORK}/occ-b.mid" --out "${WORK}/join.json")

# 6. target score and target check written with --out (own parser, MG-4144).
set(T "${SRC}/tests/fixtures/target")
set(rules "${SRC}/resources/target/chart-synthetic-rnb.json")
step("target.score" "${WORK}/score.txt" target score "${T}/v1.mgchart" --dialect funk --genre rnb --rules "${rules}"
     --out "${WORK}/score.txt")
step("target.check" "${WORK}/check.txt" target check "${T}/v1.mgchart" "${T}/v1.mgchart" --dialect funk --genre rnb
     --rules "${rules}" --out "${WORK}/check.txt")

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
