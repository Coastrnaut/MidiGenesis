# ledger_cpp.report_pages (MG-126): the two pages that say which test and evidence belong to a feature and what waits for the
# owner, on a ledger of three planted records: each page says what the ledger says, `--check` accepts the page just written
# and refuses it after one changed word, after a change of the ledger and when it is missing. The comparison with the older
# program on the real ledger (reports_diff.cmake) takes half a minute and stays out of the gate. The planted repository and the
# copies are under the build tree; the real repository is neither read nor written.
#   -DMG_LEDGER=<exe> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER SCRATCH)
    if("${${_v}}" STREQUAL "")
        message(FATAL_ERROR "report_pages.cmake: -D${_v}= is required")
    endif()
endforeach()

# ---------------------------------------------------------------- the planted repository
set(REPO "${SCRATCH}-repo")
file(REMOVE_RECURSE "${REPO}")
file(WRITE "${REPO}/tests/CMakeLists.txt"
    "add_test(NAME planted.song COMMAND x -P \"\${CMAKE_CURRENT_SOURCE_DIR}/planted_song.cmake\")\n")
file(WRITE "${REPO}/specs/001-planted/spec.md" "# planted\n")
file(WRITE "${REPO}/docs/kept.md" "kept\n")
set(_rest "\"predecessors\": [], \"scope\": \"s\", \"acceptance\": \"a\"")
file(WRITE "${REPO}/.autonomy/ledger.json" "{\"current\": \"MG-201\", \"features\": [
{\"id\": \"MG-001\", \"name\": \"Song check\", \"state\": \"pass\", \"spec_path\": \"specs/001-planted\", ${_rest},
 \"checks\": [{\"tests\": \"planted.song\"}], \"evidence\": [\"docs/kept.md\", \"docs/gone.md\"], \"notes\": []},
{\"id\": \"MG-002\", \"name\": \"Sound check\", \"state\": \"blocked\", \"blocker\": \"needs a person\", \"spec_path\": null, ${_rest},
 \"checks\": [], \"evidence\": [], \"notes\": []},
{\"id\": \"MG-201\", \"name\": \"Real song\", \"state\": \"pending\", \"spec_path\": null, ${_rest},
 \"real_validation\": {\"state\": \"pending\", \"scope\": \"real model\", \"note\": \"not run yet\"},
 \"checks\": [], \"evidence\": [], \"notes\": [\"owner chose the short form\"]}]}\n")

set(DRIVER report_pages.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")
set(L "${SCRATCH}/ledger.json")
_lg_copy_live("${L}")
file(READ "${L}" _ledger_text)

# _page_cases(name refusal write-arguments...): the page is written, says the texts of _says, and --check tells a changed page
macro(_page_cases name refusal)
    set(PAGE "${SCRATCH}/${name}.md")
    _lg_run("${L}" -- ${name} --check --out "${PAGE}")
    _lg_check("${name}: a missing page is refused" "rc EQUAL 1")
    _lg_run("${L}" -- ${name} ${ARGN} --out "${PAGE}")
    _lg_check("${name}: the page is written" "rc EQUAL 0")
    set(_page "")
    if(EXISTS "${PAGE}")
        file(READ "${PAGE}" _page)
    endif()
    set(out "${_page}")
    foreach(_text IN LISTS _says)
        _lg_has("${name}: the page says ${_text}" "${_text}")
    endforeach()
    _lg_run("${L}" -- ${name} --check --out "${PAGE}")
    _lg_check("${name}: the page just written is accepted" "rc EQUAL 0")

    string(REPLACE "Sound check" "Sound cheek" _changed "${_page}")
    _lg_check("${name}: one word of the page is changed (premise)" "NOT _changed STREQUAL _page")
    file(WRITE "${PAGE}" "${_changed}")
    _lg_run("${L}" -- ${name} --check --out "${PAGE}")
    _lg_check("${name}: a page with one changed word is refused" "rc EQUAL 1")
    _lg_has("${name}: the refusal says what to run" "${refusal}")

    _lg_run("${L}" -- ${name} ${ARGN} --out "${PAGE}")
    string(REPLACE "needs a person" "needs a second person" _other "${_ledger_text}")
    file(WRITE "${L}" "${_other}")
    _lg_run("${L}" -- ${name} --check --out "${PAGE}")
    _lg_check("${name}: a page older than the ledger is refused" "rc EQUAL 1")
    file(WRITE "${L}" "${_ledger_text}")
    _lg_run("${L}" -- ${name} --check --out "${PAGE}")
    _lg_check("${name}: the page is right again for its own ledger" "rc EQUAL 0")
endmacro()

set(_says "| MG-001 | [Song check](" "`planted.song` ([planted_song.cmake](" "`docs/gone.md` (missing)" "docs/kept.md)"
    "**blocked**: needs a person" "**pending**: real model - not run yet")
_page_cases(evidence "is out of date; run mg_ledger evidence")

set(_says "| MG-002 | Sound check | needs a person |" "| MG-201 | real model | pending | not run yet |"
    "- MG-201 (Real song): note: owner chose the short form"
    "Totals: 1 blocked feature(s), 1 real-validation sub-gate(s) awaiting the owner, 1 recorded decision(s).")
_page_cases(owner-review "run mg_ledger owner-review --write" --write)
_lg_finish()
