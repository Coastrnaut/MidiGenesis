# Implementation Plan: MG-571 Release readiness gate

**Branch**: `571-mg-571-release-readiness-gate` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/571-mg-571-release-readiness-gate/spec.md`

## Summary

A read-only aggregator `scripts/release_readiness.py` (`verify`, `write`, `check`) that reads the ledger, the evidence
logs and digests, the MG-551 performance gate manifest, the newest MG-570 gate evidence report, the hosted CI workflow
file and the MG-299 packaging review, and reports one status per readiness area (go, pending, hold, no-go), the
owner-pending real-validation sub-gates, an overall engineering verdict and the release decision, which is always HOLD
(OD-4). Report files: `docs/release/release-readiness.json` and `.md`. Negative self-test on synthetic repositories in
`tests/scripts/test_release_readiness.py`. CTest: `governance.release_readiness` (live `verify`) and
`governance.release_readiness_negative`. A short gate document `docs/release/release-readiness-gate.md` explains the
areas, rules and holds.

## Technical Context

**Language/Version**: Python 3.10+ standard library; git as a read-only external tool
**Primary Dependencies**: `scripts/ledger.py` (REAL_GATES, NON_MOCK_KINDS), `scripts/final_reconcile.py` (mock-evidence detection), both read-only imports
**Storage**: reads `.autonomy/ledger.json`, `.autonomy/evidence/**`, `docs/round3/performance/gate-manifest.json`, `.github/workflows/*.yml`, `docs/licenses/packaging-review.md`; writes only its two report files on `write`
**Testing**: CTest governance tests; unittest fixtures in temporary git repositories
**Target Platform**: Windows x64 (also runs in hosted CI: offline, no build needed)
**Project Type**: governance tooling
**Performance Goals**: live verify in a few seconds (hashes about 2,000 logs once)
**Constraints**: read-only; no network; no tags or releases; never edits the ledger; no Qt/C++ change
**Scale/Scope**: 581 ledger records, 9 areas, about 120 area features

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass: no build change; CTest registration only |
| II Offline core | pass: no core change; the tool never contacts a network service |
| III Optional integrations | pass: no provider calls; provider real runs reported only as recorded |
| V Evidence-backed delivery | pass: a pass counts only with native check, logs and matching digests; red phase recorded |
| VI Honest claims | pass: owner-pending items are listed, never passed; no quality or usability claim; release HOLD explicit |
| VII Provenance and licenses | pass: licensing area lists OD-1..OD-5 as recorded in the packaging review; open OD-3 stays open |

Post-design re-check: no violations.

## Design

- Areas (FR-002) are a constant table `AREAS` of (key, title, feature IDs, owner sub-gate IDs). Owner sub-gates per
  area: workspace MG-351; provider MG-286, MG-375, MG-496; performance MG-429; accessibility MG-540, MG-541; faults
  MG-567; journeys MG-431, MG-569; documentation none; CI MG-142; licensing MG-123, MG-135, MG-299, MG-579.
- Feature evaluation (FR-003, FR-006): pass needs checks, a native-windows check, exit 0, existing logs with equal
  SHA-256 and a source revision; failures are integrity errors (rule RR2). States pending/in_progress list as pending;
  failed or blocked list as no-go unless the ID is an owner hold (MG-010, MG-135).
- Real sub-gates (FR-005, FR-006): pending/blocked are owner-pending items with their note; pass needs evidence of a
  real kind (`NON_MOCK_KINDS` minus native-windows), existing files with matching digest and no mock marker
  (`final_reconcile.mock_marker`), else RR3.
- Findings (FR-004): performance: each `blockers` entry of the gate manifest is blocking; CI: newest
  `midigenesis.gate-evidence` report under `.autonomy/evidence/` by `run_id`; a verdict other than `verified` is
  blocking, none means CI pending; context: hosted workflow Qt versions (regex `version: 'X.Y.Z'`).
- Licensing (FR-007): parses the "Open owner decisions" and "Decided owner decisions" sections of the packaging
  review for `**OD-n**` bullets; open ones are listed as owner actions.
- Release (FR-007/008): constant `RELEASE_DECISION = "HOLD"` with OD-4 text; tags (`git for-each-ref refs/tags`) and
  MG-135 pass are RR4 errors. Overall verdict precedence no-go > pending > go (hold counts as go for engineering).
- Report: schema `midigenesis.release_readiness` v1; `check` compares the committed files with a recomputation
  (normalized newlines). Exit codes: 0 OK, 1 integrity error or stale, 2 missing/unreadable input.

## Project Structure

```text
scripts/release_readiness.py                        aggregator (verify, write, check)
tests/scripts/test_release_readiness.py             negative self-test (synthetic repositories)
tests/CMakeLists.txt                                governance.release_readiness, governance.release_readiness_negative
docs/release/release-readiness-gate.md              areas, rules, holds, how to run (hand-written)
docs/release/release-readiness.json, .md            generated report (lead writes after the last gate)
docs/round3/research/mg-571-release-readiness-gate.md  research note (internal evidence, no new source)
.autonomy/evidence/MG-571/                          red phase, self-test, live verify logs
```

## Complexity Tracking

None.
