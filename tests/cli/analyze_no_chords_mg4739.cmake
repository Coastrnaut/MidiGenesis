# MG-4739 cli.analyze_no_chords: the per-track chord fit of `midigenesis analyze`. Three songs: a plan without HARMONY, the
# MIDI file of a plan with chords (a .mid keeps no chords), and the project of that plan. Without chords both chord shares
# are null and the reason is "no chord map"; with chords the block is exactly the one of the version before MG-4739.
# Inputs: -DEXE -DFIXTURES -DWORK.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
function(run out_var)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "midigenesis ${ARGN} failed (${rc}): ${err}")
    endif()
    set(${out_var} "${out}" PARENT_SCOPE)
endfunction()
function(expect_fit file want)
    run(out analyze "${WORK}/${file}")
    string(JSON got GET "${out}" melodyChordFit)
    string(JSON same EQUAL "${got}" "${want}")
    if(NOT same)
        message(FATAL_ERROR "melodyChordFit of ${file} is\n${got}\nnot\n${want}")
    endif()
endfunction()
run(ignored mgl compile "${FIXTURES}/mg4739-no-chords.mgl" --out "${WORK}/none.mid" --project "${WORK}/none.mgproj" --seed 1)
run(ignored mgl compile "${FIXTURES}/mg2288-motifs.mgl" --out "${WORK}/chords.mid" --project "${WORK}/chords.mgproj" --seed 1)

set(no_share "\"chord_tone_time\": null, \"strong_beat_chord_tones\": null, \"reason\": \"no chord map\", \"in_scale_time\": 1.0")
expect_fit(none.mgproj "[{\"track\": \"MEL\", \"role\": \"lead\", \"notes\": 8, \"range\": [72, 77], ${no_share}},
                         {\"track\": \"LOW\", \"role\": \"pad\", \"notes\": 8, \"range\": [72, 77], ${no_share}}]")
expect_fit(chords.mid "[{\"track\": \"MEL\", \"role\": \"lead\", \"notes\": 16, \"range\": [72, 84], ${no_share}},
                        {\"track\": \"BASS\", \"role\": \"bass\", \"notes\": 32, \"range\": [36, 65], ${no_share}}]")
# The values of the version before (published build c3c9a59fe9): no reason, nothing else new.
expect_fit(chords.mgproj "[{\"track\": \"MEL\", \"role\": \"lead\", \"notes\": 16, \"range\": [72, 84], \"in_scale_time\": 1.0,
                            \"chord_tone_time\": 0.625, \"strong_beat_chord_tones\": 0.875},
                           {\"track\": \"BASS\", \"role\": \"bass\", \"notes\": 32, \"range\": [36, 65], \"in_scale_time\": 1.0,
                            \"chord_tone_time\": 1.0, \"strong_beat_chord_tones\": 1.0}]")
message(STATUS "cli.analyze_no_chords: OK")
