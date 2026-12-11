# Implementation Plan: System requirements (new requirements, level 2)

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1177-mg-1177-system-requirements-new-requirements-level-2`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1177-mg-1177-system-requirements-new-requirements-level-2/spec.md`

**Parked**: starts only after rc.2, the owner's unpark and MG-1176. Nothing here is implemented before then.

## Summary

List every FR and SC of the pilot subsystem's spec folders (read through git at one pinned commit by a read-only
`obligations` step of the docs command), give each one disposition in `manual/requirements/obligation-dispositions.tsv`,
and write system-level `req` records in `manual/requirements/system-requirements.md` that derive from MG-1176 needs and
carry their own acceptance and planned verification category. The MG-1171 metamodel goes to version 3 and the one rule
check gains `--obligations` and `--dispositions` with the rules `orphan`, `disposition-row` and `copied-acceptance`.

## Technical Context

**Language/Version**: authored Markdown (MyST) and tab-separated tables; the docs command and rule check (Python 3.12
standard library, docs exception)

**Primary Dependencies**: MG-1171 (metamodel, rule check), MG-1172 (docs command; new `obligations` step), MG-1173 (docs
job, `specs/` on its input allowlist read in place), MG-1176 (needs, pilot choice), RP-230 (research dispositions)

**Storage**: `manual/requirements/{system-requirements.md, obligation-dispositions.tsv, pilot-folders.txt}`;
`build/docs-inputs/obligations.tsv` (generated, never committed); fixtures `manual/metamodel/fixtures/sysreq-*/`

**Testing**: the rule check over six planted fixtures and the real pilot; never registered in CTest

**Target Platform**: docs environment and docs CI job only

**Project Type**: documentation content plus a read-only extraction step and metamodel extension

**Performance Goals**: `obligations` step and rule check together under 10 s for the pilot (about 10-40 folders)

**Constraints**: FR-002 and FR-010 (specs/ read only through git, never written); FR-007 (acceptance written fresh); no
regular expressions; holdout never read

**Scale/Scope**: about 10-40 pilot folders, about 200-800 obligations, about 30-120 system `req` records

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | docs exception only |
| V Evidence | PASS | every obligation accounted for; planted fixtures |
| VI Honest quality | PASS | retired items signed; recovered behaviour only `proposed`; no copy-pasted acceptance |
| VII Provenance | PASS | pinned commit, folder and id per row; aliases resolve; specs/ unchanged |

## Project Structure

```text
specs/1177-mg-1177-system-requirements-new-requirements-level-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/dispositions.md
└── tasks.md

manual/requirements/pilot-folders.txt
manual/requirements/obligation-dispositions.tsv
manual/requirements/system-requirements.md
manual/metamodel/metamodel.toml                         (version 3)
manual/metamodel/fixtures/sysreq-missing-row/, sysreq-bad-disposition/, sysreq-unsigned/, sysreq-bad-target/,
  sysreq-orphan/, sysreq-copied/
manual/_env/docs.py                                     (new read-only `obligations` step)
manual/_env/rules.py                                    (--obligations, --dispositions, three rules)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/dispositions.md](contracts/dispositions.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
