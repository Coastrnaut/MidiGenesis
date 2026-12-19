# MG-3764 cli.mgl_decompile_overlap: `mgl decompile` keeps each track whole (same-pitch overlaps shortened and counted);
# --overlap-lanes gives the MG-665 <track>_overlap tracks, named in the summary note. A song made by the test (funk,
# seed 7, Music's S10 reproduction); no delivered song. cmake -DEXE=<exe> -DDIR=<work dir> -P mgl_decompile_overlap.cmake
cmake_minimum_required(VERSION 3.25)
function(run expect)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT "${rc}" STREQUAL "${expect}")
        message(FATAL_ERROR "exit ${rc}, expected ${expect}: ${ARGN}\nstdout:\n${out}\nstderr:\n${err}")
    endif()
    set(OUT "${out}" PARENT_SCOPE)
    set(ERR "${err}" PARENT_SCOPE)
endfunction()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
run(0 generate --preset funk --seed 7 --bars 40 --out "${DIR}/f7.mid" --project "${DIR}/f7.mgproj")

# AC-1: one plan track per song track, the overlaps shortened and counted.
run(0 mgl decompile "${DIR}/f7.mgproj" --notes --out "${DIR}/whole.mgl")
file(READ "${DIR}/whole.mgl" whole)
string(REGEX MATCHALL "\nTRACK [A-Za-z0-9_]+" tracks "${whole}")
list(LENGTH tracks n)
if(NOT n EQUAL 4 OR whole MATCHES "_overlap" OR ERR MATCHES "mgl\\.decompile\\.overlap:")
    message(FATAL_ERROR "AC-1: expected 4 tracks and no overflow lane, got ${n}:\n${tracks}\n${ERR}")
endif()
if(NOT ERR MATCHES "warning mgl\\.decompile\\.overlap_trimmed: ([0-9]+) same-pitch overlapping note\\(s\\) were shortened")
    message(FATAL_ERROR "AC-1: no overlap_trimmed count:\n${ERR}")
endif()
run(0 mgl validate "${DIR}/whole.mgl")
run(0 mgl compile "${DIR}/whole.mgl" --out "${DIR}/whole.mid")

# AC-2: the opt-in split, named in the summary.
run(0 mgl decompile "${DIR}/f7.mgproj" --notes --overlap-lanes --out "${DIR}/lanes.mgl")
file(READ "${DIR}/lanes.mgl" lanes)
if(NOT lanes MATCHES "\nTRACK [A-Za-z0-9]+_overlap" OR ERR MATCHES "overlap_trimmed"
   OR NOT ERR MATCHES "note mgl\\.decompile\\.overlap: [0-9]+ same-pitch overlapping note\\(s\\) were moved to overflow lane track\\(s\\) [a-z]+_overlap")
    message(FATAL_ERROR "AC-2: --overlap-lanes does not give named overflow lanes:\n${ERR}")
endif()

# SC-003: a song without overlaps gives the same plan with and without the flag.
file(WRITE "${DIR}/tune.abc" "X:1\nT:Tune\nM:4/4\nL:1/4\nK:C\nC D E F | G4 |]\n")
run(0 mgl import "${DIR}/tune.abc" --out "${DIR}/tune.mgl" --project "${DIR}/tune.mgproj")
run(0 mgl decompile "${DIR}/tune.mgproj" --notes --out "${DIR}/t1.mgl")
run(0 mgl decompile "${DIR}/tune.mgproj" --notes --overlap-lanes --out "${DIR}/t2.mgl")
file(SHA256 "${DIR}/t1.mgl" h1)
file(SHA256 "${DIR}/t2.mgl" h2)
if(NOT h1 STREQUAL h2 OR ERR MATCHES "mgl\\.decompile\\.overlap")
    message(FATAL_ERROR "SC-003: a song without overlaps changed with --overlap-lanes")
endif()
message(STATUS "cli.mgl_decompile_overlap: OK")
