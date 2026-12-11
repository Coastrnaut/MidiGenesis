# Implementation Plan: Locked docs environment

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1172-mg-1172-locked-docs-environment`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1172-mg-1172-locked-docs-environment/spec.md`

**Parked**: starts only after rc.2 and the owner's unpark (CLAUDE.md, owner 2026-12-10 18:11 EST). Nothing here is
implemented before then.

## Summary

Add the one locked docs environment of the CLAUDE.md docs Python exception: `manual/_env/docs-lock.txt` (pinned minor
Python, exact versions and wheel hashes of Sphinx, MyST, Sphinx-Needs and every transitive package),
`manual/_env/licences.tsv` and one command `python -I manual/_env/docs.py` with three steps: `check-lock` (offline lock
and licence check), `fetch` (the only step that downloads, run on purpose, hash-checked) and `build` (installs only
from the gitignored `.docs-wheels/` into `build/docs-env/` and writes HTML to `build/manual/html/`). Planted lock
fixtures prove the refusals. No CMake, CTest, compiler or provider is touched.

## Technical Context

**Language/Version**: Python (pinned minor, default 3.12) run with `python -I`, inside the docs exception only

**Primary Dependencies**: Sphinx, MyST, Sphinx-Needs (exact versions chosen at the lock); the MG-1171 metamodel as the
first build input; pip's hash-checked, no-index install from a local folder

**Storage**: `manual/_env/{docs-lock.txt, licences.tsv, docs.py}`, `manual/_env/fixtures/lock/` (planted locks),
gitignored `.docs-wheels/`, output only under `build/docs-env/` and `build/manual/`

**Testing**: `docs.py check-lock` over the real lock and the planted locks; a clean-checkout build with no compiler and
network blocked, run by the docs CI job (MG-1173). Never registered in CTest.

**Target Platform**: Windows x64 of record; the docs CI runner (MG-1173); Linux and macOS authors

**Project Type**: documentation tool environment

**Performance Goals**: `check-lock` under 10 s; build budgets belong to MG-1173

**Constraints**: FR-005 (build and check-lock never download, compile, run CMake/CTest, call a provider or write the
ledgers); FR-007 (never a CMake target, build, test-preset or gate step; no product reader of `manual/`); FR-008
(rendered output never committed); FR-009 (only Sphinx configuration and small read-only adapters)

**Scale/Scope**: about 20-40 locked packages; one command file of about 150 plain lines

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | Docs Python is the second named exception in CLAUDE.md (owner 2026-12-09); no product tooling moves to Python |
| II Local-first, offline | PASS | build and check-lock are offline; fetch is explicit and hash-checked |
| III Safe optional integrations | PASS | docs lane is separate; no product dependency on it |
| V Test-first evidence | PASS | planted lock fixtures fail first |
| VII Provenance and licence | PASS | every direct and transitive licence recorded; MIT project licence kept |

## Project Structure

```text
specs/1172-mg-1172-locked-docs-environment/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/docs-command.md
└── tasks.md

manual/_env/docs-lock.txt
manual/_env/licences.tsv
manual/_env/docs.py
manual/_env/fixtures/lock/{unpinned.txt, unhashed.txt, hash-mismatch/, unlicensed.txt, unreviewed-licence.txt}
manual/conf.py                (Sphinx configuration; reads the MG-1171 metamodel)
.gitignore                    (adds .docs-wheels/)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/docs-command.md](contracts/docs-command.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
