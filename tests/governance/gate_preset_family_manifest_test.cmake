# governance.gate_preset_family_manifest (MG-1202, FR-001..FR-004): the gate manifest names a non-default preset family,
# a host-default manifest keeps its keys, a resume with another family is refused, a passing run writes
# pins-digest.txt, and the Ninja family keeps install and cpack on the VS family.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P preset_family_manifest_test.cmake
#
# Runs copies of cmake/gate.cmake in private git repositories with the pass-probe and fail-probe steps only (no build,
# no job runner, no token folder: the machine's gate.lock is never taken). Never touches the real evidence folder.
cmake_minimum_required(VERSION 3.25)
set(ENV{MG_GATE_PRUNE_TEMP} 0)
set(failures 0)
set(checks 0)
find_program(GIT git REQUIRED)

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

function(git_in dir)
    execute_process(COMMAND "${GIT}" -c user.name=fixture -c user.email=fixture@invalid -c core.autocrlf=false ${ARGN}
                    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "git ${ARGN} failed: ${err}")
    endif()
endfunction()

# The pins digest hash: sha256 of the text with CRLF read as LF (cmake/gate.cmake _gate_pins_digest).
function(norm_sha out path)
    file(READ "${path}" c)
    string(REPLACE "\r\n" "\n" c "${c}")
    string(SHA256 h "${c}")
    set(${out} "${h}" PARENT_SCOPE)
endfunction()

# make_repo(<dir> <with pins: ON|OFF>)
function(make_repo R pins)
    file(MAKE_DIRECTORY "${R}/cmake")
    file(COPY "${ROOT}/cmake/gate.cmake" "${ROOT}/cmake/msvc_flags_guard.cmake" "${ROOT}/cmake/host_platform.cmake"
         DESTINATION "${R}/cmake")
    file(WRITE "${R}/.gitignore" ".claude/\n.autonomy/\nbuild/\n")
    if(pins)
        file(MAKE_DIRECTORY "${R}/tests/fixtures" "${R}/include")
        file(WRITE "${R}/tests/b.txt" "bee\n")
        file(WRITE "${R}/include/a.h" "// a\n")
        # Planted pins manifest: three files, one of them absent (listed as MISSING); keys as the real manifest writes them.
        file(WRITE "${R}/tests/fixtures/pins-manifest.json" [=[{
  "schema": "mg.pins.manifest/1",
  "rules": [],
  "files": [
    {
      "path": "tests/b.txt",
      "class": "determinism",
      "count": 1
    },
    {
      "path": "include/a.h",
      "class": "behaviour",
      "count": 1,
      "property_check": {
        "test": "demo.ok",
        "what": "planted"
      }
    },
    {
      "path": "tests/gone.txt",
      "class": "input",
      "count": 1
    }
  ]
}
]=])
    endif()
    git_in("${R}" init -q -b main)
    git_in("${R}" add -A)
    git_in("${R}" commit -q -m c1)
endfunction()

# gate(<repo> <run id> <out var> [extra -D args...]) -> "<rc>|<output>"
function(gate R run_id out)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=run -DGATE_FEATURE=MG-1202 "-DGATE_RUN_ID=${run_id}"
                            -DGATE_JOB_RUNNER=OFF -DGATE_TOKEN_DIR=OFF ${ARGN} -P "${R}/cmake/gate.cmake"
                    WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${out} "${rc}|${o}${e}" PARENT_SCOPE)
endfunction()

# Top-level keys of a manifest in file order (string(JSON) would sort them).
function(top_keys path out)
    # Matched on the whole text: a line list would merge the lines after an unbalanced "[" into one element.
    file(READ "${path}" text)
    string(REGEX MATCHALL "\n  \"[a-z_]+\":" found "${text}")
    set(keys "")
    foreach(l IN LISTS found)
        string(REGEX REPLACE "^\n  \"([a-z_]+)\":$" "\\1" k "${l}")
        list(APPEND keys "${k}")
    endforeach()
    set(${out} "${keys}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
set(A "${WORK}/plain")
set(B "${WORK}/pins")
make_repo("${A}" OFF)
make_repo("${B}" ON)

# The host default family, as the gate itself resolves it (configure step of the dry command listing).
execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=commands -DGATE_STEPS=configure -P "${A}/cmake/gate.cmake"
                WORKING_DIRECTORY "${A}" OUTPUT_VARIABLE o ERROR_VARIABLE e)
string(REGEX MATCH "configure: cmake --preset ([A-Za-z0-9_-]+)" _m "${o}${e}")
set(HOST "${CMAKE_MATCH_1}")
check("NOT HOST STREQUAL \"\"" "host default family resolved ('${HOST}')")

# 1. Host default family: no preset_family key, the key order of before.
set(EVA "${A}/.autonomy/evidence/MG-1202")
gate("${A}" d1 o -DGATE_STEPS=pass-probe)
check("o MATCHES \"^0[|]\"" "default-family run passes")
top_keys("${EVA}/d1/manifest.json" k1)
string(REPLACE ";" "," k1 "${k1}")
check("k1 STREQUAL \"feature,run_id,source_revision,worktree_dirty,kind,environment,requested_steps,steps,build\""
      "default-family manifest keeps its keys and order (${k1})")
# Naming the host default explicitly is the same run: still no key.
gate("${A}" d2 o -DGATE_STEPS=pass-probe "-DGATE_PRESET_FAMILY=${HOST}")
file(READ "${EVA}/d2/manifest.json" m2)
check("NOT m2 MATCHES \"preset_family\"" "explicit host-default family writes no preset_family key")
check("NOT EXISTS \"${EVA}/d1/pins-digest.txt\"" "no pins manifest in the checkout: no pins-digest.txt")

# 2. A non-default family is named right after kind.
gate("${A}" n1 o -DGATE_STEPS=pass-probe -DGATE_PRESET_FAMILY=mgfix)
check("o MATCHES \"^0[|]\"" "non-default-family run passes")
top_keys("${EVA}/n1/manifest.json" k3)
string(REPLACE ";" "," k3 "${k3}")
check("k3 STREQUAL \"feature,run_id,source_revision,worktree_dirty,kind,preset_family,environment,requested_steps,steps,build\""
      "preset_family follows kind (${k3})")
file(READ "${EVA}/n1/manifest.json" m3)
string(JSON fam3 ERROR_VARIABLE e3 GET "${m3}" preset_family)
check("fam3 STREQUAL \"mgfix\"" "manifest names the family mgfix ('${fam3}')")

# 3. Resume with another family is refused before any step; with the same family it resumes.
gate("${A}" x1 o "-DGATE_STEPS=pass-probe,fail-probe" -DGATE_PRESET_FAMILY=mgfix)
check("NOT o MATCHES \"^0[|]\"" "planted failing run fails (to be resumed)")
gate("${A}" x1 o -DGATE_RESUME=x1)
string(REGEX REPLACE "[ \t\r\n]+" " " o "${o}")
check("NOT o MATCHES \"^0[|]\" AND o MATCHES \"recorded with preset family 'mgfix', resumed with '${HOST}'\""
      "resume on the host default of an mgfix run is refused naming both families")
check("NOT o MATCHES \"fail-probe exit\"" "the refused resume ran no step")
gate("${A}" d3 o "-DGATE_STEPS=pass-probe,fail-probe")
gate("${A}" d3 o -DGATE_RESUME=d3 -DGATE_PRESET_FAMILY=mgfix)
string(REGEX REPLACE "[ \t\r\n]+" " " o "${o}")
check("o MATCHES \"recorded with preset family '${HOST}', resumed with 'mgfix'\""
      "resume with mgfix of a host-default run (no key) is refused")
gate("${A}" x1 o -DGATE_RESUME=x1 -DGATE_PRESET_FAMILY=mgfix)
check("NOT o MATCHES \"recorded with preset family\"" "resume with the recorded family is not refused for the family")

# 4. pins-digest.txt after a passing run: sorted by path, two spaces, MISSING for the absent file.
set(EVB "${B}/.autonomy/evidence/MG-1202")
gate("${B}" p1 o -DGATE_STEPS=pass-probe)
check("o MATCHES \"^0[|]\"" "run in a checkout with a pins manifest passes")
check("EXISTS \"${EVB}/p1/pins-digest.txt\"" "pins-digest.txt written")
if(EXISTS "${EVB}/p1/pins-digest.txt")
    file(READ "${EVB}/p1/pins-digest.txt" dig)
    norm_sha(ha "${B}/include/a.h")
    norm_sha(hb "${B}/tests/b.txt")
    check("dig STREQUAL \"${ha}  include/a.h\n${hb}  tests/b.txt\nMISSING  tests/gone.txt\n\""
          "digest lines sorted by path, two spaces, MISSING for the absent file")
endif()
# A failing run writes no digest (only all-passed runs are compared).
gate("${B}" p2 o "-DGATE_STEPS=pass-probe,fail-probe")
check("NOT EXISTS \"${EVB}/p2/pins-digest.txt\"" "a failed run writes no pins-digest.txt")

# 5. The Ninja family keeps install and cpack on the VS family (C38, FR-003).
execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=commands -DGATE_PRESET_FAMILY=windows-msvc-ninja
                        -DGATE_STEPS=install,cpack -P "${A}/cmake/gate.cmake"
                WORKING_DIRECTORY "${A}" OUTPUT_VARIABLE o ERROR_VARIABLE e)
set(o "${o}${e}")
check("o MATCHES \"install: cmake --build --preset windows-msvc-install\"" "install stays on windows-msvc")
check("o MATCHES \"cpack: cpack --config build/windows-msvc/CPackConfig.cmake\"" "cpack stays on windows-msvc")
check("NOT o MATCHES \"ninja\"" "no Ninja preset in install or cpack")

if(failures GREATER 0)
    message(FATAL_ERROR "gate_preset_family_manifest: ${failures} of ${checks} checks failed")
endif()
message("gate_preset_family_manifest: OK (${checks} checks)")
