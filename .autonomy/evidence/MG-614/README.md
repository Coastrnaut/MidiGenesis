# MG-614 evidence: specialist roles in the AI song flow

- Source: feat/mg-614-specialist-roles, based on main 37ce0575, then main d967bd4b merged (Round 5 ledger). Warm slot 2.
- Provider: scripted mock providers only (protocol tests, not a real model). No network, no spend. **No benefit is
  claimed**: whether the specialists improve songs needs a real run under a new owner cap and blind listening.

## Test-first
- `red-phase.log`: `core.specialist_roles` built against a stub module and failing (assignments, guard facts, staged
  counts, run-log line all missing) before the implementation.

## Results (Release + Qt-free core Release; no Debug build, per the agent rules)
- Release build: exit 0, /W4 /WX clean. Core Release build: exit 0.
- `ctest-release-targeted.log`: 55/55 passed (core.specialist_roles, core.role_tool_use, test_orch_coordination,
  test_ai_song_flow, core.ai_song_flow, test_composer_resume_run, composer/journeys suites, usability.task_success_smoke
  (<= 32 calls oracle), role catalog, full song, agentviz).
- `ctest-core-release.log`: 17/17 passed (Qt-free core preset, includes core.specialist_roles).
- `mock-run-summary.txt`: mocked AI song run (five-track, three-section plan; tool-capable scripted mock; 32-call budget):
  25 provider calls, 24 of 24 planned bars, each specialist staged 1 proposal (form, melody, bass, rhythm, orchestrator),
  music_theorist 1, the analysts and critic 0 (they never propose); the six provider-using coordinator roles and the
  revision specialist each started once; nothing applied without approval.
- `ctest-governance-docs.log`: 98 of 103 passed. The 5 failures (governance.ledger_validator,
  round3_migration_negative, round4_migration_negative, ledger_extend_negative, handoff_negative) come from the Round 5
  ledger extension on main d967bd4b (e.g. test_ledger.py expects the ledger to end at MG-611); they touch no MG-614 file.

## Limitations
- Mock provider only; real Claude/Qwen behaviour with the specialists is not measured.
- Guard facts are the P0/P1 guard set measured per track (labelled "guards, not quality judgements").
- The rhythm/percussion slot is `rhythm_specialist` and the form/genre slot is `form_specialist` (task-plan roles);
  `percussion_specialist` and `genre_specialist` stay outside the flow.
