# Implementation Plan: MG-253 Multi-seed semantic diversity

**Branch**: `worktree-agent-ac4a3719acb52cdd6` (spec dir `253-mg-253-multi-seed-semantic-diversity`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free semantic descriptor and set distances to `mg_core` (`midigenesis/generators/semantic_diversity.h`),
a seed-policy field to strategy metadata (`SeedPolicy` open/limited/independent + reason) declared from one table in
`catalog.cpp` (outputs unchanged), and `catalog_tool diversity-check` / `diversity-report` / `diversity-selftest`:
8 seeds on the catalog fixture per strategy (intra-set distances, classes, policy enforcement), all-pairs
inter-set distances (near-duplicate threshold, 25 closest pairs), a 5-context x 8-seed coverage matrix (valid,
refusal, empty; instability fails) and an exact alias audit; report `docs/catalog/semantic-diversity.md`. The
MG-252 metadata validator also requires a reason for non-open policies. CLI describe prints the seed policy.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `GeneratorRegistry`, `catalogFixtureInput`, `catalogFingerprint`, `TimeMap`
**Storage**: writes/compares `docs/catalog/semantic-diversity.md`
**Testing**: CTest `catalog.semantic_diversity`, `catalog.semantic_diversity_negative` (every preset); `catalog.integration` regenerated (no content change expected beyond policy checks); unit oracle for the descriptor in the self-test
**Target Platform**: Windows 11 x64 Debug/Release/core-only Debug
**Performance Goals**: < 60 s Release, < 600 s Debug (TIMEOUT 900)
**Constraints**: no strategy output change; no edits to src/mcp (MCP describe does not show the policy: reported as open item); no new sources needed
**Scale/Scope**: 292 strategies x 8 seeds (fixture) + 292 x 5 contexts x 8 seeds (coverage) = 14,016 runs; 42,486 strategy pairs

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I/II Qt-free, deterministic, offline | descriptor in `src/generators`, tool links `mg_core` | PASS |
| V Test-first | red build before `semantic_diversity.h` exists | PASS (planned) |
| VI Honest claims | structural similarity only, no perceptual/listening claims; thresholds and spike history stated | PASS |
| VII Provenance | S032 (intra/inter-set distances), S063 (no quality claims), S046 via MG-270 design lineage; no new sources | PASS |
| Historical gates | fixture hashes, 118 baseline, MCP goldens untouched (policy field not serialised by MCP) | PASS |

## Design

- `StrategyInfo` gains `SeedPolicy seedPolicy = SeedPolicy::Open; std::string seedPolicyReason;` (trailing members; aggregate init unaffected). `GeneratorRegistry::declareSeedPolicy(id, policy, reason)` (`registry.unknown`, `registry.bad_policy` for empty reason with non-open policy). `seedPolicyName()`.
- `catalog.cpp`: `applySeedPolicies(r)` at the end of `registerBuiltinStrategies` from a table (id, policy, reason), grouped by family with specific reasons.
- `semantic_diversity.h`: `SemanticDescriptor { std::vector<std::uint64_t> shingles; }`, `semanticDescriptor(notes, ctx)`, `semanticDistance(a, b)`, `seedSetDistance(A, B)` (symmetric Chamfer), `semanticClasses(descs, mergeBelow)`; constants `kSemanticMergeDistance = 0.10`, `kOpenMinClasses = 4`, `kOpenMinMeanDistance = 0.25`, `kNearDuplicateDistance = 0.20`, `kDiversitySeeds = 8`.
- Event tokens: sounding pitch-class mask relative to tonic (12 bits), metric position in 16ths within the bar, micro-timing class (offset within the 16th in sixths), accent class (top-note velocity against the median: ghost / normal / accent at +-12), duration class (16ths, cap 16), IOI to next onset (16ths, cap 32), top-line interval (clamp +-12). Shingle = FNV-style hash of 3 consecutive tokens (1 or 2 when fewer events).
- `catalog_tool`: `diversity-check <root>`, `diversity-report <root>`, `diversity-selftest`. Contexts mirror `tests/unit/strategy_test_support.h` `standardInputs()` but with the strategy's first role and role-appropriate register (fixture input for role; narrow = low..low+12 of that register).
- Report: thresholds, descriptor definition, per-policy counts, exemption table (id, policy, reason, observed classes), open-policy distribution (min classes, min mean), lowest 15 open strategies, 25 closest pairs, coverage matrix summary (per context valid/refusal/empty) plus per-strategy refusal list, alias audit result, instability result, v1 spike history.

## Oracles

- Descriptor self-test: hand-computed shingle counts for a 4-note line; transposition by an octave leaves the descriptor unchanged; changing one accent changes it; identical lists distance 0, disjoint 1.
- Policy truthfulness: independent = exact fingerprint equality over 8 seeds (not the descriptor).
- Planted defects (self-test registry): undeclared independent; false independent; open with 2 classes; near-duplicate (same notes, different velocity offset +0 vs id); exact alias; unstable (output alternates between runs).
