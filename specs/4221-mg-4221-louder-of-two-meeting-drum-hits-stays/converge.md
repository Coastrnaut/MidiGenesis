# Outside converge: MG-4221

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (1)

Entry points. (E) `midigenesis midi-export CHART`: main.cpp:3843 -> :3160 `cmdMidiExport` -> chart reader
chart_reader.cpp:599-601 (`HITS louder`, error "unknown option '<w>' on the HITS line (known: louder)") -> build
chart_expand.cpp:724 -> :693 `keepLouderHits` -> writer chart_smf.cpp. (C) `studio chart check [--json]`:
studio_chart.cpp:209 `cmdCheck` -> :243 `checkChart` (chart_check.cpp:424) -> :261 `louderHitsLost` (chart_smf.cpp:112)
-> :297 note `chart.note.louder_hit_lost` (Severity::Note); MCP tool mgl_tools.cpp:450 the same check. (K) `studio chart
check-corpus`: chart_diagnose.cpp:512 (`isMarksNoteCode` holds the note). (F) factory: post factory_post.cpp:598, :630
(rules version's `hits`), reprove factory_reprove.cpp:595; reply joining factory_join.cpp:297-330 (keeps `HITS louder` and
a CHART line above SONG) used by the factory run.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 read `HITS louder` before first PAT/SECTION; other word refused naming the known one | (E)/(C) chart_reader.cpp:599-601 | core.chart_louder_hit_line; cli.chart_louder_hit; tier_gate; Passed | "unknown option '...' on the HITS line (known: louder)"; checked in `line` | no |
| FR-002 louder hit of one drum at one place stays; equal -> first placed | (E) chart_expand.cpp:724 -> :693 | core.chart_louder_hit_louder; core.chart_louder_hit_flam; tier_gate; Passed | - | no |
| FR-003 TAKE note stays, pattern hits give way | (E) :693-716 | core.chart_louder_hit_take; tier_gate; Passed | - | no |
| FR-004 everything else unchanged | (E) runs after the draws | core.chart_louder_hit_louder, _flam, _line; tier_gate; Passed | - | no |
| FR-005 without the line MIDI bytes unchanged | (E) :724 only with the line | core.chart_louder_hit_bytes (tests/fixtures/chart_hits/midi-golden.tsv); chart.early_note_fixtures_identical; core.chart_diagnose; core.chart_lossless; tier_gate; Passed | - | no |
| FR-006 note per drum/lost line/staying line, steps for own SEED | (C) chart_check.cpp:261-297 | core.chart_louder_hit_note; cli.chart_louder_hit (`studio chart check --json`); tier_gate; Passed | note text; checked in `note` | no |
| FR-007 note changes no accepted/counts/exit/warnings/strict result; out of raw/source notes in check-corpus | (C) Severity::Note; (K) chart_diagnose.cpp:512 | core.chart_louder_hit_counts; cli.chart_louder_hit (`--strict-warnings`); cli.chart_check_corpus_rules (+_planted); tier_gate; Passed | `midi-export: warnings=` unchanged; checked | no |
| FR-008 new rules versions; old records proved by their own; unknown refused; no rewrite | (F) factory_post.cpp:598/:630, factory_reprove.cpp:595; chart_check.cpp table | core.chart_rules_versions_table, _reprove, _planted, _corpus, _corpus_planted; tier_gate; Passed | unknown version refused by name; checked | no |
| FR-009 sheets, requests, frozen hashes unchanged; nothing asks for the line | no reference under resources/ (grep empty) | the hash guards (core.prompt_kit, core.songwriter_guide, core.plan_prompt_version_pinned); core.chart_louder_hit_note (message without "HITS"); tier_gate; Passed | - | no |
| FR-010 joining keeps `HITS louder` and a CHART line above SONG | (F) factory_join.cpp:297-330 | core.factory_run (factory_run_check.cpp:1677-1681); tier_gate; Passed | - | no |
| SC-001 20 SEEDs x 2 orders; planted rule fails | (E) | core.chart_louder_hit_louder; tier_gate; Passed (planted patch is outside the build) | - | no |
| SC-002 `late=20` both sound | (E) | core.chart_louder_hit_flam; Passed | - | no |
| SC-003 soft TAKE stays 20 SEEDs | (E) | core.chart_louder_hit_take; Passed | - | no |
| SC-004 fixtures keep MIDI hashes and counts; **archive of finished songs** equal; check-corpus counts | (E)/(K) | fixtures: core.chart_louder_hit_bytes, _counts, cli.chart_check_corpus_rules; Passed. Archive half: no gate test (T018 open, needs a build outside the repository) | - | yes (archive comparison not in the gate) |
| SC-005 listed steps = missing loud hits, 20 SEEDs | (C) | core.chart_louder_hit_note; Passed | - | no |
| SC-006 12 older + 6 new versions re-proved | (F) | core.chart_rules_versions_reprove; Passed | - | no |
| SC-007 no sheet/request/hash change | n/a (byte comparison) | hash guard tests above; Passed | - | no |
| SC-008 joined replies keep both lines | (F) | core.factory_run; Passed | - | no |

## Gaps

- SC-004 (second half): the comparison of `accepted`, errors and warnings on the archive of finished songs (task T018)
  is not a gate test and no evidence of it is in the spec folder. Existing open task T018 covers it, so no Convergence phase
  was appended. Not money, privacy or lost work; it guards "wrong notes" only indirectly (the fixtures' MIDI bytes are
  proven equal without the line).
- Notes: every box T001-T028 in tasks.md is still open although the code and tests are on disk and passed in gate 2; the
  author's earlier converge ("nothing is built or run yet") is superseded by the gate. T027 (hash proof) is covered by the
  guard tests passing.

## Earlier converge (author's, kept)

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
