# Converge: MG-4425 (build output of finished or idle work folders goes with one command)

Assessed 2026-12-23. One gap was found and closed (T015: no case for a file that cannot be removed). Logs:
C:/GIT/MidiGenesis-tmp/spec6-logs/mg4425-4426/.

The registration has not been run from a configured tree yet (T013).

Tests: A = tests/r6/agent_slot/slot_builds_test.cmake (governance.r6_agent_slot_builds), B =
tests/governance/build_token_test.cmake (governance.build_token). Code without a file name: cmake/idle_builds.cmake.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 one list, reason and GB | `mg_idle_builds` (587), `_builds_one` (503); cmake/agent_slot.cmake:179 | A story 1, each case's line; "the main checkout is not in the list" | pass |
| FR-002 the list changes nothing | `_builds_one` (503) | A "the list changes no file" | pass |
| FR-003 the delete option removes the listed trees | `_builds_remove` (441), second `_builds_judge` in `_builds_one` | A story 2, "as many trees as the list named" | pass |
| FR-004 merged and 2 h, or 3 days | `_builds_merged` (266), `_builds_last_used` (280), `_builds_judge` (470) | A merged, idle, merged-now, open-today, just-made, committed-now, built-now | pass |
| FR-005 no branch: idle only | `_builds_judge` (470) | A released, slot-free | pass |
| FR-006 changed, unknown, unfinished merge | `_builds_git_reason` (232) | A changed, unknown, mid-merge | pass |
| FR-007 running program | `_builds_running` (387) | A runs | pass |
| FR-008 token record | cmake/build_token.cmake:452; `_builds_token_reason` (197) | B record cases; A token, token-path, "a held token without a record" | pass |
| FR-009 main, own, locked, protected folders, more names | `_builds_protected` (62), `mg_idle_builds` (587) | A locked, "own folder kept", the six names, mine | pass |
| FR-010 protected entries inside stay | `_builds_walk` (333), `_builds_empty` (411) | A sealed-inside, "protected entry kept" | pass |
| FR-011 links not followed | `_builds_walk` (333) | A linked, "the folder behind the link is unchanged" | pass |
| FR-012 only build trees of this folder | `_builds_one` (503) | A beside, copied | pass |
| FR-013 refused during a gate or a quiet stretch | `mg_idle_builds` (622, 627) | A "a gate refuses the removal", "a quiet stretch refuses" | pass |
| FR-014 unknown means kept | `_builds_git_reason` (232), `_builds_walk` (333) | A git-broken, odd-name | pass |
| FR-015 guide | docs/guides/build.md, section 6 | by reading | met |
| SC-001, SC-003 exactly the listed trees, all else unchanged | as FR-003 | A "no other file is gone or changed", "nothing of the removed trees is left" | pass |
| SC-002 a planted case per rule | A | table below | pass |
| SC-004 one command, no path typed | cmake/agent_slot.cmake:179 | A | pass |
| Edge case: a file in use | `_builds_empty` (411) | A "a file in use" (Windows) | pass |

## Rules taken out, one at a time

Each time test A failed in the cases named here: in the list, at the removal and, where a file was lost, in "no other file is
gone or changed".

| Rule taken out | Case that failed |
|---|---|
| changed and unknown files | changed, unknown |
| unfinished merge | mid-merge |
| Git fails: kept | git-broken |
| running program | runs (the removal starts and cannot finish) |
| held token without a record keeps all | a held token without a record; the token cases after it, whose trees were gone |
| token of this folder | token, token-path |
| build_token.cmake writes the record | token, token-path, "another folder is not kept by that token" |
| protected folder names | the six names and up/K4-P1/inner |
| names given with PROTECT | mine |
| a folder with "holdout" in its name | a-...-b |
| such an entry inside a tree is not opened | sealed-inside |
| such an entry inside a tree is not removed | "protected entry kept", three entries |
| links are not followed | linked |
| locked in Git | locked |
| main checkout | "the main checkout is not in the list" |
| own folder | "own folder kept" |
| not a build tree | beside/build/scripts, what stayed of sealed-inside |
| configured for another folder | copied/build/other |
| a file name that cannot be read safely (both of its checks) | odd-name |
| 2 hours for a merged branch | merged-now |
| 3 days for the others | merged-now, open-today, just-made, slot-free, committed-now, built-now |
| a branch without a commit of its own | just-made |
| a commit counts as use | committed-now |
| a build counts as use | built-now |
| the rest of a broken-off removal is known | broken-off, broken-late |
| no start during a gate | "a gate refuses the removal"; the second look right before a removal still kept every tree |
| no start in a quiet stretch | "a quiet stretch refuses", twice; the token cases after it, whose trees were gone |
| no removal without the delete option | "the list changes no file" and every case after it |
