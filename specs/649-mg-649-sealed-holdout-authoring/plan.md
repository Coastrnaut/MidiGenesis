# Implementation Plan: Sealed holdout authoring

**Branch**: `feat/mg-649-sealed-holdout` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/649-mg-649-sealed-holdout-authoring/spec.md`

## Summary

MG-649 (R6-245, theme T31) writes the Round 6 sealed holdout set: 30 prose briefs (the E63 sealed units), 30 JSON target sidecars and 12 independent MGL songs (the E43 holdout songs). The files live only in the main checkout's gitignored `out/r6-holdout/`; the repository receives the brief-target schema, the hash file `tests/fixtures/r6/holdout/sealed.sha256`, a stdlib governance check (`python -I`) registered as `governance.r6_holdout_sealed`, and the authoring record. Research-only kind: no C++, no CMake target, no native build; the Qt-free core is untouched.

## Technical Context

**Language/Version**: Python 3 standard library (run with `python -I`); JSON; MGL 1 text for the songs.

**Primary Dependencies**: none beyond the standard library; `scripts/repo_files.py` (git ls-files listing) is reused for the repository scan.

**Storage**: files. Holdout files in `{main}/out/r6-holdout/` (gitignored, shared with every slot, preamble P1); committed hash file and schema under `tests/fixtures/r6/`.

**Testing**: CTest `governance.r6_holdout_sealed` running `tests/r6/holdout_sealed/check_holdout_sealed.py` (repository check plus built-in negative cases on temporary copies).

**Target Platform**: Windows x64 developer checkout and windows-ci (where `out/r6-holdout/` is absent).

**Project Type**: research data plus a governance check.

**Performance Goals**: the check finishes in under 60 s on the full repository (about 17,000 tracked files; only files up to 1 MiB are hashed, all holdout files are far smaller).

**Constraints**: offline, 0 USD, zero outbound connections; no instrument path read (spec FR-007); no holdout content in the repository, evidence or reports; no copied music, no artist imitation.

**Scale/Scope**: 72 files (30 + 30 + 12), one hash file, one schema, one checker, one CTest registration.

## Constitution Check

| Principle | Status |
|---|---|
| I. Native Windows toolchain | Pass: no build change; Python checker runs under CTest like the other governance checks. |
| II. Local-first, offline, deterministic core | Pass: offline only, no provider, no network; core untouched (Qt-free boundary unchanged). |
| III. Modular engines, safe integrations | Pass: no engine change. |
| IV. Verified MIDI correctness | n/a: MGL validity is checked by R6-235 at unseal (no native build here). |
| V. Test-first, evidence-backed | Pass: the checker and its negative cases are written and fail before the hash file and record exist; evidence under `.autonomy/evidence/MG-649/`. |
| VI. Honest, measurable quality | Pass: no quality claim; counts and hashes only; no listening wording. |
| VII. Provenance, privacy, license | Pass: provenance note in the authoring record; written for the project; MIT preserved; no credentials. |

Gate result: pass (re-checked after Phase 1: unchanged).

## Project Structure

### Documentation (this feature)

```text
specs/649-mg-649-sealed-holdout-authoring/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── sealed-sha256-format.md
│   └── authoring-record.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/fixtures/r6/brief-targets.schema.json      # committed brief-target schema (JSON Schema draft 2020-12)
tests/fixtures/r6/holdout/sealed.sha256          # committed hash file (72 lines + set line)
tests/r6/holdout_sealed/check_holdout_sealed.py  # governance check + negative self-tests (stdlib, python -I)
tests/r6/holdout_sealed/seal_holdout.py          # authoring helper: hashes out/r6-holdout, validates sidecars, writes sealed.sha256
tests/CMakeLists.txt                             # registers governance.r6_holdout_sealed
.gitattributes                                   # tests/fixtures/r6/holdout/** -text (byte-exact hashes, also for R6-235's unsealed copies)
.autonomy/evidence/MG-649/holdout-authoring.json # authoring record
.autonomy/evidence/MG-649/test-run.json          # command, exit code, log sha256, revision
{main}/out/r6-holdout/briefs/brief-NN.md         # 30 briefs (gitignored, never committed)
{main}/out/r6-holdout/sidecars/brief-NN.targets.json  # 30 sidecars
{main}/out/r6-holdout/songs/song-NN.mgl          # 12 songs
```

**Structure Decision**: data and a governance check only; the helper and checker live under `tests/r6/holdout_sealed/` as the section names; no `src/` change.

## Design

1. Schema first: `brief-targets.schema.json` is written and committed before any holdout file (R6-004 writes its sidecars to it). Each target (tempo_bpm, metre, key, length_bars, sections) is an object `{value, stated_in_text}`; `sections` value is an ordered array of `{name, bars}`; plus `brief_id`, `schema` and an optional `genre`/`mood` prose hints field.
2. Authoring: 30 briefs in plain prose (varied genres, moods, tempi, metres including some odd and compound metres, keys including minor and modal colour, lengths 16..96 bars), each with a sidecar whose `stated_in_text` flags record whether the prose states the target (a mix of stated and unstated targets so held-out phrasing coverage is measurable). 12 MGL songs written from the MGL documentation only, each original.
3. Seal: `seal_holdout.py --root {main}/out/r6-holdout --out tests/fixtures/r6/holdout/sealed.sha256` validates every sidecar against the schema subset it needs (stdlib validator for the keywords used), checks the 30/30/12 counts, writes the hash file in the contract format, and prints the per-file verification for the authoring record.
4. Check: `check_holdout_sealed.py` verifies (a) hash-file format, counts, sorting, uniqueness, set hash; (b) schema parses and carries the required targets and `stated_in_text`; (c) no repository file equals a holdout file: in a git work tree every index entry is compared by git blob id against the 72 blob ids in the authoring record (no file reads; the ids are verified against the holdout files whenever the shared directory exists), and untracked non-ignored or modified files up to 1 MiB are hashed with sha256 (also with CRLF normalised to LF); outside a git work tree (self-test) every file is hashed, and no repository path under `tests/fixtures/r6/holdout/` other than `sealed.sha256` exists; (d) the authoring record names model id, ISO date and files read, none an instrument path (FR-007 patterns); (e) R6-245 batch < 5 in `docs/lab/engineering/rounds/round6/id-map.json`; (f) when `{main}/out/r6-holdout/` exists, every file hash matches and all 30 sidecars validate against the schema (skip printed otherwise). `--self-test` plants each negative case in a temporary directory; the CTest runs both modes and passes on `holdout sealed: OK`.
5. `{main}` is resolved as the parent of `git rev-parse --path-format=absolute --git-common-dir`.

## Assumptions

- Holdout relative paths use forward slashes relative to `out/r6-holdout/`; sorting is by Python string order of the path.
- The set hash is the sha256 of the 72 file lines joined with LF without a trailing LF; the file ends with one LF after the set line.
- The schema uses JSON Schema draft 2020-12; the checker does not need a third-party validator (stdlib subset validation for the keywords used: type, required, properties, enum, items, minimum, maximum, pattern, additionalProperties).
- Authoring model id: the model this agent runs as (`claude-opus-5-5`); date 2026-12-04.
- Repository-absence scan: index entries by git blob id (a first version that read and hashed all ~17,000 files took over 2 minutes on this checkout); untracked or modified files up to 1 MiB by sha256 (holdout files are each well under 16 KiB).
- The batch rule is read from the committed Round 6 id map (`batch` field of R6-245), which the lead's validator also reads.
- Unseal (copy into `tests/fixtures/r6/holdout/`) is R6-235's job; after unseal the absence check is expected to be relaxed by R6-235.

## Known issues

- MG-659 plan text mentions "12 briefs"; this feature follows its own section (30 briefs). R6-004 reads the count from the hash file.
- Analyze LOW T1: "shared holdout directory" (spec) and "holdout root" (plan, checker flag) name the same directory `{main}/out/r6-holdout/`.
- MGL validity of the 12 songs is not of record until R6-235 (no native build allowed here). As a pre-check the songs were run through the local MidiGenesis MCP tool `mgl.validate` (existing binary, offline): 12 of 12 ok with no diagnostics. That binary rejected the documented `IN <SECTION> { THEME ... }` override and a lowercase `r` rest, so the songs use per-section tracks (`SECTIONS A, B`) and `R` rests instead.
