# Quickstart: MG-4156

After the build (only the test targets of this branch):

```powershell
ctest --preset agent-ninja-release -R "^ws\.mg4156_|^backlog\.cap_0534\.ac02_" --output-on-failure
```

Expected:
- `ws.mg4156_stale_tempo`: prints the planted fault line "PF-1 today's rule: tempo at bar 1 refused as meter (caught)"
  and ends `mg4156_stale_tempo_check: OK`.
- `backlog.cap_0534.ac02_stale_candidate_check`: OK with the changed tempo-inside-the-bars line.
- `backlog.cap_0534.ac02_stale_proposal_merged_when_asked`: OK, including the tempo merge, the tempo clash and "skipped".

By hand (any project with a staged proposal P made on revision A): change the tempo in the studio, then
`midigenesis_ws studio proposals accept P --base A --merge-stale --project <p>` merges P and keeps the new tempo.
