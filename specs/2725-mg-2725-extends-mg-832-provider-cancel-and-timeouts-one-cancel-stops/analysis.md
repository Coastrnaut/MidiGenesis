# Analysis: MG-2725 (speckit-analyze, 2026-12-22)

Artifacts: spec.md (15 FRs, 6 SCs), plan.md, tasks.md (16 tasks), data-model.md, contracts/cancel-aftermath.md.

| ID | Category | Severity | Location(s) | Summary | Fix |
|----|----------|----------|-------------|---------|-----|
| I1 | Inconsistency | MEDIUM | data-model.md (event payload), contracts §2, spec Clarifications | Event actor was `system\|user` in the data model but always `system` in the spec and contract | Fixed: `actor` is always `system`; new `invoked_by` names who started the run (data model and contract) |
| U1 | Underspecification | MEDIUM | spec.md Story 1 scenario 6 | "a round's request is in flight" - the MG-374 loop is offline and has no provider request; the cancel is its cancel signal | Fixed: scenario names the loop's cancel signal |
| D1 | Duplication | LOW | data-model.md RoundNoteChange | `pitchBefore/pitchAfter` duplicated the pitch in `before`/`after` | Fixed: removed; contract shape kept |
| T1 | Terminology | LOW | data-model.md vs contract | `beforeHash/afterHash` vs JSON `before_sha256/after_sha256` | Fixed: data model names the JSON keys |

Coverage: FR-001..FR-005 → T003, T005-T007; FR-006..FR-011 → T004, T008-T011; FR-012, FR-013 → T012, T013;
FR-014 → T007, T009, T012, T016; FR-015 → T007, T009, T012. SC-001..SC-006 → T007, T009, T012, T016. 15/15 FRs and
6/6 SCs covered (100%); no unmapped tasks.

Constitution: no conflict (Qt-free core, offline tests, no send or resend, privacy, old route). Critical: 0.
Ambiguities left: 0. Next: ready for implement by a build agent; the GUI split needs a new id.
