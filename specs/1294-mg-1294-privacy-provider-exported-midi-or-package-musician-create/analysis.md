# Analysis: MG-1294 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| F1 | Inconsistency | MEDIUM | spec.md Clarifications ("playable"), research.md R5 | The spec subtracted `overlap_rewrites` from the expected note count; research said rewrites never remove notes. | One rule everywhere: equal to `notes` when no rewrite, at least `notes - overlap_rewrites` otherwise (spec, research, data-model, T002). Fixed. |
| F2 | Coverage | LOW | spec.md SC-004, tasks.md | The 2-minute bound had no task. | SC-004 now says the duration is printed; T011 prints it (reported, not asserted, as for MG-1296's frame target). Fixed. |
| F3 | Underspecification | LOW | tasks.md T003 | The cloud grant is written through `mg::qt::ConsentStore`; the exact grant call is chosen at implement time from that class (the `studio consent show` output lists its provider grants). | Kept; the mock grant through the CLI is the fixed part, and the check does not depend on the grant succeeding (offline mode covers no grant). No change. |

Coverage: FR-001 T005-T007; FR-002 T002, T005; FR-003 T002, T008; FR-004 T009-T011; FR-005 T004 (MG_NO_LIVE_CALLS), T009 (127.0.0.1 only); FR-006 T008; FR-007 T013 (no interface change; no product file in any task); FR-008 T004; FR-009 T003. SC-001 T005-T007, SC-002 T009-T011/T015, SC-003 T005, SC-004 T011.

Constitution: no conflict (no core change, no network beyond loopback, no resend, fake key only).

Metrics: 9 FR, 4 SC, 15 tasks, coverage 100%, 0 critical, 0 high, 1 medium (fixed), 2 low (1 fixed, 1 kept).
