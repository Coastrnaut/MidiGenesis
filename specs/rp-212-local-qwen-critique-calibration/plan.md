# Implementation Plan: Local-Qwen critique calibration (RP-212)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One pre-registered record, `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`: (1) sources and
pins; (2) design (8 new bases x 6 classes x 2 sizes, 104 versions, 3 seeds, 312 sends); (3) unit, label, flag rule
and class-to-family map; (4) primary statistic and secondaries with an inline analysis function (Cohen's kappa,
song-resampling bootstrap, Wilson) checked now on synthetic tables only; (5) model and runner-path rule; (6)
exclusions; (7) fixture table (empty); (8) calibration table and kappa slots (empty); (9) amendments. Engineering asks
in `handoff.md`.

## Technical Context

**Language/Version**: Markdown; one inline Python 3 standard-library analysis function (`python -I`), checked on
synthetic tables only; path-B sender (if needed) written after T6 as a short script in
`docs/lab/research-review-audit/rp212/`
**Primary Dependencies**: E47 design (frozen, read only); `src/analysis/critique_faults.cpp` six class names (read
only); `tests/tools/real_validation.cpp` kS5aSystem :3270 and the S5a call :3579 at 07c7fa0f6 (read only); released
catalog entries `studio critique counterfactual`, `studio analyze`
**Storage**: Markdown; per-send logs under `out/` (gitignored) after T6 with hashes in the record
**Testing**: synthetic table checks of the analysis function (hand-computable kappa)
**Constraints**: outcome-blind; holdout pruned; no build, binary, token, ctest, provider or LM Studio call now; 0 USD
later, loopback only; no frozen, registered, product or test file edited; no commit
**Scale/Scope**: 104 versions, 312 sends, 144 judgment units

## Constitution Check

| Principle | Check |
|---|---|
| I, II (offline, privacy, no silent fallback) | Loopback only, 0 USD, no remote endpoint, no substitute model. Pass |
| IV (evidence) | Labels from construction; replies hashed; statistic fixed before sends. Pass |
| V (reproducibility) | Seeds, model id, model file sha256, LM Studio version, prompt hash recorded. Pass |
| VI (honest claims) | Agreement rates only; "never claim to have listened" kept in the frozen prompt; no quality claim. Pass |
| VII (no copied music) | New research-written bases. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-212-local-qwen-critique-calibration/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/rp212-qwen-critique-calibration.md   # deliverable
docs/lab/research-review-audit/rp212/                               # later: bases, path-B sender if needed
```

## Complexity Tracking

None.
