# Specification Analysis Report: MG-3589

Read-only pass over spec.md, plan.md, tasks.md and the constitution (2026-12-14). Fixes applied after the pass are noted.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| C1 | Coverage | MEDIUM | FR-008; T008 | Candidate details (parent, verb, provider, CLI version, call record id, request hash) had no explicit task | T008 names them |
| C2 | Coverage | MEDIUM | FR-001 | Provider/verb/scope line beside the sentence had no task | T012 covers it |
| C3 | Coverage | MEDIUM | SC-005 | "at most 3 actions" not measured by any task | T013 measures it |
| U1 | Underspecification | MEDIUM | US2 vs MG-3592 FR-002 | Ask's stale-base outcome was undefined, but proof D needs a stale case per verb | Edge case added: answer shown with a "song changed since" note, nothing written; T013 tests it |
| I1 | Inconsistency | LOW | spec FR order | FR-015..017 are listed before FR-014 | Accepted (ids are stable; order is cosmetic) |
| D1 | Dependency | LOW | tasks | T008, T010, T012 need MG-3588 and MG-3590 merged | Stated in the Dependencies section |

**Coverage**: FR-001 T012; FR-002 T004; FR-003 T004, T005; FR-004 T004; FR-005 T004, T012; FR-006 T011; FR-007 T003; FR-008
T006, T008; FR-009 T008; FR-010 T006, T014; FR-011 T008; FR-012 T006, T007; FR-013 T006; FR-014 T016; FR-015 T006; FR-016
T004; FR-017 T010; SC-001 T005; SC-002 T013; SC-003 T007, T015; SC-004 T007; SC-005 T013.

**Constitution alignment**: none (verb layer Qt-free; workspace commits with base tokens; no silent fallback).

**Metrics**: 17 FR, 5 SC, 17 tasks, coverage 100%, critical 0, high 0, medium 4 (fixed), low 2.

**Next action**: ready for /speckit-implement once MG-3588 and MG-3590 land and the pinned gate is green.

## Re-run 2026-12-14 after Codex ruling 9ede3ea1b item 4

Edits applied: FR-018 (expand the chart and compare its events with the song's current events before an edit verb
sends; a difference refuses `ai.verb.chart_stale` naming lanes and bars; Ask sends the chart only when it matches,
otherwise the complete current notes as MGL text, read-only), a matching clarification bullet and edge case, the
contract's refusal list, and tasks T004/T005.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| S1 | Consistency | LOW | FR-016 vs FR-018 | FR-016 covers songs with no chart; FR-018 covers a chart that no longer matches; both send MGL for Ask | Consistent; no change |
| S2 | Scope | LOW | FR-018 | Reconciling manual edits back into the chart is excluded from D | Recorded as out of scope per the ruling ("reconcile or refuse explicitly": refuse chosen) |

Coverage: FR-018 → T004, T005 (and T013's GUI stale cases). Metrics after the re-run: 18 FR, 17 tasks, coverage 100%,
critical 0, high 0.
