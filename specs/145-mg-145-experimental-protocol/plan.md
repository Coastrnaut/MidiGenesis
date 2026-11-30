# Implementation Plan: MG-145 Experimental protocol

**Branch**: `main` (spec dir `145-mg-145-experimental-protocol`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The protocol lives in `docs/protocol/`:

- `preregistration-v1.json` is frozen. It holds the hypotheses, the outcomes, the arms and blinding, sample sizes, the analysis plan, the tuning paths and the holdout commitment.
- `index.json` records each version's status and, for frozen versions, a SHA-256 hash.
- `prompts/tuning.json` holds 30 original prompts and `prompts/holdout.json` holds 10.
- `human-evidence.json` starts as pending.
- `protocol.md` is the human-readable description.

`scripts/protocol_check.py` (stdlib only, run with `python -I`) has three subcommands:

- `check` validates everything:
  - the versions and their frozen hashes;
  - the prompt sets, including disjointness;
  - the holdout hash;
  - leaks into the tuning paths;
  - that outcome metrics exist in `docs/metrics/metric-registry.json`;
  - the arms;
  - the human-evidence provenance.
- `freeze VERSION` records a version's hash, and refuses if the version is already frozen.
- `manifest FILE` validates a reproducibility manifest.

Tests go in `tests/scripts/test_protocol_check.py`, with seeded defects covering SC-001, 7 of 7. They run as CTest `governance.protocol` and `governance.protocol_negative`. The research register gains S087 (Nosek et al. 2018).

## Technical Context

**Language/Version**: Python 3.12 stdlib; JSON; Markdown

**Primary Dependencies**: none

**Storage**: `docs/protocol/*`

**Testing**: unittest via CTest in every preset

**Target Platform**: Windows 11 x64

**Project Type**: governance tooling + research protocol

**Performance Goals**: < 5 s

**Constraints**: no human results fabricated; holdout sealed by hash and leak checks; offline

**Scale/Scope**: 40 prompts, 5 arms, ~6 outcomes

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| VI Honest claims | human evidence pending, machine entries refused; freeze by lead session recorded as such | PASS |
| V Test-first | seeded-defect tests before the checker | PASS (planned) |
| Research/provenance | sources cited from register; prompts original, no artist/song names | PASS |

Post-design re-check: PASS.

## Project Structure

```text
docs/protocol/{index.json, preregistration-v1.json, human-evidence.json, protocol.md}
docs/protocol/prompts/{tuning.json, holdout.json}
scripts/protocol_check.py, tests/scripts/test_protocol_check.py, tests/CMakeLists.txt
docs/research/sources.json + source-register.md (S087)
```

**Structure Decision**: Follows the existing governance checkers (`baseline_check`, `threat_check`).

## Complexity Tracking

No violations.
