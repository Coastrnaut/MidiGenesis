# Implementation Plan: Release documentation build (wave 6) (MG-1182)

**Branch**: `specs/r8-1171-1182` (implementation later on its own branch) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1182-mg-1182-release-documentation-build-wave-6/spec.md`

**Status**: PARKED. Planned now; implemented only after rc.2, the owner's unpark and the subsystem waves (wave 6).
Predecessors MG-1173 (docs CI job) and MG-1181 (loss audit) must be passed first.

## Summary

Add a `release` step to the one local docs command of MG-1172 (`python -I manual/_env/docs.py release --version V
[--pdf]`) and a matching manually started step in the docs CI job of MG-1173. The step first reads the release audit
file and release record line (FR-007), then reads `manual/release-allowlist.tsv` and refuses before writing output if
any included page is not allowed, links an excluded page, or mentions a blocked path (FR-003, FR-004). It then builds
HTML with warnings as errors and offline internal link checking into `build/manual/release/<version>/html/`, stamping
version and commit on every page; with `--pdf` it also builds one PDF per manual. It builds into a staging folder and
moves it into place only when there are no findings. Output is reproducible (fixed build
date from the commit time). Nothing is published, uploaded, tagged, released or committed.

## Technical Context

**Language/Version**: Python, only inside the locked docs environment (CLAUDE.md docs exception); the step is a small
addition to `manual/_env/docs.py` plus Sphinx configuration.
**Primary Dependencies**: the MG-1172 lock (Sphinx, MyST, Sphinx-Needs); the PDF builder chosen and pinned at MG-1172's
lock (a LaTeX-free option preferred); no new unpinned package.
**Storage**: `manual/release-allowlist.tsv` (input), build output under `build/manual/release/<version>/` (ignored by
git).
**Testing**: planted fixtures under `manual/_env/fixtures/release/` run by the docs CI job: clean build, page outside
the allowlist, blocked path mention, uncleared research link, broken internal link, missing audit, PDF on and off,
two-build byte comparison. Never CTest.
**Target Platform**: Windows x64 of record for timing; the docs CI runner for the job.
**Project Type**: documentation build step (docs environment only).
**Performance Goals**: cold HTML at most 120 s for 2,000 needs, at most 2 GiB peak memory (FR-011).
**Constraints**: no network; no write outside the build folder; no product build, CTest, provider call or ledger write;
plain string matching for blocked paths (no regular expressions); fixed build date for reproducibility.
**Scale/Scope**: one manual tree; one release at a time.

## Constitution Check

- Principle I (platforms): Windows of record; the docs job is separate from product CI. PASS.
- Qt-free core and product untouched; documentation never a CMake target, build, test-preset or gate step. PASS.
- Python only under the named docs exception, in the locked environment. PASS.
- Offline default: no outbound connection; external links only listed. PASS.
- Principle VII (privacy and provenance): allowlist and blocked paths stop private material; research originals only
  as curated references unless cleared by the owner. PASS.
- Release rule: no tag, release or publication without separate owner words. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1182-mg-1182-release-documentation-build-wave-6/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/docs-release.md
├── checklists/
└── tasks.md
```

### Source (repository root)

```text
manual/_env/docs.py                      # release step added (edited)
manual/_env/conf_release.py              # release settings: version stamp, warnings as errors, fixed date (new)
manual/release-allowlist.tsv             # allow, cleared and blocked rows (new)
manual/_env/fixtures/release/<case>/     # planted fixtures (new)
.github/workflows/docs-ci.yml             # manually started release step (edited)
```

**Structure Decision**: the release step joins the one docs command and the one docs workflow instead of adding a
second tool, as CLAUDE.md allows one local docs command.

## Complexity Tracking

None.
