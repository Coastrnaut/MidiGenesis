# MG-1427: midigenesis render --loop-bars writes a loop whose lead-in plays once, and leaves the song's file alone.
# cmake -DCLI=<midigenesis> -DWORK=<dir> -P render_loop_audition.cmake
# The song is written here by hand: four bars of 4/4 at 120 BPM (a bar lasts 2 s), one note per bar, the last one high.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(stop what)
    message(FATAL_ERROR "render_loop_audition: ${what}")
endfunction()
function(render want out)
    execute_process(COMMAND "${CLI}" render song.mgproj ${ARGN} WORKING_DIRECTORY "${WORK}"
        RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
    if(NOT _rc EQUAL want)
        stop("expected exit ${want}, got ${_rc}: render song.mgproj ${ARGN}\n${_o}${_e}")
    endif()
    set(${out} "${_o}${_e}" PARENT_SCOPE)
endfunction()
function(expect text pattern)
    if(NOT text MATCHES "${pattern}")
        stop("expected '${pattern}' in:\n${text}")
    endif()
endfunction()

set(body "{\"chords\":[],\"key\":{\"scale\":\"major\",\"tonic\":0},\"keyChanges\":[],\"metadata\":{},\"motifs\":[],\"nextId\":20,\"schema\":\"midigenesis.composition\",\"schemaVersion\":1,\"sections\":[],\"seed\":1,\"time\":{\"meters\":[{\"bar\":0,\"denominator\":4,\"numerator\":4}],\"ppq\":480,\"tempos\":[{\"microsPerQuarter\":500000,\"tick\":0}]},\"title\":\"Loop\",\"tracks\":[{\"channel\":0,\"controls\":[],\"engine\":\"\",\"id\":10,\"locked\":false,\"muted\":false,\"name\":\"Lead\",\"notes\":[[1,0,480,60,90,0,false,\"\"],[2,1920,480,62,90,0,false,\"\"],[3,3840,480,64,90,0,false,\"\"],[4,5760,1920,120,90,0,false,\"\"]],\"program\":0,\"role\":\"lead\",\"solo\":false}]}")
string(SHA256 sha "${body}")
# file(WRITE) writes CRLF on Windows, which breaks the body hash; file(CONFIGURE) keeps LF and adds the final newline.
set(_ps_text "{\"contentSha256\":\"${sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${body}")
file(CONFIGURE OUTPUT "${WORK}/song.mgproj" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
file(SHA256 "${WORK}/song.mgproj" before)

# Bar 3 with one bar before it, three passes: 4 s, then twice 2 s.
render(0 out --out loop.wav --loop-bars 3-3 --passes 3)
expect("${out}" "loop pass 1: 2.000-6.000 s\r?\nloop pass 2: 4.000-6.000 s\r?\nloop pass 3: 4.000-6.000 s")
expect("${out}" "wrote loop.wav seconds=8 .* transpose=0")
file(SIZE "${WORK}/loop.wav" size)
if(NOT size EQUAL 1411244)  # 44 + 8 s * 44100 * 2 channels * 2 bytes
    stop("loop.wav has ${size} bytes")
endif()
# A shift changes the sound, not the length and not the song.
render(0 out --out up.wav --loop-bars 3-3 --passes 3 --transpose -3)
expect("${out}" "transpose=-3")
file(SIZE "${WORK}/up.wav" size)
file(SHA256 "${WORK}/loop.wav" plain)
file(SHA256 "${WORK}/up.wav" shifted)
if(NOT size EQUAL 1411244 OR plain STREQUAL shifted)
    stop("the shifted loop has the wrong length or the same sound")
endif()

# Refusals write nothing.
render(2 out --out no.wav --passes 3)
render(2 out --out no.wav --loop-bars 3)
render(2 out --out no.wav --loop-bars 3-3 --passes two)
render(2 out --out no.wav --loop-bars 3-3 --ab song.mgproj --out-b other.wav)
render(2 out --out song.mgproj --loop-bars 3-3)
render(5 out --out no.wav --loop-bars 3-9)
expect("${out}" "transport.loop_bars")
render(5 out --out no.wav --loop-bars 3-3 --passes 65)
expect("${out}" "transport.loop_passes")
render(5 out --out no.wav --loop-bars 4-4 --transpose 8)
expect("${out}" "transport.loop_transpose_range. track 'Lead', bar 4: note 120")
file(SHA256 "${WORK}/song.mgproj" after)
if(EXISTS "${WORK}/no.wav" OR EXISTS "${WORK}/other.wav" OR NOT before STREQUAL after)
    stop("a refused command wrote a file, or the song changed")
endif()
message(STATUS "render_loop_audition: OK")
