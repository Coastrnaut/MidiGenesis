# MG-883 (followups1206): helpers of the pinned rerun checks (`cmake -P`). Inputs: WS (midigenesis_ws), REPO, WORK.
foreach(v WS REPO WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "pinned check: -D${v}=... is required")
    endif()
endforeach()
set(PIN --seed 7 --clock 2026-01-01T00:00:00Z)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/seed")
file(COPY_FILE "${REPO}/tests/fixtures/mgl/valid/reference_plan.json" "${WORK}/song.json")
file(WRITE "${WORK}/brief.json" "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"a calm piano piece in D minor at 90 bpm\"}")
execute_process(COMMAND "${WS}" import "${WORK}/song.json" --into "${WORK}/seed/proj" --json
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "import failed (${rc}): ${err}")
endif()

# mg_pin_copy(<name>): a fresh byte copy of the imported project in ${WORK}/<name>/proj.
function(mg_pin_copy name)
    file(REMOVE_RECURSE "${WORK}/${name}")
    file(COPY "${WORK}/seed/" DESTINATION "${WORK}/${name}")
endfunction()

# mg_pin_run(<prefix> <dir> <args...>): `midigenesis_ws studio <args> --json` in ${WORK}/<dir> (relative --project proj);
# sets <prefix>_CODE, <prefix>_OUT, <prefix>_ERRCODE (error code or "").
function(mg_pin_run prefix dir)
    execute_process(COMMAND "${WS}" studio ${ARGN} --json WORKING_DIRECTORY "${WORK}/${dir}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    string(JSON code ERROR_VARIABLE jerr GET "${out}" error code)
    if(jerr)
        set(code "")
    endif()
    set(${prefix}_CODE "${rc}" PARENT_SCOPE)
    set(${prefix}_OUT "${out}" PARENT_SCOPE)
    set(${prefix}_ERRCODE "${code}" PARENT_SCOPE)
endfunction()

# mg_pin_ok(<prefix> <label>): exit 0 and no error code.
function(mg_pin_ok prefix label)
    if(NOT "${${prefix}_CODE}" STREQUAL "0")
        message(FATAL_ERROR "${label}: exit ${${prefix}_CODE} (${${prefix}_ERRCODE})")
    endif()
endfunction()

# mg_pin_strip(<var> <text>): the text with every minted workspace identifier replaced by <id>.
function(mg_pin_strip var text)
    string(REGEX REPLACE "(wsp|brn|rev|ses|tsk|att|cnd|prp|dec|evt|chk|bdg|pat)_[0-9a-f-]+" "<id>" out "${text}")
    set(${var} "${out}" PARENT_SCOPE)
endfunction()
