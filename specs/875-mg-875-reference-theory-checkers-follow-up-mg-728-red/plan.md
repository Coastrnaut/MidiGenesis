# Implementation Plan: Reference theory checkers follow-up (MG-875)

**Branch**: `feat/mg-875-reference-v2` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Reference version 2 of the MG-728 clean-room theory checkers: `theory_reference.py check --definitions 2` implements
theory-definitions-v2.md (V5-V8, V11, V13; V1, V9, V12 already hold), version 1 stays the default and byte-identical.
`test_theory_reference.py` gains the `..` escape refusal in the clean-room scan (with a planted self-test), version 2
selftest cases typed from the version 2 text, a dev run over the 158 version 2 passages next to the 415 version 1
passages, and per-version fixture notes. The protocol gets a "Reference version 2 (MG-875)" section (versions,
change log, reading decisions, dev counts, opened files) and a regenerated Frozen hashes block; MG-728's dispositions
record that no row was deferred to MG-875 and what MG-875 delivered.

## Technical Context

**Language/Version**: Python 3 standard library, run as `python -I` (constitution; CLAUDE.md experiments rule)
**Primary Dependencies**: none
**Storage**: JSON fixture files (read only): tests/r6/theory/fixtures/dev (v1, 415), tests/r6/theory/fixtures-v2/dev (v2, 158)
**Testing**: the three modes `selftest`, `dev`, `frozen` (CTest governance.r6_theory_reference_selftest,
governance.r6_theory_reference, governance.r6_theory_reference_frozen; TIMEOUT 300 each)
**Target Platform**: Windows x64 developer machine and CI (Python 3 found by CMake)
**Project Type**: experiment-pipeline reference checker (two files) plus docs
**Performance Goals**: each mode under 60 s (CTest TIMEOUT 300)
**Constraints**: B5 independence (no product C++ opened); no new Python file; frozen v1 definitions and fixtures
unchanged; offline; deterministic output (sorted keys, LF)
**Scale/Scope**: about 150-200 added lines across the two files; docs in two Markdown files

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: no build change; Python is the allowed experiments pipeline (scripts/experiments/) |
| II Offline, deterministic core | pass: no network; byte-identical repeat tested; mg_core untouched |
| III Modular engines | pass: no product engine touched |
| IV Verified MIDI correctness | n/a (reads note lists, writes no MIDI) |
| V Test-first, evidence | pass: selftest cases and the `..` self-test are written before the code (tasks); evidence under .autonomy/evidence/MG-875/ |
| VI Honest quality claims | pass: dev agreement is reported as agreement between two agent implementations, never accuracy (protocol wording rule) |
| VII Provenance, privacy, license | pass: no user paths; opened-file list in the protocol; MIT unchanged |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/875-mg-875-reference-theory-checkers-follow-up-mg-728-red/
  spec.md plan.md research.md data-model.md quickstart.md contracts/reference-cli-v2.md checklists/ tasks.md
scripts/experiments/theory_reference/
  theory_reference.py        # --definitions 1|2, --performed; version 2 rule functions
  test_theory_reference.py   # .. scan, v2 selftest, v2 dev, per-version notes
docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md   # section 12 + Frozen hashes
specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/redteam-dispositions.md  # MG-875 row / closing note
.autonomy/evidence/MG-875/   # command logs with exit code, sha256, revision
```

**Structure Decision**: the two existing files only (owner rule: brief readable Python in few files). Version 2 logic
is passed as a `v2` flag through the existing rule functions where the change is local (tendency tones, crossing,
pop severity) and as new small functions where the rule is new (dim-to-perfect fifth, sep/1, pre/1).

## Design notes

- Version selection: `check(data, profile, version=1, performed=False)`; version 1 path returns exactly the old
  object (no new keys) so the 415 outputs stay byte-identical (compared with a pre-change capture, evidence only).
- Version 2 result: `definitions_sha256` v2 in findings and result, plus `definitions_version: 2`; `preprocessing`
  only when `--performed`; `diagnostics` only when non-empty.
- Load: version 2 accepts overlapping notes within a voice (then sep/1); version 1 keeps the exit-5 refusal.
- Dev scoring (contracts/reference-cli-v2.md): v2 worked examples score their family (TD section of the id), rule
  passages with `scored_rules` score only those rules, others `expected` plus `expected_absent`; the rule-level
  not-applicable dict is compared for every rule passage.
- Fixture notes become per version: `KNOWN_FIXTURE_NOTES = {1: {...}, 2: {...}}`; `KNOWN_LABEL_DEFECTS` likewise.
- The `..` refusal: a regex over the reference folder prefix followed by any path containing a `..` segment.

## Known issues

/speckit-analyze 2026-12-06: 0 CRITICAL, 0 HIGH; coverage 14/14 FR with at least one task (FR-012 independence is
procedural: T020 plus the opened-file list of T016). Remaining:

- M1 (MEDIUM): V6 makes a one-onset crossing that lasts a beat a finding, while V6's last sentence keeps
  `hn.crossing_one_onset` (described as "one inverted quarter") a negative; if a relabelled passage plants a longer
  note, the text and label disagree. Handled by T012 (text decides, KNOWN_LABEL_DEFECTS[2] plus an adjudication row,
  handed to the definitions follow-up).
- M2 (MEDIUM): sep/1 line naming and track index are reading decisions (RD-V2-6), not stated by the definitions; no
  version 2 fixture has an overlapping track, so only selftest exercises them.
- L1 (LOW): pre/1 diagnostics format is a reading decision (RD-V2-7); no fixture uses it.
- L2 (LOW): V7 pop severities do not enter the match key (TD 15), so dev cannot detect a wrong severity; selftest
  checks it.

## Complexity Tracking

None: no constitution violation.
