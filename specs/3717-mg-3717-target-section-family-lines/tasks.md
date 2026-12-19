# Tasks: target check and target score name the section where a low family is lowest (MG-3717)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/report-lines.md
**Tests**: requested (SC-001..004).

## Phase 1: Setup

- [X] T001 Reuse the MG-3716 fixtures tests/fixtures/target/gate-matching/{v1,add,thin}.mgchart and resources/target/chart-synthetic-rnb.json (no new fixture files)

## Phase 2: Foundational

- [X] T002 Add a section excerpt in src/analysis/v4_target.cpp: notes with onsets in [section start, end) shifted to 0 and cut at the end; tempo and metre at the first bar; one section; chords overlapping the section clipped and shifted; the song's key
- [X] T003 Add per-section family scoring in src/analysis/v4_target.cpp: for each section of a given map, the six families in fixed order with score (mean graded score over known graded terms, or null) and every graded term (metric, score or null, direction "low" for a lower side and "high" for an upper side)

## Phase 3: User Story 2 - per-section family table in JSON (P1)

- [X] T004 [US2] Add `section_families` and `low_sections` to each song JSON in src/analysis/v4_target.cpp (check: parent's map for both songs, v1_score on V4's low entries; score: the song's own map); low entries only for families with status "scored" and score below the threshold, lowest section with earliest tie, terms below 1 lowest first (rules order on ties)

## Phase 4: User Story 1 - located text lines (P1)

- [X] T005 [US1] Print one line per V4 (check) or song (score) low entry in src/cli/target_cli.cpp: `family F low in section S "NAME" (bars A-B): 0.000 (v1 0.000); terms: m low, ...` with three decimals, `n/a` for a null V1 score, `terms: none` when empty
- [X] T006 [US1] Write tests/cli/target_section_lines.cmake (threshold raised in a copy of the RnB rules; one line per low family and none for others; section_families has one entry per parent section with six families; low_sections matches the lines; identical bytes twice; target score prints lines without "(v1"; CHART unchanged against the shipped threshold) and register cli.target_section_lines in tests/cli/CMakeLists.txt

## Phase 5: Polish and evidence

- [X] T007 Document the lines and the JSON keys in docs/cli/README.md
- [X] T008 Build midigenesis and run cli.target_section_lines, cli.fault_check, cli.occurrences_join_position and analysis.fault_*; all pass
- [X] T009 Rescore the 165 v1 parents with the new binary: CHART and graded values unchanged (SC-003)
- [X] T010 Research 2026-12-19 condition 2: descriptive direction words: direction "low"/"high" in src/analysis/v4_target.cpp (text lines in src/cli/target_cli.cpp read it), tests/cli/target_section_lines.cmake asserts low|high and no raise/lower/fix/target, docs/cli/README.md; condition 1 identity evidence: target check --json numeric fields byte-identical with and without MG-3717 (C:/GIT/MidiGenesis-tmp/mg3717-identity/RESULT.md)

Note 2026-12-19 (T010): research 2026-12-19 condition 2: descriptive direction words, done (low|high). Condition 1
evidence: C:/GIT/MidiGenesis-tmp/mg3717-identity/RESULT.md (sha256 b9c6def0c3c59227a6f2d53dc432541dcd18856147f1a00ac81f19084deb3076):
target check and target score --json on the MG-3716 gate-matching fixtures (v1 vs thin, add, repitch; score on all four),
shipped RnB rules and the 0.999 test copy, 14 cases; with section_families and low_sections removed, every other byte
(CHART, graded, gate values, family scores, terms, thresholds, verdict) is identical to a build with the MG-3717 blocks
disabled, and exit codes match. Condition 3 holds: the low test reads r.threshold from the rules file in use.

## Dependencies

T002 then T003 then T004; T005 needs T004; T006 needs T005; T008 after T001-T007; T009 after T008. T007 is parallel to T005-T006.

## Implementation strategy

JSON first (US2), then the text lines that read it (US1), then one targeted run and the rescore.
