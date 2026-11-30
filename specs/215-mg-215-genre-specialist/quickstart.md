# Quickstart: MG-215 Genre specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_genre orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_genre|core.orchestration_standalone"
```

Expected:

- The 100 BPM C-major fixture reviewed against `house`: tempo missed (118..128), meter met, key mode missed, roles
  chords and pad missed, drums and bass met, engine targets for BASS and DRUMS, groove metric targets of the `house`
  style; each status equals an independent recount.
- A piece composed from a catalog profile ranks that profile at the top score; a `genre` intent constraint selects its
  profile; an unknown one is reported and ignored.
- A hard tempo constraint of 100 makes tempo excepted (origin intent, reason naming the constraint); a request
  exception without a reason is refused; one naming no target is reported unused.
- The tempo candidate keeps every note and moves the tempo to 118; engine candidates switch one track each; excepted
  targets and locked tracks are listed in `dropped`, never adapted.
- "in the style of ..." and "sounds like ..." hints are refused; mock commentary is labelled.

Contract: [contracts/genre-api.md](contracts/genre-api.md).
