# Specification Analysis Report: MG-1534

Read-only pass over spec.md, plan.md and tasks.md on 2026-12-22; the findings were then fixed in the files named.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| F1 | Inconsistency | MEDIUM | spec.md Edge Cases; data-model.md | Spec said the report "names the default of 120 BPM" for a file without tempo; the data model has only null | Spec now says tempo is null and the report never invents a value; readers' 120 BPM default is only explained |
| C1 | Coverage | MEDIUM | plan.md Performance Goals | "under 5% of export time" had no task or test | Replaced with a non-target statement (read-back is linear in bytes already in memory); no metric claimed |
| U1 | Underspecification | MEDIUM | tasks.md T015 | "with and without the feature's report code path" is not a checkable comparison | T015 now compares `full_composition.mid` with `midi::writeSmf(midi::compositionToSmf(song))` of the same song and the sha256 of a normal export before/after |
| A1 | Ambiguity | LOW | spec.md FR-001 vs Clarifications | "after its success message" vs "status tool tip" | Already aligned by clarify (FR-001 names the tool tip) |

## Coverage

| Requirement | Has task? | Tasks | Notes |
|---|---|---|---|
| FR-001 | yes | T002, T007, T009 | studio half is split MG-1534b |
| FR-002 | yes | T003, T008, T009 | split MG-1534b |
| FR-003 | yes | T002-T006 | CLI and studio call the same functions |
| FR-004 | yes | T010-T012, T014 | |
| FR-005 | yes | T010, T014 | |
| FR-006 | yes | T013, T014 | planted fault proves it |
| FR-007 | yes | T010, T014 | readbackError |
| FR-008 | yes | T011, T015 | key written only when non-null |
| FR-009 | yes | T013 | no CLI flag |
| SC-001 | yes | T006, T009 | |
| SC-002 | yes | T014 | |
| SC-003 | yes | T015 | |

Constitution alignment: no conflict (Qt-free core for split a, offline, MIDI verified by independent read-back, atomic writes
untouched). Unmapped tasks: none (T001, T016, T017 are setup and polish).

Metrics: 9 FR + 3 SC; 17 tasks; coverage 100%; ambiguities 1 (resolved); duplications 0; critical 0.

Next action: ready for implement (split a in an export slot; split MG-1534b in the studio window slot).
