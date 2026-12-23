# cli.unicode_paths (MG-3462): midigenesis, midigenesis_mcp, midigenesis_visualhost and mg_repo_check accept absolute
# paths whose folder name holds Polish and Japanese letters (on Windows they run with UTF-8 as their code page,
# cmake/utf8_arguments.manifest); output for an ASCII folder is unchanged. Planted folders under DIR only.
#
#   cmake -DCLI=<midigenesis> -DMCP=<midigenesis_mcp> [-DVISUALHOST=<midigenesis_visualhost>] -DREPO_CHECK=<mg_repo_check>
#         -DDIR=<scratch dir> -P unicode_paths.cmake
#
# Judged by its exit code: any failed check ends with message(FATAL_ERROR). VISUALHOST is empty in a build without Qt;
# its step is then skipped with a note.
cmake_minimum_required(VERSION 3.25)
foreach(v CLI MCP REPO_CHECK DIR)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "unicode_paths.cmake: -D${v}= is required")
    endif()
endforeach()
set(failures 0)
set(checks 0)
set(kMapping "No mapping for the Unicode character")

function(check cond msg)
    cmake_language(EVAL CODE "if(${cond})\n set(_ok ON)\nelse()\n set(_ok OFF)\nendif()")
    math(EXPR c "${checks} + 1")
    set(checks ${c} PARENT_SCOPE)
    if(_ok)
        message("PASS ${msg}")
    else()
        message("FAIL ${msg}")
        math(EXPR f "${failures} + 1")
        set(failures ${f} PARENT_SCOPE)
    endif()
endfunction()

# run(<prefix> <command...>): rc in <prefix>_rc, stdout+stderr in <prefix>_out (read as UTF-8).
function(run prefix)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e ENCODING UTF8)
    set(${prefix}_rc "${rc}" PARENT_SCOPE)
    set(${prefix}_out "${o}${e}" PARENT_SCOPE)
    string(FIND "${o}${e}" "${kMapping}" m)
    if(NOT m EQUAL -1)
        set(mapping_errors "${mapping_errors} ${prefix}" PARENT_SCOPE)
    endif()
endfunction()

file(REMOVE_RECURSE "${DIR}")
set(U "${DIR}/Zażółć 日本語")
set(A "${DIR}/ascii")
file(MAKE_DIRECTORY "${U}/pkg" "${A}/pkg")
set(mapping_errors "")

# 1-2. generate --out into both folders (same bytes) and validate (AC-1, AC-4).
set(genargs generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out)
run(gen "${CLI}" ${genargs} "${U}/song.mid")
run(gena "${CLI}" ${genargs} "${A}/song.mid")
check("\"${gen_rc}\" STREQUAL \"0\" AND EXISTS \"${U}/song.mid\"" "generate --out writes into the folder (exit ${gen_rc})")
set(same_song OFF)
if(EXISTS "${U}/song.mid" AND EXISTS "${A}/song.mid")
    file(SHA256 "${U}/song.mid" h1)
    file(SHA256 "${A}/song.mid" h2)
    if(h1 STREQUAL h2)
        set(same_song ON)
    endif()
endif()
check("same_song" "the generated song is byte-identical to the one in the ASCII folder")
run(val "${CLI}" validate "${U}/song.mid")
run(vala "${CLI}" validate "${A}/song.mid")
string(REPLACE "${U}" "<F>" val_norm "${val_out}")
string(REPLACE "${A}" "<F>" vala_norm "${vala_out}")
check("\"${val_rc}\" STREQUAL \"0\" AND val_norm STREQUAL vala_norm" "validate reads the file there and prints what it prints for the ASCII folder (exit ${val_rc})")

# 3. midi-export --dir: same files, same bytes as in the ASCII twin (AC-1, AC-4).
run(expu "${CLI}" midi-export "${U}/song.mid" --dir "${U}/export")
run(expa "${CLI}" midi-export "${A}/song.mid" --dir "${A}/export")
check("\"${expu_rc}\" STREQUAL \"0\" AND \"${expa_rc}\" STREQUAL \"0\"" "midi-export --dir succeeds in both folders (exit ${expu_rc}, ${expa_rc})")
file(GLOB_RECURSE fu RELATIVE "${U}/export" "${U}/export/*")
file(GLOB_RECURSE fa RELATIVE "${A}/export" "${A}/export/*")
list(SORT fu)
list(SORT fa)
list(LENGTH fu nfu)
check("\"${fu}\" STREQUAL \"${fa}\" AND nfu GREATER 0" "midi-export writes the same ${nfu} file names in both folders")
set(same ON)
foreach(f IN LISTS fa)
    file(SHA256 "${A}/export/${f}" ha)
    set(hu "")
    if(EXISTS "${U}/export/${f}")
        file(SHA256 "${U}/export/${f}" hu)
    endif()
    if(NOT ha STREQUAL hu)
        set(same OFF)
        message("  differs: ${f}")
    endif()
endforeach()
check("same AND nfu GREATER 0" "the exported files are byte-identical to the ASCII folder's")

# 4. MCP root (AC-2): the printed configuration names the folder with its letters intact.
run(mcp "${MCP}" --print-config mcp-json --root "${U}")
string(FIND "${mcp_out}" "Zażółć 日本語" p)
check("\"${mcp_rc}\" STREQUAL \"0\" AND p GREATER -1" "midigenesis_mcp --root prints the folder intact (exit ${mcp_rc})")

# 5. Visual host (AC-2): a missing library under the folder is "cannot load" (exit 3), not a usage error (exit 2).
if(DEFINED VISUALHOST AND NOT "${VISUALHOST}" STREQUAL "")
    if(WIN32)
        set(lib "${U}/missing-projectm.dll")
    else()
        set(lib "${U}/missing-projectm.so")
    endif()
    run(vh "${VISUALHOST}" probe --projectm "${lib}")
    check("\"${vh_rc}\" STREQUAL \"3\"" "midigenesis_visualhost reads the path and reports the missing library (exit ${vh_rc})")
else()
    message("NOTE midigenesis_visualhost not built here (no Qt): step 5 skipped")
endif()

# 6. Repository checker (AC-3): the same answer for the planted folder as for the ASCII twin, and its --manifest
#    file is written into the folder and records the package folder with its letters intact (JSON escapes them).
run(rcu "${REPO_CHECK}" check-package "${U}/pkg" --manifest "${U}/package-manifest.json")
run(rca "${REPO_CHECK}" check-package "${A}/pkg" --manifest "${A}/package-manifest.json")
set(rc_names OFF)
if(EXISTS "${U}/package-manifest.json")
    file(READ "${U}/package-manifest.json" mj)
    string(FIND "${mj}" [[Za\u017c\u00f3\u0142\u0107 \u65e5\u672c\u8a9e]] p1)
    string(FIND "${mj}" "Zażółć 日本語" p2)
    if(p1 GREATER -1 OR p2 GREATER -1)
        set(rc_names ON)
    endif()
endif()
check("\"${rcu_rc}\" STREQUAL \"${rca_rc}\" AND rc_names" "mg_repo_check check-package answers as for the ASCII folder and its manifest names the folder (exit ${rcu_rc}, ${rca_rc})")

# 7. No run reported the mapping error (SC-002).
check("\"${mapping_errors}\" STREQUAL \"\"" "no run printed \"${kMapping}\"${mapping_errors}")

if(failures GREATER 0)
    message(FATAL_ERROR "cli.unicode_paths: ${failures} of ${checks} checks failed")
endif()
message("cli.unicode_paths: OK (${checks} checks)")
