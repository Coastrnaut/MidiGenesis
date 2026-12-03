# Implementation Plan: MG-613 Song craft research register

**Branch**: `feat/mg-613-research-register` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/613-mg-613-song-craft-research-register/spec.md`

## Summary

Carry the research lead's lab findings (`docs/lab/`) and the published literature they rest on into (1) new register
entries S1100..S1149 in `docs/research/sources.json` and `docs/research/source-register.md`, each verified by one
read-only fetch, and (2) a Round 5 design note `docs/round5/research/song-craft-register.md` whose traceability matrix
gives every Round 5 feature MG-612..MG-643 a decision, evidence (source IDs, lab paths), claim, limit and test. A new
offline checker `scripts/round5_research_check.py` enforces the matrix, the source range, the lab index and the
no-fabrication rule, with a negative self-test; both run as `docs.*` CTests. `scripts/research_check.py` gains a minimal
Round 5 scope (MG-612..MG-643 allowed).

## Technical Context

**Language/Version**: Python 3 (standard library only), Markdown, JSON

**Primary Dependencies**: none (no third-party modules); CMake/CTest registration via an included `.cmake` file

**Storage**: repository files (`docs/research/sources.json`, `docs/research/source-register.md`, the design note)

**Testing**: CTest `docs.round5_research_mg613` (checker on the real files), `docs.round5_research_negative`
(`--self-test`: in-memory mutations of the real note), existing `governance.*`/`docs.*` suite

**Target Platform**: Windows x64 developer machine and CI (`windows-ci`)

**Project Type**: documentation-governance (no product code)

**Performance Goals**: checker under 5 s

**Constraints**: offline, no network in checker; no docs/lab edits; no C++/MGL change; IDs only S1100..S1149; no
copied text beyond one short quotation per source; no user-profile paths or key-shaped strings

**Scale/Scope**: 32 Round 5 rows, about 29 new sources, 13 lab documents indexed

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: Python checker run by CTest in the existing presets; no new toolchain |
| II Offline deterministic core | Pass: no core change; checker offline; fetches were one-time read-only research |
| III Modular engines / optional integrations | Not affected |
| IV MIDI correctness | Not affected |
| V Test-first evidence | Pass: red-phase log (checker fails before the note exists) saved under `.autonomy/evidence/MG-613/` before writing the note; negative self-test |
| VI Honest quality, no unsupported claims | Pass: explicit "No listening or user research" section; lab numbers labelled guard readings; unverified lab details omitted from register claims |
| VII Provenance | Pass: paraphrase only, provenance field per source; PDFs not committed |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/613-mg-613-song-craft-research-register/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/round5-research-check.md
└── checklists/requirements.md, checklists/research-register.md
```

### Source Code (repository root)

```text
docs/round5/research/song-craft-register.md   # design note with the traceability matrix (new)
docs/research/sources.json                    # + S1100..S1128, feature_map entries for Round 5 IDs
docs/research/source-register.md              # + Round 5 section and Round 5 feature table
scripts/round5_research_check.py              # new checker with --self-test
scripts/research_check.py                     # minimal: allow MG-612..MG-643
tests/round5_research.cmake                   # new: two docs.* tests
tests/CMakeLists.txt                          # one include line next to round4_research.cmake
.autonomy/evidence/MG-613/                    # red log, checker/ctest logs
```

**Structure Decision**: mirror the Round 4 research pattern (`round4_research_check.py`, `tests/round4_research.cmake`)
with a separate Round 5 script so MG-612's concurrent edits to `research_check.py` stay mergeable.

## Complexity Tracking

None.
