cmake_minimum_required(VERSION 3.25)
# MG-2322 (extends MG-106) backlog.r8_049.ac02: every answer of `midigenesis reproduce` with its exit code, on a copy of
# the exported cli_bundle fixture and copies changed on purpose (the fixture itself is never changed), and the two levels
# of reproduction named in the CLI documentation. Inputs: -DEXE=<midigenesis> -DBUNDLE=<Composition_cli folder>
# -DWORK=<scratch folder> -DDOCS=<docs/cli/README.md>. Offline: no provider, no network.
foreach(v EXE BUNDLE WORK DOCS)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "reproduce_answers: -D${v}=... is required")
    endif()
endforeach()

set(failures 0)
# The condition is given as separate words, as if() takes them.
function(expect what)
    if(${ARGN})
    else()
        message(STATUS "FAIL ${what}")
        math(EXPR failures "${failures} + 1")
        set(failures "${failures}" PARENT_SCOPE)
    endif()
endfunction()

# A fresh copy of the bundle in WORK/<name>.
function(copy_bundle name)
    file(REMOVE_RECURSE "${WORK}/${name}")
    file(MAKE_DIRECTORY "${WORK}/${name}")
    file(COPY "${BUNDLE}/" DESTINATION "${WORK}/${name}")
endfunction()

# Run reproduce on FILE; sets <prefix>_RC and <prefix>_OUT (stdout and stderr together).
function(run_reproduce prefix file)
    execute_process(COMMAND "${EXE}" reproduce "${file}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 240)
    set(${prefix}_RC "${rc}" PARENT_SCOPE)
    set(${prefix}_OUT "${out}${err}" PARENT_SCOPE)
endfunction()

# Rewrite generation_settings.json of a copy and put its new hash into the copy's manifest.json, so the bundle check
# passes and the answer comes from the reproduction itself.
function(rewrite_settings name json)
    set(dir "${WORK}/${name}")
    file(WRITE "${dir}/generation_settings.json" "${json}")
    file(SHA256 "${dir}/generation_settings.json" hash)
    file(READ "${dir}/manifest.json" list)
    string(JSON list SET "${list}" files generation_settings.json "\"${hash}\"")
    file(WRITE "${dir}/manifest.json" "${list}")
endfunction()

file(MAKE_DIRECTORY "${WORK}")

# 1. identical, exit 0.
copy_bundle(same)
run_reproduce(a "${WORK}/same/generation_settings.json")
expect("identical: exit 0 (got ${a_RC}: ${a_OUT})" a_RC EQUAL 0 AND a_OUT MATCHES "^identical: ")

# 2. not reproduced (the recorded MIDI hash changed, file list updated), exit 5.
copy_bundle(hash)
file(READ "${WORK}/hash/generation_settings.json" settings)
string(JSON settings SET "${settings}" midiSha256 "\"0000000000000000000000000000000000000000000000000000000000000000\"")
rewrite_settings(hash "${settings}")
run_reproduce(b "${WORK}/hash/generation_settings.json")
expect("MIDI differs: exit 5 (got ${b_RC}: ${b_OUT})" b_RC EQUAL 5 AND b_OUT MATCHES "not reproduced: MIDI differs")

# 3. a listed bundle file changed, exit 4, nothing re-composed.
copy_bundle(changed)
file(READ "${WORK}/changed/manifest.json" list)
string(JSON first MEMBER "${list}" files 0)
file(APPEND "${WORK}/changed/${first}" " ")
run_reproduce(c "${WORK}/changed/generation_settings.json")
expect("bundle changed: exit 4 (got ${c_RC}: ${c_OUT})" c_RC EQUAL 4 AND c_OUT MATCHES "[[]bundle[.]changed[]]")
expect("bundle changed: nothing re-composed" NOT c_OUT MATCHES "identical" AND NOT c_OUT MATCHES "not reproduced")

# 4. an llm: engine, exit 5 (nondeterministic).
copy_bundle(llm)
file(READ "${WORK}/llm/generation_settings.json" settings)
string(JSON track MEMBER "${settings}" engines 0)
string(JSON settings SET "${settings}" engines "${track}" "\"llm:planted-model\"")
rewrite_settings(llm "${settings}")
run_reproduce(d "${WORK}/llm/generation_settings.json")
expect("llm engine: exit 5 nondeterministic (got ${d_RC}: ${d_OUT})" d_RC EQUAL 5 AND d_OUT MATCHES "nondeterministic")

# MG-5329: an engine this program does not have, as the export writes it, is named; exit 5 and no word about AI.
copy_bundle(engine)
file(READ "${WORK}/engine/generation_settings.json" settings)
string(JSON track MEMBER "${settings}" engines 0)
string(JSON settings SET "${settings}" engines "${track}" "\"planted_engine\"")
string(JSON settings SET "${settings}" missingAssets "[\"planted_engine\"]")
string(JSON settings SET "${settings}" deterministic false)
rewrite_settings(engine "${settings}")
run_reproduce(f "${WORK}/engine/generation_settings.json")
expect("missing engine: exit 5 and its name (got ${f_RC}: ${f_OUT})" f_RC EQUAL 5 AND f_OUT MATCHES
       "not reproduced: engine missing: 'planted_engine' is not in this program's engine list")
expect("missing engine: no word about AI" NOT f_OUT MATCHES "nondeterministic")

# MG-5329: no stored request, exit 5.
copy_bundle(request)
file(READ "${WORK}/request/generation_settings.json" settings)
string(JSON settings REMOVE "${settings}" request)
string(JSON settings SET "${settings}" deterministic false)
rewrite_settings(request "${settings}")
run_reproduce(g "${WORK}/request/generation_settings.json")
expect("no request: exit 5 (got ${g_RC}: ${g_OUT})" g_RC EQUAL 5 AND g_OUT MATCHES "not reproduced: no compose request recorded")

# 5. a path that does not exist, exit 3.
run_reproduce(e "${WORK}/no-such-bundle/generation_settings.json")
expect("missing path: exit 3 (got ${e_RC})" e_RC EQUAL 3)

# The CLI documentation names the song level and the binary level.
file(READ "${DOCS}" docs)
string(FIND "${docs}" "cmake/repro_manifest.cmake" at_manifest)
string(FIND "${docs}" "song level" at_song)
string(FIND "${docs}" "binary level" at_binary)
expect("docs name the song level, the binary level and cmake/repro_manifest.cmake"
       NOT at_manifest EQUAL -1 AND NOT at_song EQUAL -1 AND NOT at_binary EQUAL -1)

if(failures GREATER 0)
    message(FATAL_ERROR "reproduce_answers: ${failures} failure(s)")
endif()
message(STATUS "reproduce answers asserted: 7 of 7")
message("reproduce_answers: OK")
