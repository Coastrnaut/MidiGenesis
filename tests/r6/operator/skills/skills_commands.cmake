# MG-810 (R6-187) governance.r6_operator_skills_commands: every command line of a fenced sh block in
# .claude/skills/r6-*/**.md is an operator verb (`<evidence>/mg_evidence op <verb>`, MG-961) with options the
# operator accepts, a runner call (`<evidence>/mg_evidence run`), or (with midigenesis_ws built) a catalogued studio command that passes the wrapper's
# request checks; every entry id named there is in evidence_registry.json and frozen.json. Placeholders <bin>,
# <session>, <entry>, <fresh>, <song>, <name>, <evidence> take sample values. Planted copies: an unknown verb, an
# unknown option, an unregistered entry and (MG-961) a leftover line in the old Python form are reported. `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS].
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/skills_common.cmake")
set(cat "-")
if(MG_SK_HAVE_WS)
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
mg_sk_clean(commands "${cat}")
set(fam "r6-run-experiment/families")
mg_sk_plant(verb d)
mg_sk_edit("${d}/r6-plan-experiment/SKILL.md" "op status --session" "op statuz --session")
mg_sk_expect(commands "${d}" verb "op statuz")
mg_sk_plant(option d)
mg_sk_edit("${d}/r6-replay-verify/SKILL.md" "--chain --schema" "--chain --schema --force")
mg_sk_expect(commands "${d}" option "op verify --force")
mg_sk_plant(entry d)
mg_sk_edit("${d}/${fam}/tool-safety.md" "| E60 |" "| E99 |")
mg_sk_expect(commands "${d}" entry "unregistered E99")
mg_sk_plant(oldform d)
mg_sk_edit("${d}/r6-replay-verify/SKILL.md" "<evidence>/mg_evidence op replay" "python -I scripts/experiments/studio.py op replay")
mg_sk_expect(commands "${d}" old_form "leftover studio.py op line")
set(planted 4)
if(MG_SK_HAVE_WS)
    mg_sk_plant(studio d)
    file(APPEND "${d}/r6-plan-experiment/SKILL.md"
         "
```sh
<evidence>/mg_evidence op studio info --no-such-param 1 --session <session>
```
")
    mg_sk_run(p commands "${d}" "${cat}")
    if(NOT option IN_LIST p_RULES OR NOT p_SUMMARY MATCHES "[(]1 studio[)]")
        mg_op_fail("planted studio line with an unknown parameter not reported (${p_RULES}; ${p_SUMMARY})")
    endif()
    set(planted 5)
endif()
mg_op_report(r6_operator_skills_commands "${MG_SK_SUMMARY}; ${planted}/${planted} planted defects reported")
