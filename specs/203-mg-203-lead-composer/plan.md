# Implementation Plan: MG-203 Lead composer

**Branch**: `worktree-agent-a57c2f0b3686466cf` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add two Qt-free orchestration headers. `role.h` holds the shared role contract that MG-204..MG-218 reuse: `RoleProfile`
and `builtinRoleProfiles()` (lead_composer, music_theorist, melody_specialist), `ProviderBudget`, `RoleContext`
(snapshot + optional `ai::ModelProvider*` + budget + seed), `Provenance` (offline / mock / model label, calls,
usage, fallback reason), `askProvider()` (one bounded, minimized, validated structured call) and
`promptMinimizationViolation()`. `lead_composer.h` holds `CompositionBrief`, `LeadPlan`, `planComposition()`,
`briefConstraints()`, `leadProposal()` and `checkIntent()`.

The lead composer resolves the genre profile (MG-060 presets) and records the mood without deriving parameters from it. It derives the target
bars, builds the form (see spec Clarifications), the energy curve, narrative roles, harmony per section (roman
numeral templates per narrative role with matching MG-152 cadence goals, or absolute chord symbols for modal keys),
a seed hook theme and the ensemble from the preset roles (excluded roles dropped, energy-gated roles muted per
section). It emits an `mgl::Document` that passes `validateSemantics`. The plan is delivered through MG-202 as a
plan-revision request with lead-owned soft constraints.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: `gen::genrePresets/findPreset`, `ai::compilePrompt`, `ai::ModelProvider` (public MG-167 contract), `theory::romanToChord/spellPitchClass/findScale`, `mgl::validateSemantics`, `mgl::compile` (tests), MG-202 state

**Storage**: none

**Testing**: QtTest `test_orch_lead_composer` (long-form durations, energy shapes, constraints and checker, conflicts, determinism, errors, provider paths with `OfflineProvider` and `ScriptedModelProvider`, minimization, staging through MG-202); `core.orchestration_standalone` gains a lead-composer step

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: a 20-minute plan builds and validates in well under 1 s; compiling it in tests is bounded by the existing compiler

**Constraints**: no Qt, no transport headers (ADR 0003 rule orchestration-no-transport), no shell/process/socket (`scripts/threat_check.py`), deterministic, provider optional

**Scale/Scope**: 2 headers, 2 sources, 1 unit suite, standalone check step

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: offline path complete; provider only through the abstract MG-167 interface |
| III Modular engines, safe integrations | Pass: consumes presets/MGL/theory APIs; no changes to owned modules |
| IV MIDI correctness | Not affected (compiler unchanged) |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-203/red-phase-build.log` |
| VI Honest quality | Pass: plans are intent, not quality claims; mood is "recorded", not "satisfied"; mock never counted as a real model |
| VII Provenance | Pass: S043, S044 (algorithmic composition taxonomy), S017 (formal functions vocabulary), S062 (narrative tension arcs); no artist imitation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/role.h           # new: role contract, provider budget, provenance, askProvider
include/midigenesis/orchestration/lead_composer.h  # new: brief, lead plan, planComposition, constraints, checker
src/orchestration/role.cpp                         # new
src/orchestration/lead_composer.cpp                # new
tests/unit/test_orch_lead_composer.cpp             # new
tests/core_standalone/orchestration_check.cpp      # + lead composer step
docs/orchestration/lead-composer.md                # new
docs/research/round2-musical-intelligence.md       # MG-202..205 implementation note
```

The register already holds S017, S043, S044 and S062, and `sources.json` maps MG-203 to S043/S044. No generator
script for `source-register.md` exists in this repository (the file must not be hand-edited), so the feature map is
left unchanged. S017 and S062 are cited in the docs as existing register entries.

## Complexity Tracking

None.
