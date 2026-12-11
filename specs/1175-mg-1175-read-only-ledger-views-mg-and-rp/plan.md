# Implementation Plan: Read-only ledger views (MG and RP)

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1175-mg-1175-read-only-ledger-views-mg-and-rp`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1175-mg-1175-read-only-ledger-views-mg-and-rp/spec.md`

**Parked**: starts only after rc.2 and the owner's unpark, after MG-1171 and MG-1173.

## Summary

Add a read-only `ledgers` step to the MG-1172 docs command. It reads `.autonomy/ledger.json` and
`docs/lab/paper/ledger.json` through git at the built commit (or a named snapshot in `manual/ledgers/snapshots/`),
records digests before and after, and writes two separate views (MG and RP) with provenance and freshness, plus a
coverage verdict per requirement from MG-1171 links and MG-1174 statuses. Planted fixtures cover stale, unreadable,
unknown-item and each coverage verdict. Nothing writes either ledger.

## Technical Context

**Language/Version**: Python (MG-1172 pinned minor) in the docs exception; standard-library JSON; `git` for reading
stored file content at a commit

**Primary Dependencies**: MG-1171 (record links `verifies`, `satisfies`), MG-1173 (docs job, input allowlist), MG-1174
(test statuses; optional)

**Storage**: `manual/ledgers/snapshots/` (named snapshots only); `manual/_env/fixtures/ledgers/`; views written under
`build/manual/`

**Testing**: planted fixtures run by the docs job; never CTest

**Target Platform**: docs CI runner; authors' machines

**Project Type**: read-only documentation adapter

**Performance Goals**: both views under 20 s

**Constraints**: FR-001 (two separate views); FR-004 (no write, digests equal); FR-005 (verdict never written back);
FR-008 (only the two ledger files or named snapshots)

**Scale/Scope**: MG ledger about 1,200 items, RP ledger a few hundred

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | read-only docs adapter; `mg_ledger` stays the MG writer |
| V Test-first evidence | PASS | planted fixtures for every status and verdict |
| VI Honest measurement | PASS | stale and unavailable shown, never hidden |
| VII Provenance | PASS | path, read commit, last-change commit and digest on every view |

## Project Structure

```text
specs/1175-mg-1175-read-only-ledger-views-mg-and-rp/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ledgers.md
└── tasks.md

manual/_env/docs.py                    (adds the ledgers step)
manual/ledgers/snapshots/              (named snapshots, empty at delivery)
manual/_env/fixtures/ledgers/{positive/, stale-snapshot/, unreadable/, unknown-item/, coverage-missing/, coverage-unverified/, coverage-stale/}
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/ledgers.md](contracts/ledgers.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
