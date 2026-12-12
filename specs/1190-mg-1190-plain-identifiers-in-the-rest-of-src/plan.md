# Implementation Plan: Plain identifiers in the rest of src/

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1190-mg-1190-plain-identifiers-in-the-rest-of-src`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1190-mg-1190-plain-identifiers-in-the-rest-of-src/spec.md`

## Summary

Apply MG-1189's comment rules (its contract `comment-rules.md`) to every other `src/` folder, reword history phrases in
command help (about 12 help and description strings in `src/cli/studio`) and regenerate the command catalog page,
keep schema ids, record labels and generated-page text byte-identical, list kept lines, add `round4` to the
other-meaning list, and lower the ratchet. Command, option and MCP tool names do not change (research R1).

## Technical Context

**Language/Version**: C++20 comments and help strings, CMake comments under `src/`; no logic change

**Primary Dependencies**: MG-1189 (rules, other-meaning list, kept-line format), MG-1184/MG-1185 (inventory, check, ratchet), MG-1030 (command layout)

**Storage**: `docs/lab/history-words/engineering-other-meanings.txt` (`round4(` added), `engineering-ratchet.tsv` (`src` row lowered), `docs/lab/reference/cli/command-catalog.md` (regenerated)

**Testing**: Release build; `ctest -N` lists identical; command-name lists identical; targeted `cli.`, `mcp.`, `studio`, GUI (offscreen) and `^(governance|docs)\.` tests including the catalog check

**Target Platform**: Windows x64 of record; Linux and macOS CI build the same sources

**Project Type**: wording cleanup in applications and libraries

**Performance Goals**: N/A

**Constraints**: command, option and tool names unchanged; schema ids and persisted labels unchanged; Windows outputs byte-identical apart from the catalog page

**Scale/Scope**: about 356 lines in 165 files; most in `src/cli` (144) and `src/orchestration` (115), then `src/gui` (37), `src/mgl` (20)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Deterministic core | PASS | no logic change; persisted strings kept |
| III Modular engines, safe integrations | PASS | provider and MCP code only lose comment wording; no behaviour change |
| V Test-first evidence | PASS | before lists captured ahead of edits |
| VII Provenance | PASS | MG ids kept in every reworded comment |

## Project Structure

```text
specs/1190-mg-1190-plain-identifiers-in-the-rest-of-src/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/help-text-rules.md
├── evidence/ (written at implement)
└── tasks.md

src/{ai,arrange,cli,cli_ws,composer,gui,mcp,mgl,orchestration,pianoroll,platform,qt,shell,timeline,visualhost,workspace,workspace_qt}/**
src/CMakeLists.txt
docs/lab/reference/cli/command-catalog.md (regenerated)
docs/lab/history-words/engineering-other-meanings.txt, engineering-ratchet.tsv
```

**Structure Decision**: edits in place; no file moves.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/help-text-rules.md](contracts/help-text-rules.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
