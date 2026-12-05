# Implementation Plan: Re-point research commit citations (RP-187)

**Branch**: `research/paper` (worktree) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-187-commit-repoint/spec.md`

## Summary

Replace every old commit citation in research-owned text with the new id at the same length, using the old-to-new
map that engineering keeps outside the repository. A throwaway helper in the gitignored `out/rp187/` scans, replaces
and re-scans. Frozen and hash-pinned files are excluded and explained by two dated notes. Round 6 generated files
change through their generator sources, limited to text that never renders into the two pinned outputs. The paper pin,
Table A1 and the reproducibility statement are updated.

## Technical Context

**Language/Version**: Python 3.12 standard library, run with `python -I`, helper only (gitignored, never committed)
**Primary Dependencies**: git (read-only queries), the map file outside the repository (read-only)
**Storage**: tracked text files (Markdown, JSON, CSV, Python sources of research generators)
**Testing**: helper re-scan; `python -I docs/lab/round6/tools/validate_round6.py`; `python -I
docs/lab/eng-support/tools/rp167_check.py`; sha256 checks of frozen files; `ctest --preset windows-msvc-release -R
"^(governance|docs)\."` only if a configured build tree exists (research does not build)
**Target Platform**: Windows 11 worktree
**Project Type**: research documentation data change
**Performance Goals**: none (one pass over about 440 files)
**Constraints**: byte-preserving edits (CRLF/LF, BOM); same-length tokens; no map content committed; no edits under
docs/lab/engineering/**, docs/lab/paper/ledger.json, RP-185 scripts or frozen files
**Scale/Scope**: 629 distinct ids, 3,730 places, 440 files (pre-scan)

## Constitution Check

- I/II/IV (toolchain, Qt-free core, MIDI): not touched (no src/, CMake or build changes). PASS
- V (evidence-backed): validator, self-check and hash checks recorded in status.md. PASS
- VI (no unsupported claims): content is identical at the mapped ids, so no claim changes; the dated notes state the
  re-pointing. PASS
- VII (provenance, privacy, licence): no personal paths, no map extract, MIT untouched. PASS
- Workflow: Spec Kit full flow, commit and push per step. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-187-commit-repoint/
├── spec.md
├── plan.md
├── research.md        # integrity constraints and decisions
├── data-model.md
├── quickstart.md
├── (status report contract in data-model.md)
├── checklists/
├── tasks.md
└── status.md          # counts and check results (no map content)
```

### Files changed

```text
docs/lab/**  (not docs/lab/engineering/**)  re-pointed citations in place
specs/rp-*/**                               re-pointed citations in place
docs/lab/round6/tools/**                    generator sources (non-pinned text only), then regenerated outputs
docs/lab/paper/manuscript.md                pin, Table A1, one dated sentence
docs/lab/paper/v2/README.md, docs/lab/round6/experiments-path-map.md   dated notes
out/rp187/                                  helper (gitignored)
```

**Structure Decision**: in-place edits; no new tracked files except this spec directory.

## Complexity Tracking

None.
