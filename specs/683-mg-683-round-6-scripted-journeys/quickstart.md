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
