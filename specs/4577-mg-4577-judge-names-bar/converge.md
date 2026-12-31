# Converge MG-4577

Date: 2026-12-31 · Code read: main 8bac560fe5 · By reading, by the author of the notes in research.md R6, not by an independent reader. Nothing was run.
Test numbers: gate 37, run 20261231T091106Z on 68740bde79 (closeout copy evidence-backup-g37/test-product.log).
Outcome: no gap found. Read independently on 2026-12-31, row by row, no gap: C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, part 4, sha256 70e3f89516.

Way in: a factory song that is judged after its answer came. `computeAttempt` (src/orchestration/factory_post.cpp:475) calls `judgeSong` and
`judgementJson` (:661-662), which writes the places (src/analysis/factory_judge.cpp:963-1019); the reason of a hold gets `where` at :667. A record is proved
again with or without places by its own mark (src/orchestration/factory_reprove.cpp:606-609).

| Requirement | Test, all Passed in gate 37 | Gap |
|---|---|---|
| FR-001, FR-002, FR-004, FR-009, FR-010, SC-002: bars, at most 6, the total | analysis.mg4577.finding_bars (5490) | none |
| FR-003, FR-007, FR-012, SC-001: whole song, chart lines, every rule has a case | analysis.mg4577.every_rule_has_a_place (5491) | none |
| FR-005, SC-003: today's fields as before | analysis.mg4577.old_fields_same (5492) | none |
| FR-006: the place in the stored result and beside the reason | core.mg4577.record (796) | none |
| FR-008, SC-004: a record without the mark is proved without places | core.mg4577.proved_again (797), cli.factory_reprove (3951) | none |
| FR-011: no place in a text for an AI | core.mg4577.not_for_ai (798) | none, with a limit |

The limit: `not_for_ai` finds the readers of the result by six words in the source. A reader that uses none of them would be missed.
