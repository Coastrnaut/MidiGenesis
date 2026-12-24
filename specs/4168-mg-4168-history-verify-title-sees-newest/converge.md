# MG-4168 converge, first look (group 2, 2026-12-23, code copy; speckit-converge through the Skill)

Outcome: converged by reading; tasks.md unchanged. The converge that counts runs after the final merge of main (brief 5b).
Entry point: `mg_evidence history verify --store DIR --title T` (and `history prov --store DIR --title T --out FILE`) ->
tools/evidence/commands.cpp:41 `historyCommands()` -> tools/evidence/history.cpp:283 run -> `verifyHistory` :173-220
(titleAnchors :116-137, requireSafeTitle :141). The test drives the same command table in process (`runCli`,
tests/evidence/history/test_history.cpp:50).

| Item | Entry point, input | Visible result | Stored | Code | Registered test (label evidence) |
|---|---|---|---|---|---|
| FR-001, FR-010 | `history verify --title 001` | one id-sorted list: the title's records plus every revision its files name | nothing (read only) | history.cpp:176-213 | evidence.history_title (tests/evidence/CMakeLists.txt:757) |
| FR-002, SC-001 | the pointer names an id with no record | broken row `anchor_missing`, outcome failed | nothing | :183-186 | same |
| FR-003, SC-001, AC-1 | the newest record unreadable or failing its checks | broken row `anchor` | nothing | :194-197 | same |
| FR-004, SC-001, AC-1 | the named record holds another title | broken row `title_mismatch` | nothing | :188-193 | same |
| FR-005 | the title file is not a JSON object | broken row `anchor_unreadable` | nothing | :125-128, :199-200 | same |
| FR-006, SC-002, AC-2 | `history prov --title` in the same cases | exit 5 `evidence.validation.history` | no output file | :222-229 | evidence.history_prov, evidence.history_title |
| FR-007, SC-003, AC-3 | an intact title, or no `--title` | today's output | nothing | :195 (intact named rows add nothing) | backlog.cap_0484a.ac01_revision_history_tamper_evident, evidence.history_prov |
| FR-008 | `--title ../x`, empty, over 200 bytes | exit 2 `evidence.usage.argument` | nothing | :141-147 | evidence.history_title |
| FR-009 | - | - | the store unchanged | read-only code | evidence.history_title |

Plant: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4168-present-filter.patch (the title files are not read) must turn
evidence.history_title red. Not this feature, by reading (reader I, MG-4335 reserved): after `revisions recover` moves the
pointer back, or with a pointer marked unavailable, a broken newest revision is no longer named by the title's files, so
`verify --title` can still say verified. Open: `ctest -N` names and labels in the build of the final commit; the run.
