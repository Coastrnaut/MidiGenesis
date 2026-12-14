# governance.ledger_archived_rows (phase 2 wave 0, owner decision 97, "### 5. Live ledger"): archived ledger rows on a
# disposable repository under SCRATCH. A small ledger (MG-137..MG-142: three passes, a pending row whose predecessor is
# archived, a blocked row, a protected pass) is committed, `mg_ledger compact --parent` turns the verified passes into
# stubs and prints the before/after comparison, the archived features' spec folders are deleted, and validate, backlog,
# the generated views, premerge and lint still accept the ledger. Planted stubs (state, revision, name, unknown id,
# pending at the parent, reused id, extra field, missing or unknown pointer, unknown kind) are refused, restore and a
# reopen bring the full row back, and bind/record/set/wording refuse an archived row. The repository ledger is never
# read or written. CMake only (portable rule).
#   -DMG_LEDGER=<mg_ledger> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
set(DRIVER archive.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/../spec_history/common.cmake")
set(_unset --unset=MG_LEDGER_PATH --unset=MG_PLAN_PATH --unset=MG_ID_MAP_PATH --unset=MG_LEDGER_NOW
    --unset=MG_LEDGER_FROZEN_REV --unset=MG_LEDGER_EXPECT_SHA256 --unset=MG_LEDGER_TEST_RACE_FROM
    --unset=MG_PLAN_TEST_RACE_FROM --unset=MG_LEDGER_TEST_FAULT)

# _ar_run(repo [ledger|-] args...): mg_ledger --root repo args... (MG_LEDGER_PATH=ledger unless "-"); sets rc and out
function(_ar_run repo ledger)
    set(env "MG_LEDGER_GIT_CACHE=0")
    if(NOT ledger STREQUAL "-")
        list(APPEND env "MG_LEDGER_PATH=${ledger}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${_unset} ${env} "${MG_LEDGER}" --root "${repo}" ${ARGN}
        WORKING_DIRECTORY "${repo}" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
    string(REPLACE "\r\n" "\n" o "${o}${e}")
    set(rc "${r}" PARENT_SCOPE)
    set(out "${o}" PARENT_SCOPE)
endfunction()
# _ar_count(text needle out): occurrences of needle in text
function(_ar_count text needle outv)
    string(LENGTH "${needle}" nl)
    set(n 0)
    string(FIND "${text}" "${needle}" p)
    while(NOT p EQUAL -1)
        math(EXPR n "${n} + 1")
        math(EXPR p "${p} + ${nl}")
        string(SUBSTRING "${text}" ${p} -1 text)
        string(FIND "${text}" "${needle}" p)
    endwhile()
    set(${outv} ${n} PARENT_SCOPE)
endfunction()
# _ar_index(json id out): index of the feature with that id
function(_ar_index json id outv)
    string(JSON n LENGTH "${json}" features)
    math(EXPR last "${n} - 1")
    set(found -1)
    foreach(i RANGE 0 ${last})
        string(JSON fid GET "${json}" features ${i} id)
        if(fid STREQUAL id)
            set(found ${i})
        endif()
    endforeach()
    set(${outv} ${found} PARENT_SCOPE)
endfunction()
# _ar_plant(name json): writes a planted ledger beside a test-copy marker; sets PL to its path
function(_ar_plant name json)
    set(d "${SCRATCH}/planted/${name}")
    file(MAKE_DIRECTORY "${d}")
    file(WRITE "${d}/mg_ledger_test_copy" "")
    file(WRITE "${d}/ledger.json" "${json}\n")
    set(PL "${d}/ledger.json" PARENT_SCOPE)
endfunction()

# --- the disposable repository -------------------------------------------------------------------------------------
set(R "${SCRATCH}/repo")
set(EM "—")  # the plan heading separator (U+2014)
set(PLAN "# Fixture plan\n\n### Phase ${EM} Fixture\n\n")
foreach(e "137;Alpha;none;alpha" "138;Beta;MG-137;beta" "139;Gamma;MG-138;gamma" "140;Delta;MG-139;delta"
        "141;Epsilon;MG-140;epsilon" "142;Zeta;MG-137;zeta")
    list(GET e 0 n)
    list(GET e 1 nm)
    list(GET e 2 dep)
    list(GET e 3 slug)
    string(APPEND PLAN "#### MG-${n} ${EM} ${nm}\n\n**Dependency:** ${dep}. **Spec slug:** ${slug}. **Scope:** fixture scope. **Acceptance:** fixture acceptance.\n\n")
endforeach()
_sh_init("${R}" LEDGER "{\"features\": []}\n")
_sh_commit("${R}" "plan and spec folders"
    docs/lab/engineering/rounds/archive/autocreator-round1.md "# round 1 (fixture)\n"
    docs/lab/engineering/rounds/archive/autocreator-round2.md "# round 2 (fixture)\n"
    docs/lab/engineering/autocreator.md "${PLAN}"
    docs/lab/engineering/backlog/start-labels.tsv "id\tlabel\treason\n"
    tests/CMakeLists.txt "# fixture (read by the evidence view)\n")
set(_folders)
foreach(e "137;alpha" "138;beta" "139;gamma" "140;delta" "141;epsilon" "142;zeta")
    list(GET e 0 n)
    list(GET e 1 slug)
    set(f "specs/${n}-mg-${n}-${slug}")
    list(APPEND _folders "${f}/spec.md" "# spec ${n}\n" "${f}/plan.md" "# plan ${n}\n" "${f}/tasks.md" "- [X] T001\n"
        "${f}/checklists/requirements.md" "- [x] CHK001\n")
endforeach()
_sh_commit("${R}" "spec folders" ${_folders})
set(GATED "${head}")

set(_pass_tail [=["state": "pass", "source_revision": "@REV@", "real_validation": {"state": "not_applicable"},
      "checks": [{"name": "test-release", "command": "ctest", "exit_code": 0, "log": ".autonomy/evidence/run-@N@/test.log",
        "log_sha256": "00", "kind": "native-windows", "run_id": "run-@N@", "tests": null}],
      "evidence": [".autonomy/evidence/run-@N@/manifest.json"], "notes": ["recorded @N@"], "attempts": 1]=])
set(L [=[{
  "schema": "fixture", "current": "MG-140",
  "features": [
    {"id": "MG-137", "name": "Alpha", "predecessors": [], "spec_path": "specs/137-mg-137-alpha", @P137@},
    {"id": "MG-138", "name": "Beta", "predecessors": ["MG-137"], "spec_path": "specs/138-mg-138-beta", @P138@},
    {"id": "MG-139", "name": "Gamma", "predecessors": ["MG-138"], "spec_path": "specs/139-mg-139-gamma", @P139@},
    {"id": "MG-140", "name": "Delta", "predecessors": ["MG-139"], "spec_path": "specs/140-mg-140-delta", "state": "pending",
      "real_validation": {"state": "not_applicable"}, "checks": [], "evidence": []},
    {"id": "MG-141", "name": "Epsilon", "predecessors": ["MG-140"], "spec_path": "specs/141-mg-141-epsilon",
      "state": "blocked", "blocker": "fixture blocker", "real_validation": {"state": "not_applicable"}, "checks": [], "evidence": []},
    {"id": "MG-142", "name": "Zeta", "predecessors": ["MG-137"], "spec_path": "specs/142-mg-142-zeta", @P142@}
  ]
}
]=])
foreach(n 137 138 139 142)
    string(REPLACE "@N@" "${n}" t "${_pass_tail}")
    string(REPLACE "@P${n}@" "${t}" L "${L}")
endforeach()
string(REPLACE "@REV@" "${GATED}" L "${L}")
file(WRITE "${R}/.autonomy/ledger.json" "${L}")
_sh_commit("${R}" "full ledger")
set(PARENT "${head}")
set(LED "${R}/.autonomy/ledger.json")

_ar_run("${R}" - validate)
set(_base_violation "plan IDs must be unique and contiguous from MG-001")  # the fixture plan has six entries
_sh_check("fixture: validate exit 1 with only the small-plan violation" rc EQUAL 1)
_sh_has("fixture: one violation" "1 violation(s)")
_sh_has("fixture: the violation is the small plan" "${_base_violation}")

# --- compact: refusals of the arguments ------------------------------------------------------------------------------
_ar_run("${R}" - compact --dry-run)
_sh_check("compact without --parent: usage exit 2" rc EQUAL 2)
_ar_run("${R}" - compact --parent 0000000000000000000000000000000000000000 --dry-run)
_sh_check("compact with an unknown parent: exit 2" rc EQUAL 2)
_sh_has("compact with an unknown parent: named" "does not resolve to a commit")
_ar_run("${R}" - compact --parent "${PARENT}" --path ../x.json --dry-run)
_sh_check("compact with a path outside the repository: exit 2" rc EQUAL 2)

# --- compact dry run: the before/after comparison --------------------------------------------------------------------
file(SHA256 "${LED}" _sha_before)
_ar_run("${R}" - compact --parent "${PARENT}" --keep MG-142 --dry-run)
message(STATUS "compact dry run:\n${out}")
_sh_check("dry run: exit 0" rc EQUAL 0)
_sh_has("dry run: three rows to archive, one protected"
    "compact: 3 pass rows to archive, 0 already archived, 1 protected pass rows kept full, 0 pass rows kept full")
_sh_has("dry run: same ids and order" "compare: same ids and order: yes (6)")
_sh_has("dry run: same open predecessor sets and blocked states"
    "compare: same open predecessor sets and blocked states: yes (2 open rows)")
_sh_has("dry run: same later-id ordering" "compare: same later-id ordering of the remaining rows: yes")
_sh_has("dry run: evidence lookup" "compare: evidence lookup through archived_from: 3/3")
_sh_has("dry run: no new violation" "compare: validator violations before 1, after 1, new 0")
_sh_has("dry run: nothing written" "compact: dry run OK; nothing written")
file(SHA256 "${LED}" _sha_after)
_sh_check("dry run: ledger bytes unchanged" _sha_before STREQUAL _sha_after)

# --- compact: write the stubs ---------------------------------------------------------------------------------------
_ar_run("${R}" - compact --parent "${PARENT}" --keep MG-142)
_sh_check("compact: exit 0" rc EQUAL 0)
_sh_has("compact: wrote three stubs" "compact: wrote 3 archived rows")
file(READ "${LED}" C)
_ar_count("${C}" "\"kind\": \"archived\"" _nstub)
_sh_check("compact: three rows carry kind archived" _nstub EQUAL 3)
string(JSON _ac GET "${C}" archived_from commit)
string(JSON _ap GET "${C}" archived_from path)
_sh_check("compact: archived_from names the parent and path" _ac STREQUAL PARENT AND _ap STREQUAL ".autonomy/ledger.json")
_ar_index("${C}" MG-138 I138)
string(JSON _len LENGTH "${C}" features ${I138})
string(JSON _k GET "${C}" features ${I138} kind)
string(JSON _s GET "${C}" features ${I138} state)
string(JSON _r GET "${C}" features ${I138} source_revision)
string(JSON _n GET "${C}" features ${I138} name)
_sh_check("stub: exactly id, name, kind, state, source_revision"
    _len EQUAL 5 AND _k STREQUAL "archived" AND _s STREQUAL "pass" AND _r STREQUAL GATED AND _n STREQUAL "Beta")
_ar_index("${C}" MG-140 I140)
string(JSON _p GET "${C}" features ${I140} predecessors 0)
string(JSON _st GET "${C}" features ${I140} state)
_sh_check("pending row: full, its predecessor the archived MG-139" _p STREQUAL "MG-139" AND _st STREQUAL "pending")
_ar_index("${C}" MG-142 I142)
string(JSON _sp ERROR_VARIABLE _spe GET "${C}" features ${I142} spec_path)
_sh_check("protected MG-142 stays a full row" _sp STREQUAL "specs/142-mg-142-zeta")
_ar_run("${R}" - validate)
_sh_has("after compact: validate has the same single violation" "1 violation(s)")
_sh_lacks("after compact: no archived-row problem" "archived")
_sh_commit("${R}" "compacted ledger")
set(COMPACTED "${head}")
file(READ "${LED}" CL)

# --- restore and reopen (on copies, before the folders go) -----------------------------------------------------------
_ar_plant(restore "${CL}")
_ar_run("${R}" "${PL}" restore MG-138)
_sh_check("restore: exit 0" rc EQUAL 0)
_sh_has("restore: names the parent" "restored MG-138 from")
file(READ "${PL}" RJ)
_ar_index("${RJ}" MG-138 J)
string(JSON _rs GET "${RJ}" features ${J} spec_path)
string(JSON _rc GET "${RJ}" features ${J} checks 0 run_id)
string(JSON _rp GET "${RJ}" features ${J} predecessors 0)
string(JSON _rk ERROR_VARIABLE _rke GET "${RJ}" features ${J} kind)
_sh_check("restore: the full row is back (spec_path, checks, predecessors, no kind)"
    _rs STREQUAL "specs/138-mg-138-beta" AND _rc STREQUAL "run-138" AND _rp STREQUAL "MG-137" AND NOT _rke STREQUAL "NOTFOUND")
_ar_run("${R}" "${PL}" validate)
_sh_has("restore: validate unchanged" "1 violation(s)")
_ar_run("${R}" "${PL}" restore MG-138)
_sh_check("restore of a full row: refused" rc EQUAL 1)
_sh_has("restore of a full row: named" "MG-138 is not an archived row")
_ar_run("${R}" "${PL}" restore MG-999)
_sh_check("restore of an unknown id: refused" rc EQUAL 1)
_ar_plant(reopen "${CL}")
_ar_run("${R}" "${PL}" set MG-139 pending)
_sh_check("set on an archived row without a reopen: refused" rc EQUAL 1)
_sh_has("set without a reopen: named" "archived pass row")
_ar_run("${R}" "${PL}" set MG-139 pending --reopen-owner "fixture reopen")
_sh_check("reopen of an archived row: exit 0" rc EQUAL 0)
_sh_has("reopen: full row restored first" "MG-139: full row restored from archived_from")
_sh_has("reopen: state changed" "MG-139: pass -> pending")
file(READ "${PL}" OJ)
_ar_index("${OJ}" MG-139 J)
string(JSON _os GET "${OJ}" features ${J} state)
string(JSON _oc GET "${OJ}" features ${J} checks 0 run_id)
_sh_check("reopen: full row pending with its checks" _os STREQUAL "pending" AND _oc STREQUAL "run-139")
_ar_run("${R}" "${PL}" record MG-138 "${SCRATCH}/none.json")
_sh_check("record on an archived row: refused" rc EQUAL 1)
_sh_has("record on an archived row: named" "archived pass row")
_ar_run("${R}" "${PL}" wording MG-138 --note "fixture wording")
_sh_check("wording on an archived row: refused" rc EQUAL 1)
_ar_run("${R}" - bind MG-138)
_sh_check("bind of an archived row: exit 2" rc EQUAL 2)
_sh_has("bind of an archived row: named" "archived pass row")

# --- the archived features' spec folders are deleted -----------------------------------------------------------------
_sh_git("${R}" rm -q -r -- specs/137-mg-137-alpha specs/138-mg-138-beta specs/139-mg-139-gamma)
_sh_commit("${R}" "retire the archived spec folders")
set(AFTER_RM "${head}")
_ar_run("${R}" - validate)
_sh_check("folders deleted: validate exit 1" rc EQUAL 1)
_sh_has("folders deleted: still the single small-plan violation" "1 violation(s)")
_sh_lacks("folders deleted: no spec directory problem" "spec directory lacks")
_ar_run("${R}" - backlog)
message(STATUS "backlog:\n${out}")
_sh_check("backlog: exit 0" rc EQUAL 0)
_sh_has("backlog: the pending row" "MG-140")
_sh_has("backlog: the archived predecessor is not open" "MG-140\tpending\tMG-139\t-\t")
_sh_has("backlog: the blocked row keeps its open predecessor" "MG-141\tblocked\tMG-140\tMG-140\t")
_ar_run("${R}" - backlog --recordable --json)
_sh_check("backlog --recordable: exit 0" rc EQUAL 0)
_sh_has("backlog --recordable: MG-140 is graph-closed over its archived predecessor" "MG-140")
_ar_run("${R}" - evidence --stdout)
_sh_check("evidence view: exit 0" rc EQUAL 0)
_sh_has("evidence view: archived row points at its full row" "archived: full row in `")
_ar_run("${R}" - owner-review --out "${SCRATCH}/owner-review.md")
_sh_check("owner-review view: exit 0" rc EQUAL 0)
_ar_run("${R}" - premerge check --branch HEAD --base "${COMPACTED}" --repo "${R}" --all)
message(STATUS "premerge:\n${out}")
_sh_check("premerge over the deletion: exit 0" rc EQUAL 0)
_sh_lacks("premerge: no STALE finding" "STALE")
_ar_run("${R}" - lint --base "${COMPACTED}" --from 137)
_sh_check("lint: exit 0" rc EQUAL 0)
_sh_lacks("lint: no frozen drift for archived rows" "FROZEN-DRIFT")
_ar_run("${R}" - spec-history map --out "${SCRATCH}/citations.json")
_sh_check("spec-history map: exit 0" rc EQUAL 0)

# --- a second compaction through a parent that holds stubs (the chain), and a row that differs ----------------------
_ar_plant(second "${CL}")
file(READ "${PL}" SJ)
string(JSON SJ SET "${SJ}" features ${I142} notes "[\"recorded 142\", \"edited after the parent\"]")
file(WRITE "${PL}" "${SJ}\n")
_ar_run("${R}" "${PL}" compact --parent "${COMPACTED}" --path .autonomy/ledger.json --dry-run)
message(STATUS "second compaction:\n${out}")
_sh_check("second compaction: exit 0" rc EQUAL 0)
_sh_has("second compaction: the edited row stays full" "kept full MG-142: differs from its row at")
_sh_has("second compaction: the existing stubs resolve through the chain" "0 pass rows to archive, 3 already archived")

# --- planted stubs -----------------------------------------------------------------------------------------------
_ar_index("${CL}" MG-137 I137)
_ar_index("${CL}" MG-139 I139)
macro(_ar_planted name expect)
    _ar_plant(${name} "${PJ}")
    _ar_run("${R}" "${PL}" validate)
    _sh_check("planted ${name}: validate exit 1" rc EQUAL 1)
    _sh_has("planted ${name}: refused" "${expect}")
endmacro()
string(JSON PJ SET "${CL}" features ${I138} state "\"pending\"")
_ar_planted(state "MG-138: archived row state must be pass")
string(JSON PJ SET "${CL}" features ${I138} source_revision "\"${PARENT}\"")
_ar_planted(revision "MG-138: archived row does not match its full row at")
string(JSON PJ SET "${CL}" features ${I138} name "\"Renamed\"")
_ar_planted(name "name differs; fabricated or mismatched stub")
string(JSON PJ SET "${CL}" features ${I140} "{\"id\": \"MG-140\", \"name\": \"Delta\", \"kind\": \"archived\", \"state\": \"pass\", \"source_revision\": \"${GATED}\"}")
_ar_planted(pending_at_parent "MG-140: archived row does not match its full row at")
string(FIND "${out}" "state pending at the parent, not pass" _pp)
_sh_check("planted pending_at_parent: names the parent state" NOT _pp EQUAL -1)
string(JSON PJ SET "${CL}" archived_from commit "\"${GATED}\"")
_ar_planted(unknown_at_parent "MG-137: archived row cannot be verified (MG-137 is not in the ledger at")
string(JSON PJ SET "${CL}" features ${I139} "{\"id\": \"MG-138\", \"name\": \"Beta\", \"kind\": \"archived\", \"state\": \"pass\", \"source_revision\": \"${GATED}\"}")
_ar_planted(reused "MG-138: archived id is used by 2 rows (an id is never reused)")
string(JSON PJ SET "${CL}" features ${I138} checks "[]")
_ar_planted(extra_field "MG-138: archived row carries checks")
string(JSON PJ REMOVE "${CL}" archived_from)
_ar_planted(no_pointer "archived rows without archived_from")
string(JSON PJ SET "${CL}" archived_from commit "\"ffffffffffffffffffffffffffffffffffffffff\"")
_ar_planted(missing_commit "archived_from commit ffffffffffffffffffffffffffffffffffffffff does not exist")
string(JSON PJ SET "${CL}" archived_from "{\"commit\": \"${PARENT}\"}")
_ar_planted(bad_pointer "archived_from must be")
string(JSON PJ SET "${CL}" features ${I142} kind "\"frozen\"")
_ar_planted(unknown_kind "MG-142: unknown row kind frozen")
string(JSON PJ SET "${CL}" archived_from path "\"docs/no-ledger.json\"")
_ar_planted(no_ledger_at_parent "archived_from: no ledger at")

_sh_finish()
