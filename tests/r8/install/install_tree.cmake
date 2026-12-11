# MG-1020 (Round 8 F07-5, R8F07-AC05 and R8F07-AC04 product subset) CTest cli.r8_install_tree_offline.
# 1. The two DAW host scripts moved to tools/daw keep their bytes: SHA-256 of the file with CRLF folded to LF equals the
#    Git blob digest taken by hand before the move (independent oracle).
# 2. `cmake --install` of the build folder into "<WORK>/mg install tree" (spaces; a non-ASCII prefix makes the Qt
#    attribution step fail, reported to the lead as finding F-1020-1, out of scope here); a failed install stops the
#    test with its exit code and the end of its log. An installed-tree manifest (relative path, size, SHA-256 per file,
#    sorted) is written to <WORK>/installed-manifest.txt.
# 3. The build-tree CLI generates the reference song (preset techno, seed 7). Then, from the unrelated folder
#    <WORK>/elsewhere with a search path of operating-system folders only (no checkout, no Qt folder), the installed CLI
#    generates the same song (byte-identical) and exports it with midi-export (at least one .mid written).
# 4. Docs-absence rule (product subset): every installed run exits 0 and neither stdout nor stderr names docs/ or docs\.
#    Planted negative: `validate docs/planted.mid` from the same folder (no docs there) must be flagged by that rule.
# Writes only inside WORK; never the checkout, out/ or the holdout.
#   cmake -DBUILD=<build dir> -DCLI=<build-tree midigenesis> -DREPO=<repo> -DWORK=<dir> [-DCONFIG=<cfg>] -P install_tree.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v BUILD CLI REPO WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "install_tree: pass -D${_v}=...")
    endif()
endforeach()
set(bad "")

# ---- 1. moved scripts keep their bytes ----
set(scripts_ok 0)
# Each spec is "<path>=<move digest>[|<later digest>...]": the first value is the MG-1020 move digest and never changes;
# a later value is appended (never replacing one) only by a feature that changes the script's content on purpose:
# MG-1088 (Round 8 F22-1, shared file S10) adds report schema 2 to reaper_import_check.lua.
foreach(spec "tools/daw/reaper_import_check.lua=b712500c012c739a89973c453a503ca010c6c9f5b255bcaeef93fe3b7922264a|2b7681c5fe9d525ab8c4fdaab2f6f8e3d197ae1042db650b11ac04a4d6799b88"
             "tools/daw/ableton/MidiGenesisCheck/__init__.py=2eec7c9325b51b1b0ce98ecd73e9c1e69bb17f5c8442d0f94c790998027bbddb")
    string(FIND "${spec}" "=" eq)
    string(SUBSTRING "${spec}" 0 ${eq} rel)
    math(EXPR eq "${eq} + 1")
    string(SUBSTRING "${spec}" ${eq} -1 want)
    if(NOT EXISTS "${REPO}/${rel}")
        list(APPEND bad "missing ${rel}")
        continue()
    endif()
    file(READ "${REPO}/${rel}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    string(SHA256 got "${text}")
    string(REPLACE "|" ";" want "${want}")
    if(got IN_LIST want)
        math(EXPR scripts_ok "${scripts_ok} + 1")
    else()
        list(JOIN want ", " want_text)
        list(APPEND bad "${rel}: sha256 ${got}, want one of ${want_text} (bytes changed by the move)")
    endif()
endforeach()

# ---- 2. install into a path with spaces ----
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/elsewhere/export")  # midi-export needs an existing destination (production.no_parent)
set(PREFIX "${WORK}/mg install tree")
set(cfg "")
if(CONFIG)
    set(cfg --config "${CONFIG}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --install "${BUILD}" ${cfg} --prefix "${PREFIX}"
                OUTPUT_VARIABLE iout ERROR_VARIABLE ierr RESULT_VARIABLE irc)
if(NOT irc EQUAL 0)
    string(LENGTH "${iout}${ierr}" n)
    set(tail "${iout}${ierr}")
    if(n GREATER 2000)
        math(EXPR start "${n} - 2000")
        string(SUBSTRING "${iout}${ierr}" ${start} -1 tail)
    endif()
    message(FATAL_ERROR "install_tree: cmake --install failed (exit ${irc}); end of log:\n${tail}")
endif()
file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${PREFIX}" "${PREFIX}/*")
list(SORT files)
list(LENGTH files nfiles)
set(manifest "")
foreach(f IN LISTS files)
    if(IS_SYMLINK "${PREFIX}/${f}")
        # MAC-R8-008: a macOS .framework holds symlinks (Resources -> Versions/Current/Resources); list the link target
        file(READ_SYMLINK "${PREFIX}/${f}" target)
        string(APPEND manifest "${f}\tlink\t${target}\n")
        continue()
    endif()
    file(SIZE "${PREFIX}/${f}" size)
    file(SHA256 "${PREFIX}/${f}" h)
    string(APPEND manifest "${f}\t${size}\t${h}\n")
endforeach()
file(WRITE "${WORK}/installed-manifest.txt" "${manifest}")
set(exe "${PREFIX}/bin/midigenesis${CMAKE_EXECUTABLE_SUFFIX}")
if(CMAKE_HOST_WIN32)
    set(exe "${PREFIX}/bin/midigenesis.exe")
elseif(CMAKE_HOST_APPLE AND EXISTS "${PREFIX}/MidiGenesis.app/Contents/MacOS/midigenesis")
    set(exe "${PREFIX}/MidiGenesis.app/Contents/MacOS/midigenesis")  # MAC-R8-008: the macOS install is the app bundle
endif()
if(NOT EXISTS "${exe}")
    message(FATAL_ERROR "install_tree: the install holds no ${exe}")
endif()

# ---- 3. reference from the build tree, then installed runs from an unrelated folder ----
execute_process(COMMAND "${CLI}" generate --preset techno --seed 7 --out "${WORK}/reference.mid"
                WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc)
if(NOT rc EQUAL 0 OR NOT EXISTS "${WORK}/reference.mid")
    message(FATAL_ERROR "install_tree: the build-tree CLI could not make the reference (exit ${rc}): ${o}${e}")
endif()
if(CMAKE_HOST_WIN32)
    set(ENV{PATH} "$ENV{SystemRoot}\\System32;$ENV{SystemRoot}")
else()
    set(ENV{PATH} "/usr/bin:/bin")
endif()
unset(ENV{QT_PLUGIN_PATH})

set(docs_free 0)
set(caught 0)
# run(name expect_flagged args...): one installed run judged by the docs-absence rule.
function(judged name expect_flagged)
    execute_process(COMMAND "${exe}" ${ARGN} WORKING_DIRECTORY "${WORK}/elsewhere"
                    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc)
    set(why "")
    if(NOT rc EQUAL 0)
        set(why "exit ${rc}")
    endif()
    string(FIND "${o}${e}" "docs/" a)
    string(FIND "${o}${e}" "docs\\" b)
    if(NOT a EQUAL -1 OR NOT b EQUAL -1)
        string(APPEND why " output names a docs path")
    endif()
    if(expect_flagged)
        if(why)
            message(STATUS "planted ${name}: flagged (${why})")
            math(EXPR c "${caught} + 1")
            set(caught ${c} PARENT_SCOPE)
        else()
            set(bad ${bad} "planted ${name}: not flagged by the docs-absence rule" PARENT_SCOPE)
        endif()
    else()
        if(why)
            set(bad ${bad} "${name}: docs-absence rule broken (${why}): ${o}${e}" PARENT_SCOPE)
        else()
            math(EXPR d "${docs_free} + 1")
            set(docs_free ${d} PARENT_SCOPE)
        endif()
    endif()
endfunction()

judged(generate FALSE generate --preset techno --seed 7 --out song.mid)
set(equal 0)
if(EXISTS "${WORK}/elsewhere/song.mid")
    file(SHA256 "${WORK}/elsewhere/song.mid" hi)
    file(SHA256 "${WORK}/reference.mid" hr)
    if(hi STREQUAL hr)
        set(equal 1)
    else()
        list(APPEND bad "installed song.mid ${hi} differs from the build-tree reference ${hr}")
    endif()
else()
    list(APPEND bad "the installed generate wrote no song.mid")
endif()
judged(midi-export FALSE midi-export song.mid --dir export)
file(GLOB_RECURSE exported "${WORK}/elsewhere/export/*.mid")
if(NOT exported)
    list(APPEND bad "midi-export wrote no .mid file")
endif()
judged(validate-docs TRUE validate docs/planted.mid)

if(bad)
    foreach(b IN LISTS bad)
        message(NOTICE "FAIL ${b}")
    endforeach()
    message(FATAL_ERROR "r8_install_tree: failed")
endif()
message(STATUS "r8_install_tree: OK (${scripts_ok}/2 scripts unchanged, ${nfiles} files installed, generate equal ${equal}/1, ${docs_free}/2 runs docs-free, planted ${caught}/1 caught)")
