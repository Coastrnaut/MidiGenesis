cmake_minimum_required(VERSION 3.25)
# MG-4163 cli.midi_checks_seen: the four MIDI checks on the user's way, on files the core driver plants.
#   cmake -DTOOL=<mg_core_tests> -DMG=<midigenesis> -DWORK=<dir> -P midi_checks_seen.cmake
# midigenesis validate names the same key held in two tracks on one channel (a warning), a file track split by channel
# and a tempo change inside a bar (notes, never warnings); midigenesis adherence --findings names a note that rings more
# than one bar past the requested end. The clean twins give none of these lines. PF-3: each expected line is looked for
# again in the output with that line taken out, and must be missing there (the check cannot pass on its own planted copy).
foreach(v TOOL MG WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "midi_checks_seen: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${TOOL}" midi_checks_seen_check write "${WORK}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "writing the planted files failed (${rc}): ${out}${err}")
endif()

# count(<text> <literal> <outvar>): occurrences of a literal string.
function(count text literal outvar)
    string(REPLACE "${literal}" "\n@@@\n" marked "${text}")
    string(REGEX MATCHALL "\n@@@\n" m "${marked}")
    list(LENGTH m n)
    set(${outvar} ${n} PARENT_SCOPE)
endfunction()

# run(<outvar> args...): the command's stdout; fails on a non-zero exit.
function(run outvar)
    execute_process(COMMAND "${MG}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "midigenesis ${ARGN} exited ${rc}\n${out}${err}")
    endif()
    set(${outvar} "${out}" PARENT_SCOPE)
endfunction()

# expect(<label> <text> <literal> <n>): the literal occurs n times; for n >= 1 also PF-3 on a copy without it.
function(expect label text literal want)
    count("${text}" "${literal}" n)
    if(NOT n EQUAL want)
        message(FATAL_ERROR "${label}: expected ${want} x '${literal}', got ${n}\n--- output\n${text}")
    endif()
    if(want GREATER 0)
        string(REPLACE "${literal}" "" planted "${text}")
        count("${planted}" "${literal}" p)
        if(NOT p EQUAL 0)
            message(FATAL_ERROR "${label}: PF-3 the planted copy without the line still matched")
        endif()
    endif()
endfunction()

# AC-1: the same key in two tracks on one channel.
run(o validate "${WORK}/overlap.mid")
expect("overlap.mid" "${o}" "warning [score.overlap_across_tracks] same key C4 on channel 1 sounds in tracks 'A' and 'B' at once" 1)
run(o validate "${WORK}/overlap_clean.mid")
expect("overlap_clean.mid" "${o}" "score.overlap_across_tracks" 0)

# AC-3: one file track on two channels.
run(o validate "${WORK}/split.mid")
expect("split.mid" "${o}" "note [import.track_split_by_channel] file track 2 'Keys' plays on channels 1, 2; it became the parts 'Keys ch1', 'Keys ch2'" 1)
expect("split.mid" "${o}" "warning [import.track_split_by_channel]" 0)
run(o validate "${WORK}/split_format0.mid")
expect("split_format0.mid" "${o}" "import.track_split_by_channel" 0)

# AC-4: a tempo change inside a bar is a note, never a warning.
run(o validate "${WORK}/tempo.mid")
expect("tempo.mid" "${o}" "note [import.tempo_inside_bar] tempo change to 150 BPM at bar 2 beat 3 (tick 2880) is inside a bar; it is kept at its tick" 1)
expect("tempo.mid" "${o}" "warning [import.tempo_inside_bar]" 0)
run(o validate "${WORK}/tempo_bar.mid")
expect("tempo_bar.mid" "${o}" "import.tempo_inside_bar" 0)

# Reader a44 (US3 scenario 4, SC-005): a ritardando with three real losses. The losses stay warnings and come first; the
# 40 tempo notes are one note line. Each expected line has its PF-3 check; the old readers are planted in the core test.
run(o validate "${WORK}/ritard.mid")
expect("ritard.mid" "${o}" "warning [import.tracks_left_out] " 1)
expect("ritard.mid" "${o}" "warning [import.bytes_left_out] " 1)
expect("ritard.mid" "${o}" "warning [import.release_velocity] " 1)
expect("ritard.mid" "${o}" "note [import.tracks_left_out]" 0)
expect("ritard.mid" "${o}" "import.tempo_inside_bar" 1)
expect("ritard.mid" "${o}" "note [import.tempo_inside_bar] 40 tempo changes are inside a bar and kept at their ticks; the first: tempo change to 120 BPM at bar 1 beat 1 (tick 120)" 1)
string(FIND "${o}" "warning [import.release_velocity]" lossAt)
string(FIND "${o}" "note [import.tempo_inside_bar]" tempoAt)
if(lossAt LESS 0 OR tempoAt LESS 0 OR NOT lossAt LESS tempoAt)
    message(FATAL_ERROR "ritard.mid: the losses must come before the tempo line (${lossAt}, ${tempoAt})\n${o}")
endif()

# The same file through `midigenesis analyze` (its notes go to the error output): the losses say "lost:", never "note:",
# and the 40 tempo notes are one line.
execute_process(COMMAND "${MG}" analyze "${WORK}/ritard.mid" RESULT_VARIABLE rc OUTPUT_VARIABLE aout ERROR_VARIABLE aerr TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "analyze ritard.mid ended with ${rc}: ${aerr}")
endif()
expect("analyze ritard.mid" "${aerr}" "lost: the file has 1 more track" 1)
expect("analyze ritard.mid" "${aerr}" "lost: release velocity" 1)
expect("analyze ritard.mid" "${aerr}" "lost: 2 bytes after the end mark" 1)
expect("analyze ritard.mid" "${aerr}" "note: the file has" 0)
expect("analyze ritard.mid" "${aerr}" "note: 40 tempo changes are inside a bar" 1)
expect("analyze ritard.mid" "${aerr}" "tempo change to" 1)
# `lanes export` opens the file through the same lines (one shared writer), so it says the same.
execute_process(COMMAND "${MG}" lanes export "${WORK}/ritard.mid" --layout general-14 --out "${WORK}/ritard-lanes.mid"
    RESULT_VARIABLE rc OUTPUT_VARIABLE lout ERROR_VARIABLE lerr TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "lanes export ritard.mid ended with ${rc}: ${lerr}")
endif()
expect("lanes export ritard.mid" "${lerr}" "lost: the file has 1 more track" 1)
expect("lanes export ritard.mid" "${lerr}" "lost: 2 bytes after the end mark" 1)
expect("lanes export ritard.mid" "${lerr}" "lost: release velocity" 1)
expect("lanes export ritard.mid" "${lerr}" "note: the file has" 0)
expect("lanes export ritard.mid" "${lerr}" "note: 40 tempo changes are inside a bar" 1)
expect("lanes export ritard.mid" "${lerr}" "tempo change to" 1)

# MG-3545 FR-005: `lanes export` opens a song text too, names the line it cannot read, and refuses a text that is no song.
file(WRITE "${WORK}/text.txt" "SONG \"Made up\"\nTEMPO 100\nMETRE 4/4\nPAT beat KIT\nkick X...X...\ngong X...\nSECTION \"Verse\" bars=2\n1-2 beat\nEND OF SONG\n")
execute_process(COMMAND "${MG}" lanes export "${WORK}/text.txt" --layout general-14 --out "${WORK}/text.mid"
    RESULT_VARIABLE rc OUTPUT_VARIABLE lout ERROR_VARIABLE lerr TIMEOUT 300)
if(NOT rc EQUAL 0 OR NOT EXISTS "${WORK}/text.mid" OR NOT lout MATCHES " notes=[1-9]")
    message(FATAL_ERROR "lanes export text.txt ended with ${rc}: ${lout} ${lerr}")
endif()
expect("lanes export text.txt" "${lerr}" "not read: line 6:" 1)
file(WRITE "${WORK}/diary.txt" "Today it rained.\n")
execute_process(COMMAND "${MG}" lanes export "${WORK}/diary.txt" --layout general-14 --out "${WORK}/diary.mid"
    RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE lerr TIMEOUT 300)
if(NOT rc EQUAL 4 OR EXISTS "${WORK}/diary.mid")
    message(FATAL_ERROR "a text that is no song: exit ${rc}, want 4 and no file: ${lerr}")
endif()

# AC-2: a note that rings past the requested end and the one-bar ring-out.
run(o adherence "${WORK}/ring.mgproj" --brief "${WORK}/brief.json" --findings)
expect("ring.mgproj" "${o}" "a note from bar 4 rings to bar 7, past the requested 4 bars and the one-bar ring-out" 1)
run(o adherence "${WORK}/ring_out.mgproj" --brief "${WORK}/brief.json" --findings)
expect("ring_out.mgproj" "${o}" "form.extra_bars" 0)
message(STATUS "midi_checks_seen: OK")
