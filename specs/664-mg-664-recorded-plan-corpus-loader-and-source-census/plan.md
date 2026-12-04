# Implementation Plan: Recorded-plan corpus loader and source census

**Branch**: `feat/mg-664-corpus-loader` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/664-mg-664-recorded-plan-corpus-loader-and-source-census/spec.md`

## Summary

One standard-library Python loader, `scripts/r6/corpus/loader.py` (run with `python -I`), is the only Round 6 reader of
recorded LLM data. It reads the sources named in `scripts/r6/corpus/sources.json` (MG-286 Claude and Qwen runs with
cells, plan files, wire logs and run results; the MG-286 comparative report and run metadata; the MG-642 real-song
stages and wire logs; the MG-375 real runs; the MG-201 real-client session), yields one deduplicated record per
recorded cell, call, stage or session, verifies every plan file against its cell's mgl_sha256, grades each record
bindable or unbindable with a reason, and writes the deterministic source census
`docs/lab/engineering/rounds/round6/results/corpus-census.json` (including the RT-C12-1 output-cap section). It freezes
`scripts/r6/corpus/prompt_attributes.json` (P001..P030) and `scripts/r6/corpus/holdout_attributes.json` (P031..P040) by
one written rule from prompt text and hints, pinned by sha256 in sources.json, and checks the held-out file's
LF-normalised sha256 against holdout_sha256 of `docs/lab/engineering/protocol/preregistration-v1.json`. Two governance
tests (`governance.r6_corpus_loader`, `governance.r6_corpus_census`) guard the behaviour. No C++, no CMake target, no
src/ change; the only CMake edit is test registration in `tests/governance/CMakeLists.txt`.

## Technical Context

**Language/Version**: Python 3.10+ (the CTest-located interpreter), standard library only, always `python -I`.

**Primary Dependencies**: none (json, hashlib, re, pathlib, argparse, tempfile, shutil).

**Storage**: committed files only. Inputs under `.autonomy/evidence/` (read-only, `-text` in .gitattributes so bytes are
exact); outputs: sources.json, two sidecars, the census.

**Testing**: CTest `governance.r6_corpus_loader` and `governance.r6_corpus_census` (Python scripts under
`tests/r6/corpus/`, registered in `tests/governance/CMakeLists.txt`, label governance).

**Target Platform**: Windows x64 developer machines and the windows-ci runner (Python is a development tool only).

**Project Type**: research tooling (script + data files) consumed by later Round 6 experiment entries.

**Performance Goals**: full census over the committed evidence in under 30 s (about 3,000 wire lines, 183 plan files,
642 report cells); test timeout 300 s.

**Constraints**: offline, 0 USD, no provider or network path, no credential file is opened (`claude-api.txt` or any
key file never named), no reply text, prompt text, request id or idempotency key copied into the census or records.

**Scale/Scope**: 7 source kinds, about 30 source entries, about 3,400 yielded records.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: no build change; Python is a governance tool as for every other governance.* test. |
| II Local-first, offline, deterministic | Pass: no network; census is byte-deterministic (sorted keys, no run time stamp). |
| III Modular, safe integrations | Pass: no provider integration touched. |
| IV MIDI correctness | n/a (hashes only, no MIDI parsing). |
| V Test-first, evidence | Pass: both named tests written first and shown failing (no loader) before implementation; evidence under `.autonomy/evidence/MG-664/`. |
| VI Honest claims | Pass: recorded data labelled `recorded <model> <date>`; missing cells counted, never synthesised. |
| VII Provenance, privacy | Pass: minimised record fields; no credentials; sources and hashes recorded. |
| Qt-free core | Pass: no src/ change; mg_core untouched. |

Post-design re-check: unchanged (Pass).

## Project Structure

### Documentation (this feature)

```text
specs/664-mg-664-recorded-plan-corpus-loader-and-source-census/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/loader-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/r6/corpus/
├── loader.py                 # the single reader; library API + CLI (records, census, attributes)
├── sources.json              # source list, default output caps, prompt-set paths, sidecar pins
├── prompt_attributes.json    # frozen tuning sidecar (P001..P030)
└── holdout_attributes.json   # frozen holdout sidecar (P031..P040)
tests/r6/corpus/
├── test_corpus_loader.py     # governance.r6_corpus_loader (fixture tree, planted defects, sidecars, single reader)
└── test_corpus_census.py     # governance.r6_corpus_census (regenerate vs committed census, X8 counts)
tests/governance/CMakeLists.txt   # registration of the two tests
docs/lab/engineering/rounds/round6/results/corpus-census.json   # committed census (evidence deliverable)
```

**Structure Decision**: a single script package under `scripts/r6/corpus/`; tests beside the other Round 6 governance
tests under `tests/r6/`.

## Design

1. **Source list** (`sources.json`, schema `midigenesis.r6.corpus_sources.v1`): ordered entries `{id, kind, path,
   provider?, date}`; kinds `mg286_run`, `mg286_report`, `run_meta`, `wire_tree`, `mg642_song`, `client_session`.
   Order is precedence: the first source that yields a record identity owns it; later copies are duplicate views.
   Also: `scan_roots` (folders searched for unlisted `real-*` directories), `default_output_caps` per provider with
   their source line, `prompt_sets` (tuning, holdout, preregistration paths) and `frozen` (LF-normalised sha256 pins
   of the two sidecars).
2. **Readers per kind** (all inside loader.py):
   - `mg286_run`: cells.jsonl rows become `cell` records (identity `cell:MG-286:<arm>:<prompt>:<seed>`); for LLM arms
     the plan file `mgl/<arm>_<prompt>_<seed>.mgl` is hashed and compared with mgl_sha256; wire.jsonl dispatch/result
     pairs become `call` records (identity `call:<wire id>`); result.json `wire.results` entries are duplicate views of
     calls.
   - `mg286_report`: report `cells` of LLM arms and A4 are duplicate views of the run cells; offline arms A0..A3 are
     not LLM records and are only counted (with their prompt ids) in the census.
   - `run_meta`: metadata file, hashed and listed; no records.
   - `wire_tree`: every `wire.jsonl` below the path (sorted) gives `call` records with arm = the variant folder name;
     a `result.json` beside it gives duplicate views; `summary.json` files are metadata.
   - `mg642_song`: `wire-*.jsonl` give `call` records; each file in `stages/` gives a `stage` record (identity
     `stage:MG-642:<campaign id>:<file stem>`), provider from the preflight lane of its stage; S8's listed song files
     are hash-checked; stages.json, summary.json, preflight.json and campaign-view.json are metadata.
   - `client_session`: one `session` record (identity `session:<session_id>`).
3. **Deduplication**: a duplicate view whose shared fields all equal the primary's is collapsed and counted per
   source; any differing shared field raises `ConflictingDuplicate` (exit 2) naming identity and both files.
4. **Grades**: cell (LLM arm) bindable when status ok and plan present with matching hash, else `status_<status>`,
   `plan_missing` or `mgl_sha256_mismatch`; A4 cells `a4_refinement_not_replayable` with `shares_plan_with`; call
   bindable when a result exists, else `no_result`; stage bindable when it parses and is not a refusal/unusable
   record (`stage_refused`, `stage_unusable`, `stage_file_mismatch`); session bindable.
5. **Census** (schema `midigenesis.r6.corpus_census.v1`): see data-model.md. Written with `json.dumps(sort_keys=True,
   indent=1)` plus a final LF; compared after CRLF normalisation.
6. **Output caps (RT-C12-1)**: per provider over calls with a result: cap stops (stop reason `max_tokens` or
   `length`), recorded max_tokens histogram, `at_or_above_default` (output_tokens >= the shipped default cap),
   `censored_below_default` (cap stop with recorded max_tokens below the default), share bounds and verdict
   (`upheld` if lower bound > 0.20, `not_upheld` if upper bound <= 0.20, else `undetermined`). Shipped defaults from
   `include/midigenesis/ai/model_parameters.h`: Claude 8192 (`kClaudeDefaultRequestOutputTokens`), local 16384
   (`kLocalReasoningRequestOutputTokens`, the recorded local model is a reasoning model; context unknown branch).
7. **Attribute rule `r6-attr-1`** (from prompt text and hints only): key tonic = first match of
   `\bin ([A-G])(-sharp|-flat)?( <mode>)?\b` in the text (mode one of major, minor, ionian, dorian, phrygian, lydian,
   mixolydian, aeolian, locrian), source `text`; mode only when the text states it; metre = first `\b\d{1,2}/\d{1,2}\b`
   in the text, source `text`; tempo and genre values from the hints, source `text` when the hint value occurs as a
   word in the text, otherwise `hint`. Sidecars carry the rule text, rule version, source file path and its
   LF-normalised sha256. `attributes --write` writes them; `--check` regenerates and compares bytes and pins.
8. **Single-reader rule**: the loader test scans every file under `scripts/r6/` except `corpus/loader.py` and
   `corpus/sources.json` for `.autonomy/evidence` or `.autonomy\evidence` (and the split form `".autonomy"` next to
   `"evidence"`); a planted script in a temporary copy must be reported.

## Evidence

- `docs/lab/engineering/rounds/round6/results/corpus-census.json` (deliverable census).
- `.autonomy/evidence/MG-664/`: `red-phase.log` (both named tests failing before the loader exists),
  `named-tests.log`, `governance-docs.log`, `configure.log` and `evidence.json` (command, exit code, log sha256,
  revision per log).

## Assumptions

- Accepted plan = X8's definition (LLM arm, status ok, plan file present, hash equal). The loader recomputes the X8
  counts; the test compares with 54/55/46/28 (and parses the X8 Inputs table to keep the reference visible).
- Wire record pairing: a dispatch and a result share `id`; `uncertain_not_resent` events keep the call record with
  status `uncertain_not_resent` and grade `no_result`.
- The holdout hash is over LF-normalised bytes, as docs/lab/engineering/benchmarks/round2-comparative-tuning.md states
  and scripts/protocol_check.py computes.
- MG-494 and MG-607 recorded runs are not in the source list (outside the brief); they are not under a scan root, so
  they are not listed as unlisted either. Unlisted `real-*` folders under MG-286, MG-375, MG-642 and MG-201 are listed.
- Recording date of a call = the date of its dispatch `utc`; of a cell = the source entry's date (run folder stamp).
- Exit codes: 0 ok, 1 check found a difference, 2 refused (unknown source, missing path, conflicting duplicate,
  usage); no product CLI exit code is added (this is a script, not the studio CLI).

## Known issues

- MEDIUM (analyze C1): constitution V names a native Debug/Release build; this feature changes no native code, so by the
  lead override it runs configure only plus its named and governance/docs tests; the batch gate builds Release and
  the core.
- LOW (analyze E2): the 30 s performance goal has no own task; the 300 s CTest timeout bounds it.

## Complexity Tracking

No constitution violations.
