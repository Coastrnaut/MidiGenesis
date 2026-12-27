# Outside converge: MG-1789

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome converged (0 gaps)

Chain: `midigenesis_ws studio branch diff --from A --to B [--notes] [--json]` -> row (src/cli/studio/studio_branch.cpp:656,
read only) -> cmdBranchDiff (:184): counts from diffVersions as before; with `notes` (:213) the per-note list (:213-250,
`notes`) and one row per bar from barMatches (:252-261, `bars`), `f1_rule` "notes match by track, onset tick and pitch" (:262).
Gate tests (join-r1-product.log): backlog.cap_0301.ac02_revision_note_diff_exact (tests/cli/studio/branch/revision_note_diff_check.cpp,
through the studio command line in process; tests/core/CMakeLists.txt) and cli.group7_song_commands_e2e (the real
midigenesis_ws, step 1d `studio branch diff --from main --to alt --notes`, tests/cli/group7_song_commands_e2e.cmake:231):
tier_gate, Passed; core.r6_studio_branch (tier_gate) and governance.r6_cli_parity (generated-staleness;tier_fast;tier_gate): Passed.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 `--notes` adds the changed-note list | :213-250 | backlog.cap_0301.ac02_...; cli.group7_song_commands_e2e (1d); Passed | catalogue row and example `--notes` | no |
| FR-002 no entry for unchanged, one per changed | same | backlog.cap_0301.ac02_... (counts 1, 2, 0, velocity 1); Passed | n/a | no |
| FR-003 one row per bar with counts and F1 | :252-261 | backlog.cap_0301.ac02_...; cli.group7_song_commands_e2e; Passed | `f1_rule` text | no |
| FR-004 unchanged/empty bar F1 = 1.0 | barMatches | backlog.cap_0301.ac02_... (A->A, A->D all 1.0); Passed | n/a | no |
| FR-005 list and counts from the same comparison | :213-262 | backlog.cap_0301.ac02_...; Passed | n/a | no |
| FR-006 without the option byte-identical | :213 guard | backlog.cap_0301.ac02_... (no-option check); core.r6_studio_branch; Passed | n/a | no |
| FR-007 read only | row side effect read (:656) | backlog.cap_0301.ac02_...; Passed | n/a | no |
| SC-001 1 and 2 entries | as FR-002 | backlog.cap_0301.ac02_...; Passed | n/a | no |
| SC-002 7 of 8 bars 1.0, edited bar below | as FR-003/004 | backlog.cap_0301.ac02_...; Passed | n/a | no |
| SC-003 self-compare 0 entries, all 1.0 | as FR-004 | backlog.cap_0301.ac02_...; Passed | n/a | no |
| SC-004 unchanged without the option | as FR-006 | backlog.cap_0301.ac02_...; Passed | n/a | no |

Note: T010 (run the regexes through the token) is unticked; the gate run above covers it. No box ticked here.
