# Implementation Plan: Hashed evidence bundle

**Branch**: `feat/mg-873-790-ledger-b-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/791-mg-791-hashed-evidence-bundle/spec.md`

## Summary

Two new commands of the MG-786 orchestrator, `python -I scripts/experiments/evidence.py bundle <run-dir> [--out FILE]`
and `python -I scripts/experiments/evidence.py verify <bundle>`, plus a last `run-all` step that bundles the run folder.
The bundle is a deterministic stored zip with a content part (canonical, volatile values removed), an environment part
(volatile values) and `bundle-manifest.json` (per-file sha256, content root, environment root). Pre-built before
MG-769: tests on planted runs and a committed synthetic run folder only.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only: json, zipfile, hashlib, re)
**Primary Dependencies**: scripts/experiments/evidence.py (MG-786) and its run folder layout
**Storage**: the run folder under out/r6-pipeline/ (gitignored); bundle.zip and bundle-manifest.json written into it
**Testing**: CTest, three Python governance tests in tests/r6/pipeline/bundle/ (planted pipeline runs from
tests/r6/pipeline/orchestrator/pipeline_plant.py, and a committed synthetic run folder with a golden manifest)
**Target Platform**: native Windows x64
**Project Type**: research tooling in a desktop application repository
**Performance Goals**: each named test under 300 s
**Constraints**: offline, 0 USD, R6-061 exit classes only (0, 2, 3, 5), byte-identical zips, no home-directory path in
any committed fixture, mg_core untouched
**Scale/Scope**: one script extended (about 200 lines), three tests, one fixture folder

## Constitution Check

- I Native Windows toolchain: Python is the owner's experiment-pipeline exception (scripts/experiments/). PASS
- II Local-first, offline, deterministic: no socket; fixed zip timestamps, order and permissions. PASS
- III Safe optional integrations: not touched. PASS
- IV MIDI correctness: MIDI files are bundled byte for byte. PASS
- V Test-first: each named test written and seen failing before the command exists. PASS
- VI Honest quality: verify names every mismatch; nothing is dropped from a bundle. PASS
- VII Provenance: per-file sha256 and two roots; no credentials; MIT unchanged. PASS
- Round 6: no new exit code; verdicts in `outcome`. PASS

## Design

See [contracts/bundle.md](contracts/bundle.md) for the command contract, zip layout, canonical rules and the volatile
key list, and [data-model.md](data-model.md) for the manifest.

1. Walk the run folder (sorted by UTF-8 path), skipping `bundle.zip`, `bundle-manifest.json` and `*.tmp`.
2. Whole-file environment files (`run.log`, `journal.jsonl`, `resume.json`, `selfcheck-probe.json`) go to
   `environment/raw/<path>` only.
3. Every other file: canonical form by type (`.json`, `.jsonl`, other UTF-8 text, binary) into `content/<path>`; when
   the canonical bytes differ from the raw bytes, the raw bytes also go to `environment/raw/<path>`.
4. `environment/environment.json`: host name, Python version, `whole` (list) and `raw_kept` (list).
5. Content manifest = sorted `[{path, size, sha256}]` of `content/...`; content root = sha256 of its canonical JSON;
   environment root the same over `environment/...`.
6. Write the zip (ZipInfo with date 1980-01-01, external attributes 0644, ZIP_STORED, UTF-8 names) to a temporary file,
   flush, fsync, rename; the same for `bundle-manifest.json` beside it.
7. `verify`: open the zip, read `bundle-manifest.json`, recompute every listed entry's size and sha256, report missing
   and unlisted entries, recompute both roots.
8. `run-all` calls step 1-6 after writing summary.json.

## Files

- scripts/experiments/evidence.py (commands `bundle`, `verify`; `run-all` last step), scripts/experiments/README.md
- tests/r6/pipeline/bundle/: test_bundle_canonical.py, test_bundle_verify.py, test_bundle_volatile_split.py,
  fixture-run/ (synthetic run folder), golden-manifest.json
- tests/r6/experiments.cmake (registration), tests/fixtures/pins-manifest.json (golden manifest literals),
  tools/repo_check/checks/no_python_tooling.cpp (allow tests/r6/pipeline/ as a whole instead of only orchestrator/)

## Assumptions

- Reversible lead decision: commands of evidence.py instead of a new bundle.py (owner 2026-12-05 few-files rule).
- Reversible lead decision: the golden manifest is built from a committed synthetic run folder, because a planted
  run's content root changes with every source commit (the CLIs report their source commit in each manifest); the run of
  record regenerates it after MG-769.
- Reversible lead decision: the studio envelope hash and the summary's raw-manifest hash are volatile keys (they differ
  between identical runs).

## Known issues

- Pass needs the frozen-build run after MG-769 (divergence note in spec.md).
