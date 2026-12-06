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
- Governance and docs suite on the slot (`^(cli\.r6_journeys|governance\..*|docs\..*)$`, 213 tests): cli.r6_journeys
  passed; governance.r6_pin_manifest failed until the journey goldens (behaviour, property check cli.r6_journeys) and the
  MG-729 tamper placeholder (input) were classified and the manifest file list regenerated (now `pins: OK`);
  governance.r6_premerge_freshness failed one timing bound under the 8-job load and is handled by the flaky chore.

## Converge (2026-12-06)

Converged: FR-001..FR-008, SC-001..SC-004, US1/AC1-3, US2/AC1-2, US3/AC1-2 and the edge cases are met by
tests/journeys/r6/journeys.cmake, the goldens and the cli.r6_journeys registration; no tasks appended.
