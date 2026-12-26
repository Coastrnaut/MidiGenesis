# MG-4935: runs `mg_repo_check fixture-manifest --main` on the committed fixture files and on changed copies.
# The copies hold only main/, the manifest and the sidecar schema, so a run that needs any other file is red.
cmake_minimum_required(VERSION 3.25)
set(fixtures "tests/fixtures/r6")
set(failures 0)

# run(<case> <root> <exit code> <text the output must hold> [<option> ...])
function(run case root want_exit want_text)
    execute_process(COMMAND "${EXE}" fixture-manifest --root "${root}" --main ${ARGN}
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
    string(FIND "${out}" "${want_text}" at)
    if("${code}" STREQUAL "${want_exit}" AND NOT at EQUAL -1)
        message(STATUS "${case}: exit ${code}, as expected")
    else()
        message(STATUS "${case}: FAILED, exit ${code}, expected ${want_exit} with \"${want_text}\"\n${out}${err}")
        math(EXPR n "${failures} + 1")
        set(failures ${n} PARENT_SCOPE)
    endif()
endfunction()

# copy(<case>): a fresh copy; sets `copy_root` (the root for the program) and `copy` (its fixture folder)
function(copy case)
    set(root "${WORK}/${case}")
    file(REMOVE_RECURSE "${root}")
    file(COPY "${ROOT}/${fixtures}/main" "${ROOT}/${fixtures}/manifest.json" "${ROOT}/${fixtures}/brief-targets.schema.json"
        DESTINATION "${root}/${fixtures}")
    set(copy_root "${root}" PARENT_SCOPE)
    set(copy "${root}/${fixtures}" PARENT_SCOPE)
endfunction()

# One changed character; the length stays the same.
function(change_song path)
    file(READ "${path}" text)
    string(REPLACE "2026-12-04" "2026-12-05" changed "${text}")
    if(changed STREQUAL text)
        message(FATAL_ERROR "the planted change found nothing to change in ${path}")
    endif()
    file(CONFIGURE OUTPUT "${path}" CONTENT "${changed}" @ONLY NEWLINE_STYLE UNIX)
endfunction()

set(ok "fixture manifest: OK (main set: 74 files, set ")
run("committed files" "${ROOT}" 0 "${ok}")

copy(untouched)
run("untouched copy without the seal and the results" "${copy_root}" 0 "${ok}")

copy(changed_song)
file(SHA256 "${copy}/main/songs/main-07.mgl" old_hash)
change_song("${copy}/main/songs/main-07.mgl")
run("one character of a song changed" "${copy_root}" 1 "error: hash mismatch: main/songs/main-07.mgl")

# The same change with its row in the manifest renewed: only the hash over the list is left to show it.
file(SHA256 "${copy}/main/songs/main-07.mgl" new_hash)
file(READ "${copy}/manifest.json" manifest)
string(REPLACE "${old_hash}" "${new_hash}" renewed "${manifest}")
if(renewed STREQUAL manifest)
    message(FATAL_ERROR "the manifest holds no row with the hash of main-07.mgl")
endif()
file(WRITE "${copy}/manifest.json" "${renewed}")
run("song and its row changed together" "${copy_root}" 1 "error: set hash does not recompute from the listed files")

copy(missing_brief)
file(REMOVE "${copy}/main/briefs/main-03.md")
run("a brief missing" "${copy_root}" 1 "error: missing listed file: main/briefs/main-03.md")

copy(extra_song)
file(WRITE "${copy}/main/songs/extra.mgl" "x")
run("one more file among the songs" "${copy_root}" 1 "error: unlisted file: main/songs/extra.mgl")

run("--main with --all" "${ROOT}" 2 "--main cannot be combined with --all" --all)

file(REMOVE_RECURSE "${WORK}")
if(failures GREATER 0)
    message(FATAL_ERROR "frozen fixtures: ${failures} of 7 cases failed")
endif()
message(STATUS "frozen fixtures: 7 of 7 cases as expected")
