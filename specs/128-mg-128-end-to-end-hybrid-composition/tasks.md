# Tasks: MG-128 End-to-end hybrid composition

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-128/`.

- [x] T001 Write tests in tests/qt/test_llm_client.cpp (red: none: no new code)
- [x] T002 Record blocked status with fallback evidence
- [x] T003 Green; gate Debug/Release; record evidence

## Phase 2: Real local run (2026-11-30)

- [x] T004 Harness `tests/tools/hybrid_run` (lib `hybrid_run_lib`): model listing via the guarded transport, settings path, structured plan with repair and offline fallback, baseline composition, conformance metrics, evidence JSON/markdown/MIDI; loopback only; not in CTest
- [x] T005 Test `tests/qt/test_hybrid_run.cpp` against the 127.0.0.1 mock: evidence writer/parser round trip, usage and reasoning-token capture, no reasoning text stored, repair then fallback, unlisted model blocked, non-loopback refused
- [x] T006 Rerun guide in `docs/guides/provider-operations.md` ("Real local run: end-to-end hybrid composition (MG-128)")
- [x] T007 Real run with `qwen/qwen3.8-27b` on LM Studio 127.0.0.1:1234; evidence in `.autonomy/evidence/MG-128/real-run/20261130T180734Z/` (3/3 fell back offline: semantic rejection of invented engine ids; finding recorded there)
- [x] T008 Rerun after the MG-173 engine-catalogue amendment (same model, briefs, seeds, settings; revision `4c9adc3`); evidence in `.autonomy/evidence/MG-128/real-run/20261130T190306Z/` (3/3 accepted on the first attempt, no repair; before/after comparison in `owner-approval-and-findings.md`)

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
