# Specification Analysis Report: MG-1140

Read-only cross-check of spec.md, plan.md, tasks.md (with research.md, data-model.md, contracts/) against the
constitution, 2026-12-10.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | ledger MG-1140 `spec_path` vs folder | The pending ledger names `specs/1140-mg-1140-listening-packet-b5-rev3`; the folder (per the brief) is `specs/1140-mg-1140-listening-packet`. | Lead aligns one of the two at bind (T001); no spec change. |
| I2 | Inconsistency | LOW | ledger scope "through libebur128 (MIT)" vs FR-012, research.md 4 | The ledger wording reads like linking libebur128; the spec uses only its published constants and formula (b5 §5.3, no code copied, no new third-party code). | Lead wording note on the ledger scope; spec stays. |
| U1 | Underspecification | MEDIUM | T004 | Pinning oracle values needs one draw_codes.py run outside CTest; who runs it (engineering at a named research commit, or research supplying the file) is a reversible default (Clarifications Q3). | Keep; record commit and script sha256 in the file. Research may instead supply the expectations file. |
| U2 | Underspecification | LOW | plan Performance Goals | "LUFS under 1 s per excerpt" and "10-20 min build" have no task measuring them. | Informational only (b5 §14 is a time plan, not an acceptance). |
| A1 | Ambiguity | LOW | Assumptions, FR-010 | The 15 ms fade-in length is still unverified against a primary source (rulings §66 G7). | Keep as stated; no change unless research rules. |
| C1 | Consistency | LOW | US6 (P2) in slices S4/S5 | Provenance tasks sit in P1 slices; harmless, as S5 needs the provenance file for the leak scan of S7. | None. |

Render path: every reference names MG-294 (FluidSynth) and MG-284 (oscillator); no MG-1102 reference remains.

**Coverage Summary**

| Requirement | Tasks | Notes |
|---|---|---|
| FR-001, FR-002 | T017, T019, T021 | refusals before reads |
| FR-003, FR-004 | T017, T019 | pool equality, input hash |
| FR-005..FR-008 | T003-T007 | oracle digests |
| FR-009, FR-010 | T012-T015, T024 | |
| FR-011, FR-011a | T017, T020, T023, T024 | |
| FR-012, FR-013 | T008, T009, T024 | |
| FR-014 | T012, T014, T024 | |
| FR-015..FR-019, FR-017a | T023-T026 | |
| FR-020, FR-021 | T032, T033 | |
| FR-022, FR-023 | T028-T030 | |
| FR-024, FR-025 | T020, T023, T036 | Qt-free, offline, determinism |
| FR-026 | all test tasks | planted fixtures only |
| SC-001..SC-006 | T005, T008, T032, T013, T023, T017/T018/T028 | |

**Constitution alignment**: no conflict (I native C++/CMake; II Qt-free seeded core; III FluidSynth by absolute path,
approved SoundFont, no download; V tests first per slice; VI counts only, no quality claim; VII source register T010).

**Unmapped tasks**: none (T001, T002, T035-T037 are setup and polish).

**Metrics**: 28 requirements (26 FR incl. FR-011a and FR-017a, plus 6 SC counted separately); 37 tasks; FR coverage
100%; ambiguities 1; duplications 0; critical 0.

**Next actions**: no CRITICAL or HIGH findings; implement may start after the bind (T001), with I1 and I2 settled by the
lead's ledger wording.
