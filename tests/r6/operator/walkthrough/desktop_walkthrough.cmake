# MG-814 (R6-197) docs.r6_operator_desktop_walkthrough: every `### Step N - <title>` of the desktop-app walkthrough
# (docs/lab/engineering/rounds/round6/operator/desktop-app.md) has a `- Desktop app:` and a `- Terminal:` form; every
# command line of its fenced sh blocks is `cd <path>`, `claude`, a wrapper verb with options the wrapper accepts, a
# runner call or (with midigenesis_ws built) a catalogued studio command that passes the wrapper's request checks; every
# `/r6-<name>` call names a skill in .claude/skills/; the four reading sections exist. Planted copies: an unknown verb,
# an unknown skill and a step without a terminal form are reported. `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS -DDOC].
include("${CMAKE_CURRENT_LIST_DIR}/walkthrough_common.cmake")
set(cat "-")
if(WS AND EXISTS "${WS}")
    execute_process(COMMAND "${WS}" studio --help --json RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 300)
    string(JSON result ERROR_VARIABLE jerr GET "${out}" result)
    if(NOT code EQUAL 0 OR jerr)
        message(FATAL_ERROR "studio --help --json exited ${code}: ${err}")
    endif()
    set(cat "${WORK}/catalog.json")
    file(WRITE "${cat}" "${result}")
else()
    message(STATUS "skip: midigenesis_ws not built (studio lines not checked)")
endif()
mg_wt_clean(desktop "${cat}")
mg_wt_plant(verb "op status --session" "op statuz --session" desktop verb)
mg_wt_plant(skill "`/r6-plan-experiment <entry>`" "`/r6-plan-experimnt <entry>`" desktop skill)
mg_wt_plant(terminal "- Terminal: run the freeze command." "" desktop no_terminal)
mg_op_report(r6_operator_desktop_walkthrough "${MG_WT_SUMMARY}; 3/3 planted defects reported")
