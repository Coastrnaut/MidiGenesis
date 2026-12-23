# MG-3743 US4 / SC-003: the 57 presets that existed before MG-3743 generate byte-identical MIDI for seed 1. The hashes
# were recorded with the build of main 8fcaf315bb (before the change); a mismatch names the preset.
# MG-2071 (drum idioms mg-2071-v1) is an intended version change of two presets: the trap and lofi_hiphop lines were
# re-recorded from the MG-2071 build (trap hi-hat rolls before section changes, lo-fi late beat-2 snare); the other 55 are unchanged.
# MG-1544 amendment 005 (owner 2026-12-21: the pad and bass guard is on for new songs) re-recorded polymetric_additive: the
# guard repairs its held bass in sections a1, b and outro; with --no-guard-pad-bass it still gives the old 0f5dd6d908ef... bytes.
# MG-3844 (the theme track leaves out its notes in theme sections below its entry energy) re-recorded 16 presets:
# progressive_trance, techno, ambient, experimental, drum_and_bass, halftime_bass, breakbeat, uk_two_step, electro, downtempo,
# trip_hop, dark_ambient, generative_ambient, boom_bap, lofi_hiphop and trap. Old and new values are in
# specs/3844-mg-3844-theme-respects-entry-energy/converge.md.
# cmake -DEXE=<midigenesis> -DHASHES=<hashes.txt> -DWORK=<dir> -P presets_unchanged.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(STRINGS "${HASHES}" rows)
list(LENGTH rows n)
if(NOT n EQUAL 57)
    message(FATAL_ERROR "expected 57 recorded presets, found ${n}")
endif()
set(bad "")
foreach(row IN LISTS rows)
    string(REPLACE " " ";" parts "${row}")
    list(GET parts 0 id)
    list(GET parts 1 want)
    execute_process(COMMAND "${EXE}" generate --preset ${id} --seed 1 --out "${WORK}/${id}.mid" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    if(NOT rc EQUAL 0)
        list(APPEND bad "${id} (exit ${rc})")
        continue()
    endif()
    file(SHA256 "${WORK}/${id}.mid" got)
    if(NOT got STREQUAL want)
        list(APPEND bad "${id} (${got})")
    endif()
endforeach()
if(bad)
    message(FATAL_ERROR "presets whose seed-1 MIDI changed: ${bad}")
endif()
message(STATUS "presets_unchanged: OK (57 presets)")
