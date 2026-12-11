# Analyze report: MG-1047 (speckit-analyze Skill, 2026-12-09)

Artifacts: spec.md, plan.md (+ research, data model, contracts, quickstart), tasks.md (T001-T026), constitution.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | data-model.md table vs spec FR-008 | Data model named null bounds only for Wilson and rule of three; FR-008 also covers Clopper-Pearson (null) and binomial/McNemar/Fisher empty inputs (p = 1) | Fixed: data model rows state the empty-input results |
| A1 | Ambiguity | MEDIUM | spec Edge Cases, T010 | "NaN input" is not expressible in JSON; unclear whether it is exit 3 (not JSON) or exit 5 | Fixed: a string "NaN" or a non-number in a numeric field, and 1e999, are exit 5 naming `diffs[i]`; non-JSON files exit 3 |
| C1 | Coverage / constraint | LOW | spec SC-006 vs machine-load rule | SC-006 asked for "under 60 s" but no timing may be measured during the run window, and the CTest timeout is 300 s | Fixed: SC-006 now "within its 300 s timeout, no timing measurement taken" |
| U1 | Underspecification | LOW | data-model `hodges_lehmann` | `walsh_count` result field appears only in the data model | Accepted: FR-003 delegates fields to the data model; field is an exact count golden |
| D1 | Constitution | LOW | plan Constitution Check, principle V (native Debug/Release) | Agents build Release only | Accepted: owner rule (CLAUDE.md speed rules, B6); the gate and CI build Debug |
| F1 | Format | LOW | tasks T009 | Two story labels [US2] [US3] on one task | Accepted: one planted folder serves both stories; no execution impact |

No CRITICAL or HIGH findings.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 separate program | T002, T013, T021 |
| FR-002 CLI, exit codes, MG-721 layout | T016 |
| FR-003 method ids | T003-T008, T015, T018 |
| FR-004 Wilcoxon enumeration | T003, T015 |
| FR-005 sign test | T004, T015 |
| FR-006 Hodges-Lehmann | T004, T015 |
| FR-007 proportion methods | T005-T008, T018 |
| FR-008 refusals and empty inputs | T005-T008, T010, T016, T018 |
| FR-009 goldens + manifest | T003-T008, T012, T013 |
| FR-010 tolerances | T003-T008, T016 |
| FR-011 tie defect | T003, T013, T015 |
| FR-012 planted expectations | T009, T013 |
| FR-013 guard rules | T011, T020 |
| FR-014 planted guard cases, 6/6 | T011, T021, T022 |
| FR-015 no product change | T025 |
| FR-016 authorship / not read | T002, tasks header rule, T026 |
| SC-001..SC-006 | T022/T023, T013/T017/T019, T024, T025 |

Metrics: 16 FR, 6 SC, 26 tasks; coverage 100%; ambiguities 1 (fixed); duplications 0; critical 0.

## Next actions

Proceed to /speckit-implement once the lead reports MG-1026 done and names the commit (T001). Research's R7 review of
the spec and a sample of goldens is noted in T026 as pending.

## Re-analysis after the research objection (2026-12-09 via PM)

Run through the speckit-analyze Skill after clarify, plan, checklist (33/33) and tasks were updated for the two new
methods (`newcombe_paired_score` FR-017, `hodges_lehmann_ci` FR-018) and the NS-10-1 goldens.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I2 | Inconsistency | MEDIUM | plan.md Scale/Scope | still said 9 methods, about 25 goldens | fixed: 11 methods, about 35 goldens |
| I3 | Inconsistency | MEDIUM | contracts/oracle-stats-methods-cli.md `--list` | "nine method ids" | fixed: eleven (FR-003) |
| I4 | Inconsistency | MEDIUM | research.md R4 | tolerance classes did not name the new fields | fixed: Newcombe rel 1e-12, HL interval exact (matches FR-017/FR-018) |
| U3 | Underspecification | LOW | FR-018 | HL normal approximation ignores ties | accepted: FR-018 states "no tie correction" as the cited large-sample form; research may ask for the tie-corrected variance in R7 review |
| C2 | Coverage | LOW | T002 PROTOCOL sources | Newcombe 1998 and HWC 2014 must appear in Sources read | accepted: T002 copies the research.md R2 citations, which now include both |

Coverage: FR-017 -> T008b, T009, T010, T018; FR-018 -> T008a, T009, T010, T015; FR-009 additions -> T008a-T008c.
Metrics: 18 FR, 6 SC, 29 tasks; coverage 100%; critical 0; high 0.

## Re-analysis after the research protocol review (2026-12-09 via PM)

Run through the speckit-analyze Skill after clarify, plan, checklist (39/39) and tasks were updated for S1-S8 and the
research interim item 4.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I5 | Inconsistency | MEDIUM | plan.md Performance Goals | only the 2^25 enumeration bound was stated | fixed: polynomial worst case m = 500 and large-n goldens m <= 60 stated |
| U4 | Underspecification | MEDIUM | T008d | large-n goldens risked having no hand-checkable expectation | fixed in tasks: tail cases countable by hand (2^-m, 2/2^m, 5/2^m) |
| A3 | Ambiguity | LOW | FR-009 S3 anchors | which sources can actually be read is unknown until implement | accepted: "not reached" is an allowed, reported outcome; no unread source is cited |
| C3 | Coverage | LOW | S1 | BCa lives in MG-1048 | accepted: stated in Clarifications; S1 is covered across MG-1047 (Newcombe, HL interval) and MG-1048 (BCa) |
| D2 | Dependency | LOW | T026 | research's second PROTOCOL review comes after implement | accepted: reported as open in the hand-back with the PROTOCOL.md path |

Coverage: FR-004 (S2) -> T008d, T010, T013, T015; FR-009 (S3) -> T008e; FR-019 -> T002; FR-020 -> T002, T025a.
Metrics: 20 FR, 6 SC, 32 tasks; coverage 100%; critical 0; high 0.
