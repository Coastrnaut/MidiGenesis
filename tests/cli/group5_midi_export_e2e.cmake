# Group 5 (MIDI, export, generators) end-to-end through the real binaries, on a person's way:
#   1. MG-4063  `midigenesis mgl import tune.abc --out tune.mgl` with a note line after the tune: the reply names the
#               left-out line (visible), tune.mgl is stored and holds none of it.
#   2.          `midigenesis mgl compile tune.mgl --out tune.mid`: tune.mid is stored with the tune's five notes.
#   3. MG-3335  `midigenesis_ws studio smf diff --a plain.mid --b tune.mid --what layers`: the text after the tune changed no
#               layer (visible: layer_outcome identical); nothing is stored.
#   4. MG-3024  `midigenesis preview contour_arch --response`: the strategy response report (visible); nothing is stored.
#   5. The import is run again over the stored files: same bytes, one file, nothing doubled.
#   6. MG-3482 kill and restart: `midigenesis part-clip SONG --part bass --section b --dir clips` stores the clip (older
#      write, --tail 0.5); a second run with a 1800 s tail (about 8 s of rendering, measured 2026-12-24) is KILLED: on
#      Windows by a 1 s timeout, elsewhere as soon as it has started (tests/cli/kill_at_write.cmake, AT 0; the macOS
#      run of 2026-12-24 rendered the whole tail in under 1 s, so a time limit killed nothing there). Both kills come
#      after the older clip is stored and, like the Windows one, while the run renders, before its own write (a kill
#      inside its own write leaves the saver's hidden temporary file, which the two-file check below names; off Windows
#      such an attempt removes only that process's temporary files and is tried again). A run that still ends on its
#      own, or is killed in its own write, is followed by the older write again and tried once more, up to 5 times. The kill is
#      required: a run that ends on its own every time fails the test. The older clip must still be there,
#      whole (same bytes as the older write, or named as overwritten); then the same folder gets the real command again
#      (--tail 1.5). Its .mid and .wav must equal a reference written in a clean folder (nothing older or half-written is
#      kept), the visible part_clip line names the clip, and the folder holds exactly two files.
#   7. MG-1557 `midigenesis catalog rg_metric_displacement` prints seed_note=seed leaves the pitches unchanged.
# cmake -DEXE=<midigenesis> -DWS=<midigenesis_ws> -DSONG=<fixture.mgproj> -DDIR=<work dir> -P group5_midi_export_e2e.cmake
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/kill_at_write.cmake")
function(run expect exe)
    execute_process(COMMAND "${exe}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT "${rc}" STREQUAL "${expect}")
        message(FATAL_ERROR "exit ${rc}, expected ${expect}: ${ARGN}\nstdout:\n${out}\nstderr:\n${err}")
    endif()
    set(LAST_OUT "${out}" PARENT_SCOPE)
    set(LAST_ALL "${out}${err}" PARENT_SCOPE)
endfunction()
# The SHA-256 of a file that a program ended just before may still hold: Windows can close the files of a killed program a
# little later than it reports its end ("Permission denied" in a loaded check, 2026-12-26). Tried for up to 30 s; a file
# that is missing, or still can't be read then, fails the test.
function(hash_after_kill file var)
    foreach(try RANGE 1 60)
        if(NOT EXISTS "${file}")
            message(FATAL_ERROR "step 6: ${file} is gone after the kill")
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" -E sha256sum "${file}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
        if(rc EQUAL 0 AND out MATCHES "^([0-9a-f]+) ")
            set(${var} "${CMAKE_MATCH_1}" PARENT_SCOPE)
            return()
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
    endforeach()
    message(FATAL_ERROR "step 6: ${file} can't be read 30 s after the kill: ${err}")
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
# 6. Kill a real part-clip run after the first stored write, restart, compare with a clean reference.
file(MAKE_DIRECTORY "${DIR}/clips" "${DIR}/reference")
run(0 "${EXE}" part-clip "${SONG}" --part bass --section b --tail 0.5 --dir "${DIR}/clips")
run(0 "${EXE}" part-clip "${SONG}" --part bass --section b --tail 1.5 --dir "${DIR}/reference")
if(NOT LAST_OUT MATCHES "part_clip name=\"([^\"]+)\"")
    message(FATAL_ERROR "step 6: no part_clip line:\n${LAST_ALL}")
endif()
set(clip "${CMAKE_MATCH_1}")
file(SHA256 "${DIR}/clips/${clip}.mid" older_mid)
file(SHA256 "${DIR}/clips/${clip}.wav" older_wav)
if(CMAKE_HOST_WIN32)
    execute_process(COMMAND "${EXE}" part-clip "${SONG}" --part bass --section b --tail 1800 --dir "${DIR}/clips"
                    TIMEOUT 0.5 RESULT_VARIABLE killed OUTPUT_QUIET ERROR_QUIET)
    if(killed MATCHES "^[0-9]+$")
        message(FATAL_ERROR "step 6: the long run ended by itself (exit ${killed}) before the 0.5 s kill; nothing was killed")
    endif()
    # The kill can land in the run's own write and leave the saver's hidden .<clip>.<ext>.<process id>-<n>.tmp (2026-12-27:
    # 1 of 3 runs with a kill after 1 s, because the render takes about 1 s here). Only the killed run has written since
    # the older clip was stored, so such a file is its own. Remove it by hand: clearing it in the product is MG-4970. The
    # restart below must still give the reference's bytes and leave nothing else behind.
    file(GLOB own LIST_DIRECTORIES false "${DIR}/clips/.${clip}.*.tmp")
    if(own)
        message(STATUS "step 6: the run was killed inside its own write; removing ${own}")
        set(tries 0)
        foreach(old IN LISTS own)
            while(EXISTS "${old}" AND tries LESS 60) # Windows may hold the killed program's file for a moment
                file(REMOVE "${old}")
                if(EXISTS "${old}")
                    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
                    math(EXPR tries "${tries}+1")
                endif()
            endwhile()
        endforeach()
    endif()
else()
    set(ended "")
    foreach(attempt 1 2 3 4 5)
        kill_at_write(killed WATCH "${DIR}/clips" AT 0 WORK "${DIR}/kill-${attempt}"
                      COMMAND "${EXE}" part-clip "${SONG}" --part bass --section b --tail 1800 --dir "${DIR}/clips")
        if(killed MATCHES "^killed")
            # Under load the kill at the start can come late and land in the run's own write, leaving the saver's hidden
            # .<clip>.<ext>.<process id>-<n>.tmp (macOS, 48 copies at once, 2026-12-25: 27 of 192). That attempt was not
            # at the start: remove only that process's own temporary files and try again. Clearing them in the product
            # is MG-4970.
            file(STRINGS "${DIR}/kill-${attempt}/pid" kpid LIMIT_COUNT 1)
            file(GLOB own LIST_DIRECTORIES false "${DIR}/clips/.${clip}.*.${kpid}-*.tmp")
            if(NOT own)
                break()
            endif()
            message(STATUS "step 6: attempt ${attempt} was killed inside its own write; removing ${own} and trying again")
            file(REMOVE ${own})
            set(killed "killed late (attempt ${attempt})")
        else()
            list(APPEND ended "${killed}, exit ${killed_EXIT}")
        endif()
        # Ended on its own or was killed in its own write: store the older clip again (same bytes), then try once more.
        run(0 "${EXE}" part-clip "${SONG}" --part bass --section b --tail 0.5 --dir "${DIR}/clips")
        file(SHA256 "${DIR}/clips/${clip}.mid" again_mid)
        file(SHA256 "${DIR}/clips/${clip}.wav" again_wav)
        if(NOT again_mid STREQUAL older_mid OR NOT again_wav STREQUAL older_wav)
            message(FATAL_ERROR "step 6: the older write, repeated after a run that ended by itself, gave other bytes")
        endif()
    endforeach()
    if(NOT killed MATCHES "^killed at")
        message(FATAL_ERROR "step 6: no attempt was killed at its start (${ended}; last: ${killed}); nothing was killed before its write")
    endif()
endif()
hash_after_kill("${DIR}/clips/${clip}.mid" after_mid)
hash_after_kill("${DIR}/clips/${clip}.wav" after_wav)
if(after_mid STREQUAL older_mid AND after_wav STREQUAL older_wav)
    set(kill_state "older clip kept whole")
else()
    set(kill_state "killed during its own write")
endif()
run(0 "${EXE}" part-clip "${SONG}" --part bass --section b --tail 1.5 --dir "${DIR}/clips")
if(NOT LAST_OUT MATCHES "part_clip name=\"${clip}\"")
    message(FATAL_ERROR "step 6: the restart does not name the clip:\n${LAST_ALL}")
endif()
foreach(ext mid wav)
    file(SHA256 "${DIR}/clips/${clip}.${ext}" got)
    file(SHA256 "${DIR}/reference/${clip}.${ext}" want)
    if(NOT got STREQUAL want)
        message(FATAL_ERROR "step 6: after the kill and restart ${clip}.${ext} differs from the clean reference")
    endif()
endforeach()
file(GLOB left "${DIR}/clips/*")
list(LENGTH left n_left)
if(NOT n_left EQUAL 2)
    message(FATAL_ERROR "step 6: the clip folder holds ${n_left} files after the restart: ${left}")
endif()
# 7. MG-1557: the engine description a person reads names a seed that changes only the rhythm.
run(0 "${EXE}" catalog rg_metric_displacement)
if(NOT LAST_OUT MATCHES "seed_note=seed leaves the pitches unchanged")
    message(FATAL_ERROR "step 7: catalog rg_metric_displacement does not say the seed leaves the pitches unchanged:\n${LAST_ALL}")
endif()
message("group5_midi_export_e2e: OK (verdict ${verdict}; killed run: ${killed}, ${kill_state})")
