# Implementation Plan: Round 5 scripted journeys

**Branch**: `641-mg-641-round-5-scripted-journeys` (slot branch `feat/mg-641-scripted-journeys`) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/641-mg-641-round-5-scripted-journeys/spec.md`

## Summary

Add the Round 5 journey suite: one Qt-free journey program that walks five journeys stage by stage through the
product's public surfaces (song planner, AI song flow helper, MCP protocol handler with the product tool registry,
workspace service, independent critic, album service), with every model reply coming from a labelled scripted mock
provider; one process-level journey through the real `midigenesis_ws` executable (album sequencing and export); one
build-independent oracle checker with a negative self-test. Each journey builds a canonical record (stages, steps,
statuses, codes, request counts, mock labels, content hashes, rounded metrics) and compares it with a committed oracle
under tests/fixtures/round5_journeys/; `--write-oracles` regenerates them. No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 standard library for the process journey and oracle checker

**Primary Dependencies**: mg_mcp (McpServer, builtin registry, song workspace tools) and mg_core (orchestration
planner, critic, prompt kit, album, album metrics, workspace service, memory store); `midigenesis_ws` executable (Qt
preset only)

**Storage**: in-memory workspace store (Qt-free journeys); temporary folders for the MCP session root and the CLI
workspace (removed after each run); committed oracle JSON files

**Testing**: CTest: `core.round5_journeys` (mg_core_tests runner, every preset), `workspace.round5_cli_journey`
(Release/full preset, serial), `docs.round5_journey_oracles` and `docs.round5_journey_oracles_negative`
(build-independent)

**Target Platform**: Windows x64, native

**Project Type**: test suite over an existing desktop/CLI product

**Performance Goals**: whole Qt-free suite < 60 s; process journey < 120 s

**Constraints**: offline, no provider contact, no spend; mocks labelled; deterministic records; no shared-file edit
except one include line in tests/CMakeLists.txt

**Scale/Scope**: 5 in-process journeys + 1 process journey, about 50 recorded steps

## Constitution Check

- I Native Windows toolchain: C++20/MSVC/CMake, Python only as a test driver (as existing album_cli_check.py). PASS
- II Local-first, offline, deterministic core: Qt-free program links mg_mcp/mg_core only; no network; fixed seeds,
  fixed clocks, deterministic id generator where the API takes one; ids/time never recorded. PASS
- III Optional integrations safe: only ScriptedModelProvider (isMock true); no provider constructed from config. PASS
- IV Verified MIDI correctness: exported SMF parsed back (`midi::readSmf`) and hashed. PASS
- V Test-first: red phase recorded (program and checker before oracles exist: missing-oracle failure). PASS
- VI Honest quality, no unsupported claims: records are `evidence_class: scripted-mock`, `counts_as_real: false`;
  metrics recorded as measurements, no quality judgement. PASS
- VII Provenance/privacy/license: original project-authored fixtures; no user paths in records; MIT unchanged. PASS
- Studio 2.0 durable composition and human control: every musical change goes through the workspace service or the MCP
  candidate path; person approvals are labelled test simulations through the person's service API. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/641-mg-641-round-5-scripted-journeys/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/round5-journeys.md
└── checklists/requirements.md, checklists/journeys.md
```

### Source Code (repository root)

```text
tests/
├── CMakeLists.txt                         # + one include line (round5_journeys.cmake)
├── round5_journeys.cmake                  # new: registers the four tests
├── core_standalone/round5_journeys_check.cpp   # new: Qt-free journey program (5 journeys)
├── scripts/round5_cli_journey.py          # new: process journey over midigenesis_ws
├── scripts/round5_journey_oracles.py      # new: build-independent oracle checker (+ --self-test)
└── fixtures/round5_journeys/
    ├── inputs/                            # brief, mock replies (MGL, critic diff JSON), agent texts
    └── oracles/                           # <journey>.json, committed expected records
.autonomy/evidence/MG-641/                 # red phase, build and test logs, source revision
```

**Structure Decision**: tests-only feature; reuses the MG-626/627 in-process MCP harness pattern (JSON-RPC messages to
`McpServer::handle`) and the MG-629 process pattern (album_cli_check.py), so no product file changes.

## Design

### Journeys (stages covered)

| id | story | surfaces | stages |
|----|-------|----------|--------|
| `song_claude_mock` | US1 | planner, flow helper, MCP, critic, workspace service | brief_to_plan, lint, compile, metrics, critique, revision, export (before/after metric via evaluate.metrics; see contract note) |
| `song_local_refused_repair` | US4 | planner (local mock), MCP | brief_to_plan, lint, compile |
| `provider_failure_offline` | US4 | planner (failing mock, offline fallback), MCP | brief_to_plan, compile, metrics |
| `mcp_agent_song` | US3 | MCP (scripted mock client), workspace service | lint, compile, metrics, critique, revision, export |
| `album_sequence_export` | US2 | MCP lint, album service, workspace service | lint, compile, album_sequencing, metrics, export |
| `cli_album_process` | US2 (FR-012) | `midigenesis_ws` executable | compile, album_sequencing, metrics, export |

### Interfaces (exact)

- `round5_journeys_check <fixtures/round5_journeys> [--write-oracles DIR] [--actual-dir DIR] [--only ID]`
  (runner `mg_core_tests`). Exit 0 and `round5_journeys_check: OK journeys=5 steps=N` when all pass; exit 1 with
  `FAIL <journey> step <name>: ...` or `ORACLE <journey>: <path>: expected <x> actual <y>` lines and
  `regenerate: <command>`; exit 2 usage.
- `round5_cli_journey.py WS_EXE FIXTURES WORK [--write-oracles DIR]` prints `round5_cli_journey: OK`.
- `round5_journey_oracles.py [--self-test]` prints `round5 journey oracles: OK journeys=6 stages=8` or the defects;
  self-test prints `round5 journey oracles selftest: all N defects detected`.

### Transaction and thread boundaries

Single-threaded. Each journey owns one `MemoryWorkspaceStore` + `WorkspaceService`, one MCP server and one temporary
session root. Writes happen only through: SongSessionPlanner (plan events), `mgl.compile_candidate` (agent draft
candidate), `acceptStoredCandidate` through the person's DocumentBridge (labelled simulation), AlbumService
(`commit`, `addTrack`). Every refusal step asserts the store revision/album token is unchanged afterwards.

### Fixture and oracle

Inputs are project-authored MGL plans and mock reply files (no copied music). Oracles are canonical JSON
(sorted keys, 2-space indent, LF, trailing newline), one per journey. Floats rounded to 4 decimals at record time.

### Negative, security and accessibility tests

- Negative: lint error repaired; export before approval refused; stale token refused; stale album token refused;
  provider failure not resent; invalid replies refused with text kept; mocked reply count never exceeded.
- Security/privacy: every MCP call argument checked for path-like values; records scanned for user-profile paths and
  key-shaped text by the oracle checker; no network (no network-capable code linked; mocks only).
- Accessibility: not applicable to a headless test suite (no UI is added); recorded as N/A in the checklist.

### Divergence and extension

MG-640 (predecessor) not started; MG-620/621/628/632..639 not merged. Engine, prompt or metric changes in those
features change hashes or values; they regenerate the affected oracle in their own commit. Extension points: a step
function per stage per journey, the `stages` list, and a new journey added to the journey table and the checker's
expected list (see contract).

## Complexity Tracking

None.
