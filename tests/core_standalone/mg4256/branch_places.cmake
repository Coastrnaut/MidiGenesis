# MG-4256 FR-005/FR-006: every place in src that creates a branch without its first version stands in the list below with its
# reason (contracts/places.md). A new draft with a version is stored with commitOnNewBranch or commitSequenceOnNewBranch, so a
# failure in between leaves nothing. Reads the sources only.
#   cmake -DROOT=<repository> [-DPLANT=place|order] -P branch_places.cmake
#   (place: one unlisted place; order: a song command that asks its planner first; both must be found)
cmake_minimum_required(VERSION 3.25)
set(places
    "src/workspace/service.cpp|3"           # the functions themselves
    "src/workspace/writer_queue.cpp|2"      # hands the call on
    "src/workspace/commands.cpp|1"          # the person asked for a branch
    "src/cli/studio/studio_branch.cpp|2"    # the person asked for a branch
    "src/workspace/favourite_branch.cpp|1"  # a branch at a stored version
    "src/orchestration/approval_inbox.cpp|1"  # a branch at a stored version
    "src/workspace/album_store.cpp|1"       # an empty song of an album, asked for by the person
    "src/cli/studio/studio_song.cpp|1"      # the place of a paid run, before its first request
    "src/orchestration/sentence_song.cpp|1" # the place of a paid run, before its first request
    "src/cli/studio/studio_auto.cpp|2"      # the place of a run; and the automatic revision (two steps, MG-4684)
    "src/composer/autonomous_album.cpp|1"   # the place of a run, before its work
    "src/cli/studio/studio_script.cpp|1"    # the place of a script, before its lines
    "src/mcp/workspace.cpp|1"               # a song in memory
    "src/workspace/salvage_restore.cpp|1"   # a branch of a salvaged song at a version already copied into the new song (MG-1641)
    "src/arrange/template_alternative.cpp|1"  # two steps, MG-4684
    "src/orchestration/candidates/reimport_candidate.cpp|1")  # two steps, MG-4684
set(failures 0)
set(seen 0)
file(GLOB_RECURSE sources RELATIVE "${ROOT}" "${ROOT}/src/*.cpp" "${ROOT}/src/*.h" "${ROOT}/src/*.mm")
if(PLANT STREQUAL "place")
    list(APPEND sources "src/planted/new_place.cpp")
endif()
foreach(source IN LISTS sources)
    if(source STREQUAL "src/planted/new_place.cpp")
        set(text "auto b = service.createBranch(name, kind, from, person)")
    else()
        file(READ "${ROOT}/${source}" text)
        string(REGEX REPLACE "//[^\n]*" "" text "${text}")
    endif()
    string(REGEX REPLACE "[][;]" "," text "${text}")
    string(REGEX MATCHALL "create(Run)?Branch(FromVersion)?\\(" found "${text}")
    list(LENGTH found count)
    set(want 0)
    foreach(place IN LISTS places)
        if(place MATCHES "^(.*)[|]([0-9]+)$" AND CMAKE_MATCH_1 STREQUAL source)
            set(want ${CMAKE_MATCH_2})
            math(EXPR seen "${seen} + 1")
        endif()
    endforeach()
    if(NOT count EQUAL want)
        message("FAIL ${source}: ${count} places create a branch by itself, expected ${want}. Store a draft together with its version, or list the place with its reason.")
        math(EXPR failures "${failures} + 1")
    endif()
endforeach()
list(LENGTH places listed)
if(NOT seen EQUAL listed)
    message("FAIL ${seen} of the ${listed} listed files were read")
    math(EXPR failures "${failures} + 1")
endif()
# The place comes before the first request of the song command.
file(READ "${ROOT}/src/cli/studio/studio_song.cpp" song)
string(REGEX REPLACE "//[^\n]*" "" song "${song}")
if(PLANT STREQUAL "order")
    string(PREPEND song "planner.begin(request)")
endif()
string(FIND "${song}" "createBranch(" draft)
string(FIND "${song}" "planner.begin(" request)
if(draft LESS 0 OR request LESS 0 OR draft GREATER request)
    message("FAIL src/cli/studio/studio_song.cpp: the draft must be created before the planner is asked")
    math(EXPR failures "${failures} + 1")
endif()
if(failures GREATER 0)
    message(FATAL_ERROR "branch_places: ${failures} failure(s)")
endif()
message("branch_places: OK")
