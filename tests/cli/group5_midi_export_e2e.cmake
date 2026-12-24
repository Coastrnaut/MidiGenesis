# Group 5 (MIDI, export, generators) end-to-end through the real binaries, on a person's way:
#   1. MG-4063  `midigenesis mgl import tune.abc --out tune.mgl` with a note line after the tune: the reply names the
#               left-out line (visible), tune.mgl is stored and holds none of it.
#   2.          `midigenesis mgl compile tune.mgl --out tune.mid`: tune.mid is stored with the tune's five notes.
#   3. MG-3335  `midigenesis_ws studio smf diff --a plain.mid --b tune.mid --what layers`: the text after the tune changed no
#               layer (visible: layer_outcome identical); nothing is stored.
#   4. MG-3024  `midigenesis preview contour_arch --response`: the strategy response report (visible); nothing is stored.
#   5. Restart: the import is run again over the stored files as after a kill: same bytes, one file, nothing doubled.
# cmake -DEXE=<midigenesis> -DWS=<midigenesis_ws> -DDIR=<work dir> -P group5_midi_export_e2e.cmake
cmake_minimum_required(VERSION 3.25)
function(run expect exe)
    execute_process(COMMAND "${exe}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT "${rc}" STREQUAL "${expect}")
        message(FATAL_ERROR "exit ${rc}, expected ${expect}: ${ARGN}\nstdout:\n${out}\nstderr:\n${err}")
    endif()
    set(LAST_OUT "${out}" PARENT_SCOPE)
    set(LAST_ALL "${out}${err}" PARENT_SCOPE)
endfunction()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
set(TUNE "X:1\nT:T\nM:4/4\nL:1/4\nK:C\nC D E F | G4 |]\n")
file(WRITE "${DIR}/plain.abc" "${TUNE}")
file(WRITE "${DIR}/tune.abc" "${TUNE}\nA B c d\n")

# 1. Import: the line after the tune is named, the stored plan does not read it.
run(0 "${EXE}" mgl import "${DIR}/tune.abc" --out "${DIR}/tune.mgl")
if(NOT LAST_ALL MATCHES "1 line\\(s\\) of text after the tune left out, first in line 8")
    message(FATAL_ERROR "step 1: the left-out line is not named:\n${LAST_ALL}")
endif()
if(NOT EXISTS "${DIR}/tune.mgl")
    message(FATAL_ERROR "step 1: tune.mgl was not stored")
endif()
file(SHA256 "${DIR}/tune.mgl" mgl_first)
run(0 "${EXE}" mgl import "${DIR}/plain.abc" --out "${DIR}/plain.mgl")

# 2. Compile both plans: the stored tune.mid has the tune's five notes.
run(0 "${EXE}" mgl compile "${DIR}/tune.mgl" --out "${DIR}/tune.mid")
if(NOT LAST_ALL MATCHES "notes=5 ")
    message(FATAL_ERROR "step 2: tune.mid does not hold the five notes:\n${LAST_ALL}")
endif()
run(0 "${EXE}" mgl compile "${DIR}/plain.mgl" --out "${DIR}/plain.mid")

# 3. Layer comparison of the two stored files: nothing seen or heard changed.
run(0 "${WS}" studio smf diff --a "${DIR}/plain.mid" --b "${DIR}/tune.mid" --what layers --json)
string(JSON layer_outcome ERROR_VARIABLE e1 GET "${LAST_OUT}" result layers layer_outcome)
string(JSON outcome ERROR_VARIABLE e2 GET "${LAST_OUT}" result outcome)
if(NOT layer_outcome STREQUAL "identical" OR NOT outcome STREQUAL "identical")
    message(FATAL_ERROR "step 3: the text after the tune changed a layer (${layer_outcome}, ${outcome}):\n${LAST_OUT}")
endif()

# 4. Strategy response report of contour_arch.
run(0 "${EXE}" preview contour_arch --response)
string(JSON schema ERROR_VARIABLE e3 GET "${LAST_OUT}" schema)
string(JSON verdict ERROR_VARIABLE e4 GET "${LAST_OUT}" verdict)
if(NOT schema STREQUAL "mg.strategy_response/1" OR NOT verdict MATCHES "^(responsive|flat|unknown)$")
    message(FATAL_ERROR "step 4: no strategy response report:\n${LAST_OUT}")
endif()

# 5. Restart over the stored files: the import again gives the same bytes and still one plan file.
run(0 "${EXE}" mgl import "${DIR}/tune.abc" --out "${DIR}/tune.mgl")
file(SHA256 "${DIR}/tune.mgl" mgl_again)
file(GLOB plans "${DIR}/tune*.mgl")
list(LENGTH plans n_plans)
if(NOT mgl_again STREQUAL mgl_first OR NOT n_plans EQUAL 1)
    message(FATAL_ERROR "step 5: the repeated import changed or doubled the stored plan (${n_plans} files)")
endif()
message("group5_midi_export_e2e: OK (verdict ${verdict})")
