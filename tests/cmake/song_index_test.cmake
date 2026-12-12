# MG-3456: planted-folder test of cmake/song_index.cmake, cases T1..T9 of
# specs/3456-mg-3456-offline-song-indexes/contracts/song-index.md.
#   cmake -DWORK=<scratch dir> -P song_index_test.cmake
# Every file is made up here and stays under WORK; the results repository is never read.
cmake_minimum_required(VERSION 3.25)
if(NOT WORK)
    message(FATAL_ERROR "song_index_test: pass -DWORK=<scratch dir>")
endif()
file(TO_CMAKE_PATH "${WORK}" WORK)
get_filename_component(_tool "${CMAKE_CURRENT_LIST_DIR}/../../cmake/song_index.cmake" ABSOLUTE)

# Runs the tool and expects success (want = ok) or a refusal (want = refuse) with `text` in its output.
function(expect name want text)
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGN} -P "${_tool}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    # CMake wraps long error lines, so every run of line ends and spaces becomes one space.
    string(REGEX REPLACE "[\n ]+" " " all "${out}${err}")
    string(FIND "${all}" "${text}" at)
    if((want STREQUAL "ok" AND NOT rc EQUAL 0) OR (want STREQUAL "refuse" AND rc EQUAL 0) OR at EQUAL -1)
        message(FATAL_ERROR "song_index_test: ${name}: exit ${rc}, wanted ${want} with '${text}':\n${out}${err}")
    endif()
    message(STATUS "song_index_test: ${name} ok")
endfunction()

function(expect_absent name path)
    if(EXISTS "${path}")
        message(FATAL_ERROR "song_index_test: ${name}: ${path} must not exist")
    endif()
endfunction()

# The hash of every file of a folder as one text, to show that the source is untouched.
function(snapshot dir result)
    file(GLOB_RECURSE files RELATIVE "${dir}" "${dir}/*")
    list(SORT files)
    set(text "")
    foreach(f IN LISTS files)
        file(SHA256 "${dir}/${f}" h)
        string(APPEND text "${f} ${h}\n")
    endforeach()
    set(${result} "${text}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
set(src "${WORK}/src")
set(out "${WORK}/out")
set(index "${out}/E1/songs/index.csv")
file(WRITE "${src}/E1/b/two.mid" "abc")
file(WRITE "${src}/E1/b/deep/er/UPPER.MID" "abc")
file(WRITE "${src}/E1/a.mid" "")
file(WRITE "${src}/E1/B.mid" "abc")
file(WRITE "${src}/E1/notes.json" "{}")
file(WRITE "${src}/E1/HoldOut-x/hidden.mid" "hidden")
file(WRITE "${src}/E1/b/my-holdout.mid" "hidden")
file(WRITE "${src}/E2/one.mid" "abc")
file(WRITE "${src}/empty/readme.txt" "no songs")
file(WRITE "${WORK}/bad/comma/a,b.mid" "abc")
file(WRITE "${WORK}/bad/bracket/a[b.mid" "abc")
file(WRITE "${WORK}/bad/semicolon/a;b.mid" "abc")
snapshot("${src}" before)
set(args "-DSOURCE=${src}" "-DOUT=${out}")

# T1 exact text (published SHA-256 values of "abc" and of an empty file; capitals sort first in byte order), T3
set(abc "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
set(nothing "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855")
expect(T1 ok "OK 5 rows in 2 files" ${args} "-DENTRIES=E1\\;E2")
file(READ "${index}" text HEX) # HEX, so a carriage return would show
string(HEX "path,sha256,bytes\nB.mid,${abc},3\na.mid,${nothing},0\nb/deep/er/UPPER.MID,${abc},3\nb/two.mid,${abc},3\n" want)
if(NOT text STREQUAL want)
    file(READ "${index}" text)
    message(FATAL_ERROR "song_index_test: T1: unexpected index:\n${text}")
endif()

# T2 second write, T4 check
expect(T2 ok "E1: 4 rows, unchanged" ${args} "-DENTRIES=E1\\;E2")
file(READ "${index}" again HEX)
if(NOT again STREQUAL text)
    message(FATAL_ERROR "song_index_test: T2: the second write changed the index")
endif()
expect(T4 ok "OK 5 rows in 2 files" ${args} "-DENTRIES=E1\\;E2" -DMODE=check)

# T7 and T8 refusals leave nothing behind
expect(T7-missing-entry refuse "no such entry" ${args} -DENTRIES=E9)
expect(T7-no-songs refuse "no .mid" ${args} -DENTRIES=empty)
expect(T7-no-out refuse "pass -DSOURCE" "-DSOURCE=${src}" -DENTRIES=E1)
expect(T7-holdout refuse "holdout" ${args} -DENTRIES=E1/HoldOut-x)
expect(T7-mode refuse "MODE" ${args} -DENTRIES=E1 -DMODE=other)
foreach(bad IN ITEMS comma bracket semicolon)
    expect(T8-${bad} refuse "unsafe name" "-DSOURCE=${WORK}/bad" "-DOUT=${out}" -DENTRIES=${bad})
    expect_absent(T8-${bad} "${out}/${bad}")
endforeach()
expect_absent(T7 "${out}/E9")
expect_absent(T7 "${out}/empty")
expect_absent(T7 "${out}/E1/HoldOut-x")

# T9 source untouched by every run above
snapshot("${src}" after)
if(NOT after STREQUAL before)
    message(FATAL_ERROR "song_index_test: T9: the source folder changed")
endif()

# T5 changed, missing and unlisted songs
file(WRITE "${src}/E1/B.mid" "abd")
expect(T5-changed refuse "first differing row: B.mid," ${args} -DENTRIES=E1 -DMODE=check)
file(REMOVE "${src}/E1/B.mid")
expect(T5-missing refuse "first differing row: B.mid," ${args} -DENTRIES=E1 -DMODE=check)
file(WRITE "${src}/E1/B.mid" "abc")
file(WRITE "${src}/E1/z.mid" "abc")
expect(T5-unlisted refuse "first differing row: z.mid," ${args} -DENTRIES=E1 -DMODE=check)
expect(T5-no-index refuse "no index" ${args} "-DOUT=${WORK}/none" -DENTRIES=E2 -DMODE=check)

# T6 an index with other content is never overwritten
expect(T6 refuse "already exists with other content" ${args} -DENTRIES=E1)
file(READ "${index}" kept HEX)
if(NOT kept STREQUAL again)
    message(FATAL_ERROR "song_index_test: T6: the existing index was changed")
endif()
message(STATUS "song_index_test: OK")
