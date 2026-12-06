# Shared setup of cases 13 and 17 (not a case): `extend --round 6` builds its records from the active plan and the
# Round 6 id map and checks them against the provenance manifest, which later commits may edit (the 2026-12-05 history
# rewrite re-pointed commit ids in plan entries). With -DLEDGER_REV the case reads the plan and the id map as of that
# commit (MG_PLAN_PATH, MG_ID_MAP_PATH) and gets the manifest of that commit as MG870_PINNED_MANIFEST (a case passes it
# with --manifest), so the fixture stays pinned. Without it the working tree's files are used.
if(DEFINED LEDGER_REV AND NOT LEDGER_REV STREQUAL "")
    foreach(_p "docs/lab/engineering/autocreator.md|MG_PLAN_PATH|plan.md"
               "docs/lab/engineering/rounds/round6/id-map.json|MG_ID_MAP_PATH|id-map.json"
               "docs/lab/engineering/rounds/round6/ledger-append.json|-|ledger-append.json")
        string(REPLACE "|" ";" _p "${_p}")
        list(GET _p 0 _src)
        list(GET _p 1 _var)
        list(GET _p 2 _dst)
        execute_process(COMMAND git -C "${REPO}" show "${LEDGER_REV}:${_src}" OUTPUT_FILE "${CASE_DIR}/pinned-${_dst}"
            RESULT_VARIABLE _rc TIMEOUT 120)
        if(NOT _rc EQUAL 0)
            message(FATAL_ERROR "_pinned_plan.cmake: ${_src} at ${LEDGER_REV} is not readable")
        endif()
        if(NOT _var STREQUAL "-")
            list(APPEND CASE_ENV "${_var}=${CASE_DIR}/pinned-${_dst}")
        endif()
    endforeach()
    set(MG870_PINNED_MANIFEST --manifest "${CASE_DIR}/pinned-ledger-append.json")
else()
    set(MG870_PINNED_MANIFEST "")
endif()
