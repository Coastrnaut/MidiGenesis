# Quickstart: MG-216 Independent critic

```powershell
cmake --build --preset windows-msvc-release --target test_orch_critic orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_critic|core.orchestration_standalone"
```

Expected:

- The hand-built leap bar (eight eighth notes per bar) is flagged at bar 5 only, below its typical value, with eight supporting notes and the
  melody specialist as suggested role; an independent recount agrees.
- Every finding on the MGL fixture carries all structured fields and a registered role; findings are ordered by
  severity and bounded.
- A harmony metric on a chordless score is listed as unknown; bad options and an empty score are refused.
- No output passes the listening-claim detector; a mock commentary claiming listening falls back to offline.
- The critique after an approved change with a marker rationale equals the critique of the same score in a fresh
  snapshot; explicit context changes no finding; locked material is marked; the MG-281 conversion validates.

Contract: [contracts/critic-api.md](contracts/critic-api.md).
