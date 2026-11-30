# Implementation Plan: MG-495 Provider privacy review

**Branch**: `495-mg-495-provider-privacy-review` (worktree branch) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Verify the current Anthropic retention page (S414), commercial retention article (S415) and Commercial Terms (S416),
and LM Studio's offline, serve-on-network and server-settings pages (S417..S419) by read-only fetch. Write the review
(`docs/round3/research/provider-privacy-review.md`) with a data-recipient table, findings and code follow-ups, and a
user-facing notice (`docs/guides/provider-privacy-notice.md`) with one section per provider kind. A standard-library
checker (`scripts/provider_privacy_check.py`) enforces structure, citations, "unknown" disclosures and the
blanket-claim rule; a self-test (`tests/scripts/test_provider_privacy_check.py`) plants defects. CTest:
`governance.provider_privacy`, `governance.provider_privacy_negative`. No code path changes (divergence).

## Technical Context

**Language/Version**: Python 3.10+ stdlib (dev tool, `-I`); Markdown. No C++ change.
**Primary Dependencies**: none; reads `docs/research/sources.json`.
**Storage**: repository Markdown.
**Testing**: two CTest entries above; `scripts/research_check.py` for the register.
**Target Platform**: Windows x64 build tree; checker path-agnostic (`--root`).
**Project Type**: docs + governance tooling.
**Performance Goals**: < 2 s.
**Constraints**: offline; no provider calls; no src/ edits (concurrent MG-482..484 agent); no key text; no user-profile paths.
**Scale/Scope**: 2 docs, 6 sources, 4 provider sections.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: CTest registration only. |
| II Local-first, offline | Pass: research by read-only page fetch; checker offline. |
| III Safe optional integrations | Pass: documents consent, recipients and no silent fallback; no code change. |
| V Test-first evidence | Pass: self-test and red log first in `.autonomy/evidence/MG-495/`. |
| VI Honest claims | Pass: core purpose; blanket claims rejected, unknowns stated. |
| VII Provenance/privacy | Pass: provider pages paraphrased with source IDs and date. |
| Studio 2.0 provider pipeline | Pass: notice describes the common consent/privacy pipeline; follow-ups go to owning features. |

Re-check after design: pass.

## Project Structure

### Documentation (this feature)

```text
specs/495-mg-495-provider-privacy-review/
├── spec.md plan.md research.md data-model.md quickstart.md tasks.md
├── contracts/provider-privacy-check.md
└── checklists/requirements.md, checklists/privacy-claims.md
```

### Source Code (repository root)

```text
docs/guides/provider-privacy-notice.md
docs/round3/research/provider-privacy-review.md
docs/research/sources.json, source-register.md      # S414..S419
scripts/provider_privacy_check.py
tests/scripts/test_provider_privacy_check.py
tests/CMakeLists.txt                                # two add_test lines
```

**Structure Decision**: same governance-check pattern as MG-315.

## Complexity Tracking

No violations.
