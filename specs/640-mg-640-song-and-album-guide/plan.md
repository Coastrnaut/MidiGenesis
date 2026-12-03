# Implementation Plan: Song and album guide (MG-640)

**Branch**: `feat/mg-640-song-album-guide` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Write `docs/guides/song-and-album.md`, one user guide chapter that walks the production strategy's song stages
(S0-S8 with the S1.5 lint) and the album workflow with the commands, studio actions and MCP tools that exist on main
today, states the budget, consent and listening rules, and lists pending Round 5 features as not yet available. A new
standard-library checker `scripts/song_album_guide_check.py` verifies the chapter against the live catalogues of the
Release build (CLI usage texts, MCP `tools/list` of both servers, metric catalogue, preset list), regenerates or checks
a generated reference block, and has a `--self-test` that seeds one defect per class. Two CTest tests,
`docs.song_album_guide_mg640` and `docs.song_album_guide_negative`, run it. No product code changes.

## Technical Context

**Language/Version**: Markdown (guide); Python 3 standard library (checker, `python -I`); CMake test registration.
**Primary Dependencies**: the built product tools `midigenesis`, `midigenesis_ws`, `midigenesis_mcp`,
`midigenesis_ws_mcp`, and the metric tool program in `mg_core_tests` (`metric_tool write-docs`).
**Storage**: none (reads files and process output only; temporary directories for tool runs).
**Testing**: CTest `docs.*` (Release suite); existing `docs.check` also scans the new page (links, mg-verify blocks).
**Target Platform**: Windows x64, Release build tree.
**Project Type**: documentation plus a verification script.
**Performance Goals**: checker under 120 s (about 12 short tool runs).
**Constraints**: no network, no provider, no key files; `midigenesis_ws` and the ws MCP need Qt on PATH (same
environment as `docs.check`); the Qt-free core preset has no `midigenesis_ws`, so the tests register only when the
targets exist.
**Scale/Scope**: one page (~250 lines), one script (~500 lines), one cmake include.

## Constitution Check

- I Native Windows toolchain: unchanged; registration in CMake only. PASS
- II Local-first/offline core: no core change; checker offline. PASS
- III Optional integrations: the guide describes Claude/Qwen as opt-in with consent; no new integration. PASS
- IV MIDI correctness: not touched. PASS
- V Test-first: red-phase log of the checker against the absent/incomplete page before writing it. PASS
- VI Honest quality, no unsupported claims: quality-claim denylist enforced by the checker; metrics labelled guards;
  budget numbers labelled estimates. PASS
- VII Provenance/privacy/license: cites lab docs by path; no copied music; no key text. PASS
- Studio 2.0 durability/human control: described, not changed (approvals, stale refusal, no automatic resend). PASS

Re-check after design: unchanged, PASS.

## Design

### Checker interface (contract: [contracts/guide-check.md](contracts/guide-check.md))

```text
python -I scripts/song_album_guide_check.py --midigenesis EXE --ws EXE --mcp EXE --ws-mcp EXE
        --metric-tool EXE [--program metric_tool] [--root DIR] [--guide PATH] [--write]
python -I scripts/song_album_guide_check.py --self-test [same tool arguments]
```

Steps:
1. Collect live catalogues (each tool run in a fresh temp directory, timeout 120 s, stdin closed):
   - usage texts: `midigenesis` (no args), `midigenesis mgl`, `midigenesis judge`, `midigenesis listen`,
     `midigenesis_ws` (no args), `midigenesis_ws album`, `midigenesis_mcp --help`, `midigenesis_ws_mcp --help`;
     they are combined into a map tool -> sub-command -> option set by parsing `usage` lines;
   - MCP tools: `initialize` + `tools/list` over stdio for both servers (with pagination), name -> description;
     the ws server is opened on a fresh `midigenesis_ws create` workspace;
   - metrics: `metric_tool write-docs TMP` -> `metric-registry.json` id -> name/kind;
   - presets: `midigenesis presets` id list.
2. Parse the guide: code spans and `$ ` lines outside the generated block.
   - A command span starts with a product tool name; its first non-option words are the sub-command path; every
     `--option` must be in the usage set of that path (UNKNOWN-COMMAND / UNKNOWN-OPTION).
   - An MCP tool span matches `[a-z]+(_[a-z0-9]+)+` or `group.name` and is checked against both lists
     (UNKNOWN-TOOL); spans of metric form `family.name` whose family is a metric family go to the metric check
     (UNKNOWN-METRIC); spans following the word "preset" go to the preset check (UNKNOWN-PRESET).
   - Disambiguation rule: a span is a tool if it is in either MCP list; otherwise a span with a dot whose prefix is a
     known metric family is a metric; otherwise a snake_case span inside an "MCP" step line is a tool claim.
3. Steps: every `### ` heading under `## One song` and `## An album` must contain at least one verified command or
   tool (STEP-NO-COMMAND).
4. Policy: a fixed set of required phrases (POLICY-MISSING) and a denylist of quality claims (QUALITY-CLAIM).
5. Pending: the IDs MG-633, MG-636, MG-637, MG-638, MG-641, MG-642 only in `## Not yet available`
   (PENDING-OUTSIDE).
6. Generated block between markers: rendered from the names found in step 2 with live descriptions; mismatch ->
   GENERATED-STALE (`--write` rewrites it).
7. Output one line per defect `<CLASS> <file>:<line> <detail>`, then
   `song album guide: N steps, C commands, T tools, M metrics, P presets checked; D defects`; exit 0/1/2.

### Self-test

Copies the guide to a temp root, applies one mutation per class (unknown command, unknown option, unknown tool,
unknown metric, unknown preset, step without command, missing policy phrase, quality claim, pending outside, stale
generated block) and asserts each class is reported; prints `song album guide selftest: all N defects detected`.
It also asserts the clean copy has 0 defects.

### Registration

`tests/round5_song_album_guide.cmake`, included from `tests/CMakeLists.txt` next to the other Round 5 includes, only
`if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp)`; environment PATH/QT_PLUGIN_PATH as `docs.check`.
Minimal shared-file edit: one `include(...)` line.

### Guide outline

1. Purpose and the three rules (LLMs plan, engines and compiler write notes, tools measure; metrics are guards; the
   owner's blind listening judges)
2. Before you start: offline default, consent, budget and cap, no silent fallback, no automatic resend
3. Who does what (Claude, Qwen, offline, you)
4. One song: S0 brief and spec; S1 plan with hook; S1.5 lint; S3 compile; S4 measure; S5 critique; S6 revise;
   S7 select (judge, blind listening); S8 export
5. An album: bible; track list and arc; per-track production; album checks; album listening; export
6. Claude Code over MCP
7. Budget estimates (labelled estimates, MG-642 blocked on a cap)
8. Not yet available
9. Reference (generated)
10. Related

### No thread/transaction/migration impact

Documentation only; no data migration, no workspace transaction. The guide describes existing durable behaviour.

## Project Structure

### Documentation (this feature)

```text
specs/640-mg-640-song-and-album-guide/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/guide-check.md
└── checklists/requirements.md, guide.md
```

### Source Code (repository root)

```text
docs/guides/song-and-album.md               new chapter
scripts/song_album_guide_check.py           new checker (+ --self-test)
tests/round5_song_album_guide.cmake         new CTest registration
tests/CMakeLists.txt                        one include line
.autonomy/evidence/MG-640/                  red/green logs
```

**Structure Decision**: follow the docs-checker pattern of `docs_check.py` (tool-driven) and `panel_reference.py`
(generated block plus self-test).

## Complexity Tracking

None.
