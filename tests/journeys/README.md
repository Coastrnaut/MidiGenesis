# Scripted journeys (MG-683)

What this is: the scripted offline journeys through the built programs.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the journeys run on fresh
workspaces.

`journeys.cmake` runs the CTest `cli.r6_journeys`: two offline journeys through the built executables on fresh
workspaces under the test build folder.

- Command line (`midigenesis_ws`, `midigenesis`): brief main-01 (tests/fixtures/r6/main) through plan lint, plan apply,
  song.mid, adherence, originality screen (tests/fixtures/r6_screen/refs.json), reproduce, song.mgproj and the export
  report; then, on a second workspace, an offline compose, a promotion preview and the promotion into main.
- MCP (`midigenesis_ws_mcp` over stdio, four server runs): song.info, mgl.lint, plan.replay, song.compose_draft;
  song.info; song.promote preview; song.promote apply and song.info.

Each step becomes `<step> <field>=<value>` lines of deterministic fields (no revision or workspace ids, which carry
wall-clock time), compared with `r6/goldens/cli.txt` and `r6/goldens/mcp.txt`. The plan file's own sha256 depends on the
checkout's line endings and appears as `<plan-file-sha256>`. The run also checks 4 cross-path equalities, provider
calls 0, and self-tests the comparison with one planted golden change. Transcripts: `<work>/cli-transcript.txt` and
`<work>/mcp-transcript.txt`.

Update the goldens only after an intended product change, then review the diff:

```text
cmake -DWS=<bin>/midigenesis_ws.exe -DMCP=<bin>/midigenesis_ws_mcp.exe -DLEGACY=<bin>/midigenesis.exe -DREPO=<repo> -DWORK=<dir> -DUPDATE_GOLDENS=ON -P tests/journeys/journeys.cmake
```

`r6/goldens/cli.txt` and `r6/goldens/mcp.txt` keep that path because `tests/fixtures/pins-manifest.json` and `.gitattributes`
name it.
