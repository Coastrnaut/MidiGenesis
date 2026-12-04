# Implementation Plan: RP-174 Source register validator spec

**Branch**: `research/paper` (feature dir `specs/rp-174-source-register-validator`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-174-source-register-validator/spec.md`

## Summary

Three stdlib Python prototypes under `docs/lab/eng-support/tools/` (run with `python -I`): `rp174_layout.py` (converter for the chosen one-file-per-entry layout and the JSON Lines alternative, reader shim, rollback), `rp174_validate.py` (duplicate and union-damage validator with built-in fixtures) and `rp174_replay.py` (replays the RP-167 conflicted merges with `git merge-tree --write-tree --merge-base` on synthetic single-file trees, four JSON arms and two markdown arms, objects in a scratch object directory). The spec document `docs/lab/eng-support/source-register-validator-spec.md` records the layout decision, reader list, migration, rule table with exact messages, exit codes, CTest name, fixtures, replay numbers, current-register findings and acceptance tests.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I`
**Primary Dependencies**: git 2.55 CLI (`merge-tree --write-tree --merge-base`, global `--attr-source`, `merge-base --all`, `cat-file`)
**Storage**: scratch objects and `replay.json` under the gitignored `out/eng-support/rp174/`
**Testing**: validator `--self-test` (23 fixtures incl. 3 positive), converter `roundtrip` on the current register, replay control arm against RP-167 counts, `ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: Windows, Git Bash
**Project Type**: Research spec plus reference prototypes (doc-only)
**Performance Goals**: full replay under 10 minutes (loose objects written and read in Python, not one process per blob)
**Constraints**: no product, scripts/, tests/, CMake, presets, `.gitattributes` or docs/lab/engineering changes; no network except `git fetch`; repository object store untouched (`GIT_OBJECT_DIRECTORY` scratch plus alternates); no commits by the agent; no MG ids
**Scale/Scope**: register of 650 sources, 472 feature-map entries, 24 excluded (1.2 MB, 19 088 lines); markdown view 7 689 lines; 117 + 91 conflicted merges (117 distinct merges; the 91 are a subset)

## Constitution Check

- Qt-free core, native build rules: not touched. PASS
- Offline default: only `git fetch`. PASS
- No fabricated evidence: replay numbers come from `replay.json`; the control arm shows fidelity against RP-167. PASS
- Research does not implement: outputs limited to docs/lab/eng-support and specs/rp-174-*; prototypes are not wired into tests. PASS
- No AI attribution, MIT license preserved. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-174-source-register-validator/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/validator-cli.md
└── checklists/requirements.md, validator.md
```

### Outputs

```text
docs/lab/eng-support/source-register-validator-spec.md
docs/lab/eng-support/tools/rp174_layout.py
docs/lab/eng-support/tools/rp174_validate.py
docs/lab/eng-support/tools/rp174_replay.py
out/eng-support/rp174/replay.json            (gitignored)
```

**Structure Decision**: spec document plus three helpers, following RP-167/RP-172 eng-support practice.

## Complexity Tracking

None.
