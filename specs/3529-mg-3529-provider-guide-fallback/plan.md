# Implementation Plan: Provider guide says that no switch is silent (MG-3529)

**Branch**: `feat/mg-3529-3533-docs` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Documentation only. The provider operations section of `docs/guides/ai-composer.md` already states both rules of AC-1
in prose; it gains a pointer to two new rows of the guide's Source facts table, which name the code and test of each
rule: the refused automatic switch (`requestSwitch`, `offer.switch_refused`,
`tests/core_standalone/online_offer_check.cpp::switches`) and the announced fallback (`fallback(FallbackReason r)`,
`tests/core_standalone/online_offer_check.cpp::fallbackAnnounced`). The sentence now says "remote or local" so the
ledger's local-model case is covered.

## Technical Context

**Language/Version**: Markdown (no code)
**Primary Dependencies**: the existing guide fact check (`mg_repo_check guide-facts`, CTest `docs.guide_ai_composer`),
the online-offer docs check (`docs.online_offer_policy`) and the jargon check (`docs.jargon_check`)
**Storage**: N/A
**Testing**: the three docs checks above, run through the test token
**Target Platform**: repository documentation
**Project Type**: documentation change
**Performance Goals**: N/A
**Constraints**: no new tracked docs file (40-file cap); plain English; no product, test or build file changes
**Scale/Scope**: one guide section, two table rows

## Constitution Check

- III (offline fallback always announced, no automatic switch): the guide restates the constitution's rule and points
  to its test. Pass.
- V (honest verification): the rows name tests that exist and run in the gate; the fact check verifies them. Pass.
- VI (no unsupported claims): every claim names its code and test. Pass.
- Documentation cap (working rule, decision 97): no new file. Pass.

No violations; Complexity Tracking not needed.

## Project Structure

### Documentation (this feature)

```text
specs/3529-mg-3529-provider-guide-fallback/
├── spec.md
├── plan.md
├── research.md
├── quickstart.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
docs/guides/ai-composer.md   # provider operations paragraph and its Source facts table
```

No data model or contracts: the feature adds no entity or interface (the Source facts row format is the existing one
of the guide fact check).

## Phase 0 and 1

See [research.md](research.md) and [quickstart.md](quickstart.md).
