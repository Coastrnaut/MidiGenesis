# MG-3452 converge, first look (group 2, 2026-12-23, code copy; speckit-converge through the Skill)

Outcome: tasks_appended (T007, the FR-005 test). The converge that counts runs after the final merge of main (brief 5b).
Entry point: the operator's experiment program `real_validation connect --out DIR --share NAME --key-ring-ledger FILE`
(tests/tools/real_validation.cpp, built as a program of mg_qt_tests). It is not a studio, `midigenesis_ws` or MCP
command: by 5b's wording a caller under tests/ may count as "not reached"; the lead decides (this tool is the person's
way for paid runs, CLAUDE.md "real_validation").

| Item | Entry point, input | Visible result | Stored | Code | Registered test |
|---|---|---|---|---|---|
| FR-001, SC-001 | `connect --share research --mock yes` | exit 0, connected | result.json: key source "key ring", label k1 | real_validation.cpp:6961-6990 | test_real_validation_connect slot connectUsesKeyRing (windows_only.cmake; RESOURCE_LOCK windows-credential-store) |
| FR-002, SC-002 | same | only label and masked tail printed | no key text in any file of the run or ring folder | same, registerSessionSecret | same |
| FR-003 | `--share` with `--key-file` | exit 2 before anything is read | no result.json | real_validation.cpp:6946 | same (connect-ring-both) |
| FR-004, SC-003 | without `--share` | unchanged | unchanged | key-file branch | the other slots of test_real_validation_connect |
| FR-005 | ring without a usable key | non-zero, reason code | result.json error_code | real_validation.cpp:6966-6982 | GAP: no test (T007) |
| FR-006 | same as FR-001 | - | ledger keys unchanged | listing books nothing | connectUsesKeyRing (ledger before == after) |

Plant: C:/GIT/MidiGenesis-tmp/spec-handover/planted-3452-ring-ignored.patch (connect ignores the ring) must turn
connectUsesKeyRing red. Open: T007; `ctest -N` names and labels in the build of the final commit.
