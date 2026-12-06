# Implementation Plan: Theory definitions version 2 label fixes (MG-882)

**Branch**: `feat/mg-882-809-theory-fixes-exp` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Amendment A1 to definitions version 2 (a new contracts file; the frozen version 2 file is not edited) fixes the
reading of the last V6 sentence and records the B1/B2 relabels. The version 2 fixture generator
(`validity.py theory write-v2`) applies an explicit table of constructed findings to the 21 passages, adds `A1` to
their `changes`, and records the amendment sha256 in the manifest; `theory check-v2` verifies that sha256 (with a
planted self-test). The reference test empties `KNOWN_LABEL_DEFECTS[2]`; the protocol gets a change-log row, B1/B2
dispositions and a regenerated frozen-hash block. The pins manifest is refreshed.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline; constitution and CLAUDE.md)
**Primary Dependencies**: none
**Storage**: JSON fixtures under tests/r6/theory/fixtures-v2 (rewritten only by `theory write-v2`); Markdown contracts
**Testing**: CTest governance.r6_theory_definitions_v2, governance.r6_theory_reference(_selftest|_frozen),
core.r6_theory_fixtures_v2_load (C++ loader, unchanged)
**Target Platform**: Windows x64 developer machine and CI
**Project Type**: fixture data + experiment-pipeline tooling + docs
**Performance Goals**: each check under 60 s (TIMEOUT 300)
**Constraints**: version 1 files and the version 2 definitions byte-identical; reference code unchanged; no product
code; frozen theory C++ files untouched; no holdout access
**Scale/Scope**: 21 label files, one manifest, about 60 lines in validity.py, one line block in the reference test,
two Markdown files

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: no build change; Python only in scripts/experiments/ |
| II Offline, deterministic core | pass: no network; generator output deterministic (sorted keys); mg_core untouched |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a (no MIDI written) |
| V Test-first, evidence | pass: the check-v2 self-test plant is written with the check; dev must reach 0 exclusions |
| VI Honest quality claims | pass: dev agreement stays "agreement between two implementations", not accuracy |
| VII Provenance, privacy, license | pass: the amendment names its source rows; MIT unchanged |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/882-mg-882-theory-definitions-version-2-label-fixes-found-by/
  spec.md plan.md research.md data-model.md quickstart.md contracts/amendment-a1.md checklists/ tasks.md
docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-1.md   # new (A1)
docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md          # 12.2 row, 12.4 B1/B2, frozen hashes
scripts/experiments/validity.py                                                    # LABEL_FIXES_A1, manifest, check-v2
scripts/experiments/theory_reference/test_theory_reference.py                      # KNOWN_LABEL_DEFECTS[2] = {}
tests/r6/theory/fixtures-v2/                                                       # regenerated (21 labels + manifest)
tests/fixtures/pins-manifest.json                                                  # regenerated pins
```

**Structure Decision**: existing files only plus the amendment document (owner rule: few readable Python files).

## Design notes

- `LABEL_FIXES_A1 = {passage id: [(rule, voices, tick, severity, evidence), ...]}`; `relabelled()` applies it after
  the C2 relabel: expected += constructed findings (definitions_sha256 = version 2), rule removed from
  `expected_absent`, `changes` += `A1`. Findings are typed from V6/V8 and the note lists (B1/B2 rows), not imported
  from the reference (the generator never imports the reference).
- Manifest: `"amendments": {"A1": {"path": ..., "sha256": ...}}`; `v2_problems` reports
  "amendment sha256 differs from the version 2 manifest: A1" and "amendment missing: A1"; self-test plants a changed
  amendment byte.
- Label `definitions_sha256` stays the version 2 sha256 (A1 changes no rule).

## Known issues

/speckit-analyze 2026-12-06: 0 CRITICAL, 0 HIGH, 0 MEDIUM; 8/8 FR covered by 13 tasks. LOW: C1 evidence logs go to
.autonomy/evidence/MG-882/ (T001, T011); U1 the research recheck (FR-008, T013) is outside this agent and stays open
when the feature reports.
