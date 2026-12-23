# Specification Analysis Report: MG-4121

Read-only pass over spec.md, plan.md and tasks.md (and research, data model, contract). No file was changed by the analysis.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec §Edge Cases (engine stage only); tasks T006 | "A plan that fails only in the engine stage answers as today" has no task asserting it; T006 compares valid plans only | In T006 also compare one engine-stage-only plan (a bass register under an octave, as in tests/mgl/engine_preconditions_check.cpp) with `todaysLint`: same ok, errors and findings |
| U2 | Underspecification | MEDIUM | tasks T003 ("KEY X_MAJOR") | The bad key must parse and fail in validation, or the planted fault cannot show (a parse error is already not ok today). Validation reports a bad tonic as `mgl.sem.unknown_pitch_class` (src/mgl/semantic.cpp:213) and a bad mode as `mgl.sem.unknown_scale` (:201; fixture case `KEY D_LYDIAN_SHARP9`) | Use `KEY D_LYDIAN_SHARP9` (unknown scale) and assert the plan parses; keep X_MAJOR only if it parses |
| U3 | Underspecification | LOW | tasks T010 | The launcher's `--grant-merge` is described in docs/architecture/README.md:444, :612, not in docs/mcp | Name docs/architecture/README.md:612 in T010 |
| I1 | Inconsistency | LOW | research R1 vs tasks T004 | R1 says checkPlan "is what mgl.validate runs"; T004 passes `source` text. Both load text or JSON with `loadPlanSource`, the same loader as `parseAny` for text; JSON plans go through the same loader in both | No change; note in T004 that the same `source` string is passed |
| C1 | Coverage | LOW | spec §FR-006 | Schema unchanged has a task (T011, T012 catalogue hash) | none |

**Coverage Summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 | yes | T003, T004 | |
| FR-002 | yes | T003, T004, T005 | |
| FR-003 | yes | T006 | U1 for the engine-only edge case |
| FR-004 | yes | T008 | |
| FR-005 | yes | T007, T008 | |
| FR-006 | yes | T011, T012 | |
| SC-001 | yes | T003 | U2 |
| SC-002 | yes | T005 | |
| SC-003 | yes | T006 | |
| SC-004 | yes | T008 | |

**Constitution alignment**: no conflicts (I-VII as in plan.md). mg_core is not edited; the fix is in the MCP library and
the launcher.

**Unmapped tasks**: T001, T002 (setup and helpers), T009 (registration) serve all stories.

**Metrics**: 6 FR + 4 SC; 12 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next actions**: no critical issue. Apply U1-U3 in tasks.md (wording of T003, T006, T010) before implementing.
