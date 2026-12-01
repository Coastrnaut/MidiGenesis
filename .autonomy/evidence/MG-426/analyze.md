# MG-426 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | FR-006 | Effect of the pitch-view flag while a pitched track is active is not stated | Flag is kept as view state and has no effect on pitched tracks (piano keys); test switching back to a drum track keeps pitch view |
| F1 | Inconsistency | LOW | FR-007 wording "names abbreviated never" | Awkward phrasing | Rows below the threshold are unlabelled; names are never truncated |
| C1 | Coverage | LOW | Edge "ghost note labels follow their own track's channel" | Not explicitly in a task | T014 wrapper decides per note's own track; T015 asserts a ghost drum note label |
| D1 | Dependency | LOW | T013 vs MG-425 | Bridge shape unknown until merge | Plan already allows the new ChannelAuditionOutput seam as fallback |

Coverage: FR-001 T003/T004/T005/T007; FR-002 T004/T009/T010; FR-003 T004/T007/T008; FR-004 T011/T015; FR-005 T010/T011/T015;
FR-006 T012/T015; FR-007 T004/T007/T008; FR-008 T013/T015; FR-009 T014/T015; FR-010 T015; NFR-001 T007/T010;
NFR-002 T015; NFR-003 T004 (layout signature takes only a Viewport). SC-001 T004/T005; SC-002 T004; SC-003 T004/T015; SC-004 T015.
Constitution: Qt-free core, test-first, view state only, no network: no conflicts.
Metrics: 14 requirements (10 FR + 3 NFR + 1 group of SC), 17 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.
Next: proceed to implement; U1 and F1 handled in the implementation and tests (no spec rewrite needed beyond a note).
