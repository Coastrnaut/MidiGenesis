# Quickstart: MG-206 Harmony specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_harmony orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_harmony|core.orchestration_standalone"
```

Expected:

- Every chord and voicing check of `harmony_project.mgl` is linked to its bar (start tick / 384) and chord.
- A hand-built out-of-chord voicing is reported invalid naming the rule.
- With chord index 1 (bar 2) locked, no candidate changes harmony bar 2; candidates are distinct and deterministic.
- Approved proposals keep every locked chord, note and track and leave 100% valid voicings on the voice-leading track.
- A modulation to D major at harmony bar 3 appears as a key change after approval.
- Mock commentary is labelled as not a real model; invalid answers fall back offline.

Contract: [contracts/harmony-api.md](contracts/harmony-api.md).
