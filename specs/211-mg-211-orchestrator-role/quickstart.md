# Quickstart: MG-211 Orchestrator role

```powershell
cmake --build --preset windows-msvc-release --target test_orch_orchestrator orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_orchestrator|core.orchestration_standalone"
```

Expected:

- On hand-built scores, each of these is reported in its bar or section:
  - a violin note below 55
  - three notes at once on a synth lead
  - a staccato pad
  - three active lead tracks
  - a pad at the lead's register
  - an octave doubling (informational)
  - a section with no foreground (informational)

  A balanced arrangement has no warnings.
- Instruments are resolved in this order: the plan instrument (with a matching program), then the program within
  the role, then the role default. Drums are in the rhythm layer.
- The tests check each returned candidate with their own oracle, which recounts range, polyphony, masking and
  doubling for the track in the section; each candidate passes all four. A violin recolouring sets program 40 and
  keeps notes in 55..103. A trumpet for a strings track returns `orch.orc.bad_request`.
- Foreground counts are unchanged.
- Locks and proposals behave as for the other specialists, and the mock commentary is labelled.

Contract: [contracts/orchestrator-api.md](contracts/orchestrator-api.md).
