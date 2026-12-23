# Converge: MG-4221 (2026-12-23, by reading; nothing is built or run yet)

Outcome: every FR has code and a written test. No test has run, so no SC or AC is proven. The open work is T018 (archive),
T026 (first build and run) and T027 (hashes); no new task was needed. All boxes stay open.

Short names: `louder`, `flam`, `take`, `bytes`, `counts`, `note` and `line` are the tests `core.chart_louder_hit_<name>`
(tests/mgl/chart_louder_hit_check.cpp). "rules" is `core.chart_rules_versions_*`. "none" means no gap found by reading; every row waits for T026.

| Item | Met by (code) | Test | Gap |
|------|---------------|------|-----|
| FR-001 | src/mgl/chart_reader.cpp:599-603 | `line`; cli.chart_louder_hit (exit 4, no file) | none |
| FR-002 | src/mgl/chart_expand.cpp:374 (place), :383 (loudness), :685 `keepLouderHits` | `louder` (orders, SEEDs, equal loudness, `vel=`, `fade=`), `flam` | derived (LAYER) hits, hits pushed before the song's start and hits from two sections: by reading only |
| FR-003 | chart_expand.cpp:696 and :700 | `take` | none |
| FR-004 | chart_expand.cpp:716, after every random draw | `louder` (kick and hats equal), `flam` (same bytes), `line` (melody chart, same bytes) | controllers: by reading only (`keepLouderHits` touches notes only) |
| FR-005 | chart_expand.cpp:716 runs only with the line | `bytes` (140 rows); core.chart_diagnose, core.chart_marks_*, chart.early_note_fixtures_identical (all other fixtures) | none |
| FR-006 | src/mgl/chart_smf.cpp:112 `louderHitsLost`; src/mgl/chart_check.cpp:252 | `note`, `take`; cli.chart_louder_hit | none |
| FR-007 | chart_check.cpp:297, severity note; chart_diagnose.cpp:510 and chart_check.cpp:577 (`check-corpus` on a CHART 1 chart); the CHART reads errors only (src/analysis/v4_target.cpp:291) | `counts` (also the note counts of `check-corpus`); cli.chart_louder_hit (`--strict-warnings`); cli.chart_check_corpus_rules (a version-1 table with the note); planted-4221-note-in-corpus-counts.patch | metrics: by reading, and by FR-005 (same MIDI) |
| FR-008 | chart_check.cpp:307 (table), :335; src/orchestration/factory_post.cpp:520, :549; src/orchestration/factory_reprove.cpp:571 | rules (18 versions, unknown id, the line under /10 and /16); `line`, `note` (/10 and /16) | none |
| FR-009 | no file under resources/, scripts/ or .autonomy/ changed; repair texts take errors only (src/orchestration/chart_repair.cpp:38) | `note` (the message holds no "HITS") | T027 |
| FR-010 | src/ai/factory/factory_join.cpp:295, :324 | core.factory_run (block "MG-4221") | none |
| SC-001, ledger AC-1 | as FR-002 | `louder`; planted-4221-todays-rule.patch must fail it | T026 |
| SC-002 | as FR-002 | `flam`; planted-4221-place-without-late.patch | T026 |
| SC-003 | as FR-003 | `take`; planted-4221-take-gives-way.patch | T026 |
| SC-004, ledger AC-2 | as FR-005 and FR-007 | `bytes`, `counts`; planted-4221-without-the-line.patch, planted-4221-note-as-warning.patch | T018: the archive of finished songs is not compared |
| SC-005, ledger AC-3 | as FR-006 | `note`; planted-4221-note-every-meeting.patch | T026 |
| SC-006 | as FR-008 | rules; planted-4221-old-records-new-check.patch | T026 |
| SC-007, ledger AC-4 | as FR-009 | the guard tests that hold those hashes | T027 |
| US1 scenarios 1-6 | as FR-002 to FR-004 | `louder` 1-3, `flam` 4, `take` 5, `line` 6 | T026 |
| US2 scenarios 1-4 | as FR-005, FR-007 to FR-009 | `bytes`, `counts`, rules | T018, T027 |
| US3 scenarios 1-4 | as FR-006 | `note` 1-3, `take` and `note` 4 | T026 |

The nine planted faults are patches in the lead's folder spec-handover, outside the repository. One of them,
planted-4221-loudness-after-spread.patch, must fail `louder` (equal loudness).

Known limit, in the spec's edge cases: hits less than 9 ticks apart but not at one place do not meet, so the later one still
stays there, with the line too.
