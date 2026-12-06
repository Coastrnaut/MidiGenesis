# Implementation Plan: Round 6 scripted journeys

**Branch**: `feat/mg-683-729-journeys-fingerprints` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/683-mg-683-round-6-scripted-journeys/spec.md` (MG-683, R6-059)

## Summary

One CMake script test, `cli.r6_journeys` (tests/journeys/r6/journeys.cmake), drives the built `midigenesis_ws`,
`midigenesis_ws_mcp` and `midigenesis` executables offline through two journeys on fresh workspaces under the test
build folder: the command-line journey (brief main-01 to plan, song, adherence, screen, reproduce, export report; then
an offline-composed draft promoted into main on a second workspace) and the MCP journey (song.info, mgl.lint,
plan.replay, song.compose_draft, song.promote preview and apply, song.info, over stdio in four server runs). Each step
is reduced to a line summary of deterministic fields and compared with the committed goldens
tests/journeys/r6/goldens/{cli,mcp}.txt; cross-path equalities (replay hashes, composed draft hash, promoted main hash) and provider calls 0
are asserted; a planted golden change is rejected on every run. The run writes journey transcripts as evidence. Tests
only: no src/ change.

## Technical Context

**Language/Version**: CMake 3.28+ script mode (`cmake -P`), `string(JSON)` for the envelopes

**Primary Dependencies**: built `midigenesis_ws` (studio command family, create, compose), `midigenesis_ws_mcp` (stdio MCP server), `midigenesis` (legacy `export` with export_report.json, MG-648); fixtures tests/fixtures/r6/main (R6-004 briefs: main-01 brief, targets sidecar, MGL plan) and tests/fixtures/r6_screen/refs.json (MG-669 labelled references)

**Storage**: work folder `<build>/tests/r6_journeys/` (emptied per run): workspaces, MCP request/response files, `cli-transcript.txt`, `mcp-transcript.txt`

**Testing**: CTest `cli.r6_journeys` (PASS `r6_journeys: OK`, TIMEOUT 600, Qt bin on PATH as the other studio CLI tests)

**Target Platform**: Windows x64 Release build tree

**Project Type**: integration test

**Performance Goals**: under 120 s unloaded (compose of one draft dominates)

**Constraints**: offline; fresh workspaces; one fixed clock per writing step (event ids must not collide); no wall-clock ids compared; no Python (owner C++/CMake-first rule; tests/journeys/ is not an allowed Python place)

**Scale/Scope**: one script (~250 lines), two golden files, one registration

## Constitution Check

- I Native Windows toolchain: CMake script only. PASS.
- II Offline deterministic core: no src/ change; journeys select no provider and assert provider calls 0. PASS.
- III Modular engines: drives the product only through its CLIs and MCP server. PASS.
- IV MIDI correctness and locks: exercised (plan apply against the reviewed head, promotion against the reviewed main head). PASS.
- V Test-first: `cli.r6_journeys` written before any golden is accepted; planted self-test. PASS.
- VI Honest claims: goldens hold measured summaries only; no listening claims. PASS.
- VII Provenance, privacy: transcripts hold no home paths beyond the build folder; no credentials. PASS.

Post-design re-check: PASS.

## Design

### Command-line journey (golden cli.txt)

Workspace A (`create A --title J1`), fixed seed 20261203, clock `2026-01-01T00:00:SSZ` with SS rising per step:

| Step | Command | Summary fields |
|---|---|---|
| a-create | `create A` | exit |
| a-info | `studio info` | exit ok content_hash (head revision read, not compared) |
| a-plan-lint | `studio plan lint --mgl main-01.mgl` | exit ok |
| a-plan-apply | `studio plan apply --mgl main-01.mgl --base-revision HEAD` | exit ok content_hash music_hash plan_state |
| a-song-mid | `studio snapshot --out song.mid` | exit ok score_hash notes tracks |
| a-adherence | `studio adherence --plan main-01.mgl --brief main-01.targets.json` | exit ok outcome failed_fields count |
| a-screen | `studio screen --references refs.json` | exit ok outcome |
| a-reproduce | `studio reproduce` (stored plan) | exit ok outcome plan_sha256 smf_sha256 |
| a-song-mgproj | `studio snapshot --out song.mgproj` | exit ok |
| a-export-report | `midigenesis export song.mgproj --dir OUT --name song --no-audio` | exit, report items count, report exists |

Workspace B (`create B --title J2`):

| Step | Command | Summary fields |
|---|---|---|
| b-create | `create B` | exit |
| b-compose | `compose B --seed 7 --rounds 0 --json` | exit ok main_unchanged provider_calls proposal hash |
| b-branches | `studio branch list` | exit ok (proposal branch head read) |
| b-info | `studio info` | exit ok content_hash (main head read) |
| b-promote-preview | `studio branch promote --candidate REV --hash H --promote --branch main --base-revision MAIN --dry-run` | exit ok |
| b-promote | same without `--dry-run` | exit ok |
| b-info-after | `studio info` | exit ok content_hash (asserted equal to the envelope hash the preview predicted) |

### MCP journey (golden mcp.txt)

Workspace C, server `midigenesis_ws_mcp --workspace C --grant-propose --grant-merge main`, requests as fixed JSON-lines
files (initialize, notifications/initialized, tools/call ...), one server run per phase:

| Phase | Tool calls (step names) | Summary fields |
|---|---|---|
| 1 | m-info `song.info`; m-lint `mgl.lint`; m-replay `plan.replay` (seed 20261203); m-compose `song.compose_draft` (seed 7, critique_rounds 0) | isError; errors; outcome plan_sha256 smf_sha256; proposal_hash provider_calls |
| 2 | m-branches `song.info` | isError (proposal head and main head read) |
| 3 | m-promote-preview `song.promote` (apply false) | isError applied operation candidate.hash target.branch target.token conflicts.count |
| 4 | m-promote `song.promote` (apply true, base_revision = the preview's target token); m-info-after `song.info` | isError applied result.envelope_hash result.score_hash; main head changed |

Cross-path assertions (4): m-replay smf_sha256 equals a-reproduce's; m-replay plan_sha256 equals the plan file's sha256
(a-reproduce reports the stored plan's own hash); m-compose proposal_hash equals b-compose's; m-promote envelope hash
equals b-info-after's main content hash. Every reported provider_calls is 0. The step m-create (workspace creation)
opens the MCP journey.

### Goldens and update path

Golden line format: `<step> <field>=<value>` (one line per field, in step order). The script builds the same lines from
the run and compares line by line; the first difference fails as `journey <j> step <s> field <f>: got <x>, golden <y>`.
`-DUPDATE_GOLDENS=ON` (direct `cmake -P` run only) rewrites both files and prints `goldens updated`; the CTest
registration never passes it. Self-test: one planted changed value in a copy of the cli golden must be reported.

### Evidence

`cli-transcript.txt` and `mcp-transcript.txt` in the work folder: per step the command (paths relative to the work
folder or repository), the exit code and the summary lines.

## Project Structure

```text
tests/journeys/r6/journeys.cmake      # the two journeys, the comparison and the self-test
tests/journeys/r6/goldens/cli.txt     # command-line journey golden
tests/journeys/r6/goldens/mcp.txt     # MCP journey golden
tests/journeys/r6/README.md           # what runs, the update switch
tests/cli/CMakeLists.txt              # registration of cli.r6_journeys
```

## Complexity Tracking

None.
