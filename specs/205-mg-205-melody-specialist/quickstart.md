# Quickstart: MG-205 Melody specialist

```powershell
cmake --build --preset windows-msvc-debug --target test_orch_melody orchestration_core_check
ctest --preset windows-msvc-debug -R "test_orch_melody|core.orchestration_standalone"
```

Expected:

- Hooks, arcs and contrasts satisfy their constraints in G major.
- Revising G4 B4 D5 C5 B4 A4 G4 F#4 keeps positions 3 and 5 and the 3-note head, ends on G, raises the apex above D5 and keeps leaps of at most 7 semitones.
- The infeasible cases are refused with reasons.
- Approved proposals change the HOOK theme to the candidate exactly while locked notes survive.
- A locked theme track refuses the proposal.
- Mock provider ideas are labelled as not coming from a real model.

Contract: [contracts/melody-api.md](contracts/melody-api.md).
