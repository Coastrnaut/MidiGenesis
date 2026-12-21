# MG-752: helpers of the experiment scaffold, freeze and lint checks (`cmake -P`). Inputs: PYTHON, REPO, WORK.
# Every experiment is made in the scratch root ${WORK}/root (never in the repository's docs/lab/experiments).
include("${CMAKE_CURRENT_LIST_DIR}/../client/client_common.cmake")
set(R "${WORK}/root")
file(MAKE_DIRECTORY "${R}/docs/lab/engineering/rounds/round6/results")
# MG-3810: a prereg run passes the sealed guard, which fails closed without the dated list
file(COPY_FILE "${REPO}/docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json"
     "${R}/docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json")

# mg_sc_op(<prefix> <verb> <name>): `studio.py op <verb> <name> --root ${R}`.
function(mg_sc_op prefix verb name)
    mg_op(${prefix} ${verb} ${name} --root "${R}" ${ARGN})
    set(${prefix}_CODE "${${prefix}_CODE}" PARENT_SCOPE)
    set(${prefix}_OUT "${${prefix}_OUT}" PARENT_SCOPE)
    set(${prefix}_ERR "${${prefix}_ERR}" PARENT_SCOPE)
endfunction()

# mg_sc_fill(<name> [cost class]): fills every field of the draft prereg.md (cost class offline unless given).
function(mg_sc_fill name)
    set(cost offline)
    if(ARGC GREATER 1)
        set(cost "${ARGV1}")
    endif()
    set(f "${R}/docs/lab/experiments/${name}/prereg.md")
    file(STRINGS "${f}" lines)
    set(text "")
    foreach(line IN LISTS lines)
        if(line MATCHES "^- [*][*]Cost class[*][*]:")
            set(line "- **Cost class**: ${cost}")
        elseif(line MATCHES "^- [*][*].*[*][*]: *$")
            string(APPEND line " planted value")
        endif()
        string(APPEND text "${line}\n")
    endforeach()
    file(WRITE "${f}" "${text}")
endfunction()

# mg_sc_fixture(<name> <relative path under R>): copies the song main-01 there and lists it with its sha256.
function(mg_sc_fixture name rel)
    get_filename_component(dir "${R}/${rel}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}")
    file(COPY_FILE "${MG_CL_SONGS}/main-01.mgl" "${R}/${rel}")
    file(SHA256 "${R}/${rel}" h)
    file(WRITE "${R}/docs/lab/experiments/${name}/fixtures.json"
         "{\"fixtures\": [{\"path\": \"${rel}\", \"sha256\": \"${h}\"}]}\n")
endfunction()

# mg_sc_refused(<prefix> <code> <label>): exit 7 with error code <code>.
function(mg_sc_refused prefix code label)
    string(JSON got ERROR_VARIABLE jerr GET "${${prefix}_OUT}" error code)
    if(NOT "${${prefix}_CODE}" STREQUAL "7" OR NOT "${got}" STREQUAL "${code}")
        mg_op_fail("${label}: exit ${${prefix}_CODE} code '${got}', expected 7 ${code}")
    endif()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_sc_runner(<prefix> <name> [args...]): run_experiment.py --entry for the experiment (MG_EXPERIMENTS set).
function(mg_sc_runner prefix name)
    execute_process(COMMAND ${CMAKE_COMMAND} -E env "MG_EXPERIMENTS=${MG_CL_LIB}" QT_QPA_PLATFORM=offscreen
                            "${PYTHON}" -I "${MG_CL_LIB}/run_experiment.py" --entry
                            "docs/lab/experiments/${name}/prereg.md" --root "${R}" ${ARGN}
                    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 900)
    set(${prefix}_CODE "${code}" PARENT_SCOPE)
    set(${prefix}_ERR "${err}" PARENT_SCOPE)
endfunction()
