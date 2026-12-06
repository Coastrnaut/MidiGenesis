# Quickstart: MG-683

Through the build token, from the slot root:

```text
ctest --preset agent-ninja-release -R "^cli\.r6_journeys$"
```

Expected: `r6_journeys: OK (...)`; transcripts in build/windows-msvc-ninja/tests/r6_journeys/{cli,mcp}-transcript.txt.

Update the goldens after an intended product change (review the diff before committing):

```text
cmake -DWS=... -DMCP=... -DLEGACY=... -DREPO=. -DWORK=out/r6-journeys -DUPDATE_GOLDENS=ON -P tests/journeys/r6/journeys.cmake
```

## Evidence (2026-12-06, slot build)

- Before goldens existed the test failed with `golden cli.txt is missing` and `golden mcp.txt is missing` (test-first).
- `-DUPDATE_GOLDENS=ON` wrote both goldens; every line was reviewed: all exits 0, adherence `pass` with 0 failed fields,
  screen `clear`, reproduce `reproduced`, export report 4 items (1 percussion track, 3 velocity drops), compose and
  compose_draft provider calls 0, the promotion preview applied nothing, the apply changed main.
- Run without the switch (direct and through CTest): `r6_journeys: OK (cli 17 steps, mcp 9 steps, cross-path 4/4,
  provider calls 0 in 2/2 reports, self-test 1/1 planted rejected)`, about 8 s.
- The goldens are line-ending independent: a CRLF copy of main-01.mgl gives the same plan apply content hash, reproduce
  hashes and song.mgproj hash; only the plan file's own sha256 changes, held as `<plan-file-sha256>`.
- Transcripts carry no home path (paths shown as `<work>`, `<repo>`, `<bin>`).
