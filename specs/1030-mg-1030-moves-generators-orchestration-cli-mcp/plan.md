# Implementation Plan: Moves of generators, orchestration, cli and mcp, and the beginner walkthrough (MG-1030)

**Branch**: `round8/mg-1028-1030-split` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1030-mg-1030-moves-generators-orchestration-cli-mcp/spec.md`

## Summary

Same method as MG-1029 (its checks, move-map format, byte proof and baseline are reused unchanged; research R1-R3 of
MG-1029 apply). Prerequisite: MG-1029 implemented and committed on this branch. Steps, each its own commit:

1. Baseline: reuse MG-1029's after-state as the before-state of this feature (programs copied to
   `C:\GIT\MidiGenesis-tmp\mg-1028-1030-split\before-1030\`, manifest, `ninja -t commands`, member lists of mg_core,
   mg_mcp and mg_studio_cli, baseline record).
2. Checks: extend MG-1029's `tests/governance/r8/source_paths.cmake` scan to `src/(generators|orchestration|cli|mcp)/`
   (the subsystem list becomes a parameter with these 8 names; self-test unchanged plus one planted cli path); green at
   that point. The module edge table needs no change (it already covers every subsystem).
3. Units (S6): generators and orchestration leave the plain module glob and become OBJECT units placed at their old
   position in mg_core, as in MG-1029 step 3. Byte proof.
4. Moves: one pure `git mv` commit for the move map in [data-model.md](data-model.md); then the CMake source lists:
   generators/orchestration units glob their listed subfolders and sort by file name; mg_mcp globs `mcp/*.cpp`,
   `mcp/tools/*.cpp`, `mcp/protocol/*.cpp` explicitly (never `mcp/studio`), sorted by file name;
   `studio_sources.cmake` moves to `src/cli/studio/` with its globs adjusted to the new folder and `../../mcp/studio`,
   the host main exclusion kept, `include()` path in `src/CMakeLists.txt` and `cli/studio_core.h` path in the
   mg_studio_cli source list updated. The link-rule checks of `src/CMakeLists.txt` (lines with "Architecture
   violation") and the MG-1018 `mg_embed_resources(TARGET mg_core ...)` block are not edited.
5. Consumers: every row of the consumer search (research R2) updated in the same change; history untouched.
6. Byte proof: programs `EQUAL`, member lists of mg_core, mg_mcp and mg_studio_cli equal with folder parts stripped,
   normalised commands equal, baseline song hashes equal.
7. Walkthrough (AC05): a fresh agent is started with only `evidence/walkthrough-prompt.md` and the repository at the
   post-move commit; its notes are saved verbatim as `evidence/walkthrough-notes.md`; each finding gets a disposition
   row in `evidence/walkthrough-dispositions.tsv`; comment/documentation fixes land in one commit and the byte proof is
   re-run (comments do not change objects).
8. Targeted tests and evidence.

## Technical Context

**Language/Version**: CMake 3.25+, C++20 (sources moved unchanged; comments only after the walkthrough)
**Primary Dependencies**: MG-1029 checks and comparison method; mg_repo_check dep-graph (MG-1006); repro manifest
(MG-1012); MG-1009 baseline
**Storage**: evidence in the feature folder; binaries in `C:\GIT\MidiGenesis-tmp\mg-1028-1030-split\`
**Testing**: CTest targeted runs through the test token (CLI, MCP, studio, governance, the held-out and seam guards)
**Target Platform**: Windows x64 of record; CMake changes portable
**Project Type**: native C++ application, layout refactor plus review
**Performance Goals**: none measured before the paid window closes
**Constraints**: byte-equal programs; target names and link rules unchanged; no edit of frozen records, evidence
custody paths or other groups' owned files (S13b)
**Scale/Scope**: about 105 moved files (generators 18, orchestration 43, cli 61, mcp 21, minus blockers), about 35
consumer references, 1 extended check, 1 walkthrough
**Unknowns**: none (research.md R1-R6)

## Constitution Check

- I Native toolchains: no new tool; Windows build of record. PASS
- II Local-first, deterministic core: mg_core and mg_mcp stay Qt-free (configure-time link checks unchanged). PASS
- III Modular engines: named units and folders without behaviour change. PASS
- IV MIDI correctness: no MIDI code touched. PASS
- V Test-first: check extension before the moves; byte proof after each step. PASS
- VI Honest quality: the walkthrough is done by a reviewer without context; its notes are kept verbatim. PASS
- VII Provenance: history untouched; move map and blockers recorded. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1030-mg-1030-moves-generators-orchestration-cli-mcp/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analyze.md
├── contracts/checks.md
└── evidence/ (move-map.tsv, blockers.tsv, consumers.tsv, comparisons, walkthrough-prompt.md,
    walkthrough-notes.md, walkthrough-dispositions.tsv, targeted test logs)
```

### Source Code (repository root)

```text
src/CMakeLists.txt                            S6: generators/orchestration units, mg_mcp lists, studio include path
src/generators/{engines,textures}/
src/orchestration/{specialists,autonomy,candidates,tasks,roles,variants}/
src/cli/studio/                               studio_* sources, headers, studio_sources.cmake
src/mcp/{tools,protocol}/                     (src/mcp/studio unchanged)
tests/governance/r8/source_paths.cmake        subsystem list extended
consumers in tests/, tools/, cmake/, scripts/ (paths only)
```

**Structure Decision**: cli and mcp keep their own targets; only their source paths move. generators and orchestration
become object units inside mg_core like MG-1029's four.

## Complexity Tracking

None.
