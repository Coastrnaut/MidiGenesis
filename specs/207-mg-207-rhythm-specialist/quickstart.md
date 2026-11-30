# Quickstart: MG-207 Rhythm specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_rhythm orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_rhythm|core.orchestration_standalone"
```

Expected:

- Grid weights equal the hand-written tables for 4/4, 3/4, 6/8 and 7/8; a meter change is analysed bar by bar.
- An off-beat lead is more syncopated than an on-beat drum track and never coincides with it; accents on a weak beat
  and a two-track unison are reported with bar, track and section.
- In each meter fixture the candidates are deterministic, lie inside the section, sit >= 95% on the grid and differ
  pairwise by at least 0.2.
- Locked tracks and sections are refused, and locked notes survive; an approved proposal equals its dry run.
- Mock commentary is labelled as not a real model.

Contract: [contracts/rhythm-api.md](contracts/rhythm-api.md).
