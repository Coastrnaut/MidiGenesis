# Implementation Plan: Cross-genre CHART gameability gate and listening check (MG-3707)

**Branch**: `feat/mg-3706-3707-cross-genre-chart` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: `specs/3707-mg-3707-cross-genre-chart-gate/spec.md`; frozen rules research-lakh.md (sha256
4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91) sections 5 and 9, research.md (sha256 bc0ba35f…)
sections 3-6. Predecessor: MG-3706 (operators, variant lists, range profiles, screen record).

## Summary

A Qt-free `range_gate` unit computes a range profile's composite on the originals and C0-C10 variants of three check
sets from MG-3703's scored tables, applies research's frozen pass rule, reports held-out coverage from per-rotation
bounds, and measures agreement with the owner's sealed picks under nested cross-validation against trivial baselines.
It writes one aggregate `mg.range_gate/1` record, committed as a pinned resource. A single guard,
`analysis::optimisationTargetAllowed`, decides from the pinned records whether a range profile may be a target; every
optimising or ranking path calls it. Existing profiles are untouched by the guard.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang, Apple Clang CI)

**Primary Dependencies**: mg_core (analysis, range_profile and edit_operators from MG-3706, core json/sha256); studio CLI;
MCP tool layer for the evolve tools' guard call. No Qt in core, no Python, no new third-party code.

**Storage**: files. Gate records in `resources/analysis/range/gate-<genre>-v1.json` (manifest `analysis.gate.range-<genre>-v4`,
embedded in mg_core). Scored tables, variants, per-file Lakh values and picks stay in MidiGenesis-tmp.

**Testing**: CTest check executables under `tests/analysis/` and CLI/MCP refusal cases; synthetic tables and picks only.

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64.

**Project Type**: library + CLI (`midigenesis studio range gate`, `studio range coverage`, `studio range agree`).

**Performance Goals**: SC-006: ~20,000 scored rows gated in under 2 minutes; agreement (20 repeats x 25 fits of a
one-metric selection over ~200 items) in under 1 minute.

**Constraints**: byte-identical records; offline; aggregate-only output; guard changes nothing for non-range profiles.

**Scale/Scope**: 3 sets x 200 (96 for industrial) files x 11 operators x 3 seeds; 5 rotations; ~200 picks, ~60 pairs.

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | Pass | C++/CMake only. |
| II Offline deterministic core | Pass | Qt-free; bootstrap and fold draws from the MG-3706 counter generator with recorded seeds. |
| III Modular, optional | Pass | The guard is a pure function over pinned resources; no network, no dataset read in build or tests. |
| V Proportionate verification | Pass | Rule-boundary tests, guard tests per path, byte-identical reruns. |
| VI Honest quality | Pass | Agreement stated as one listener on these renders; no claim beyond research.md section 7. |
| VII Privacy and licence | Pass | Owner picks stay local (personal preference data); only aggregates and hashes committed. |
| CLAUDE.md owner amendment 2026-12-18 | Pass | No optimisation against a range profile until a passing record exists (FR-015/016). |

Post-design re-check: Pass.

## Project Structure

### Documentation

```text
specs/3707-mg-3707-cross-genre-chart-gate/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md, contracts/gate-record.md
├── checklists/
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/range_gate.h       # gate, coverage, agreement, guard (new)
src/analysis/range_gate.cpp                     # new
src/analysis/chart_analysis.cpp, analysis report # target_allowed + gate state for range profiles
src/cli/studio/studio_range.cpp                  # gate | coverage | agree subcommands (file from MG-3706)
src/evolution/campaign.cpp, staged_campaign.cpp  # guard at job validation
src/mcp/tools/evolution_tools.cpp                # guard for evolve_* tools taking weights
src/cli/suggest.cpp                              # guard (range refusal from MG-3706 stays first)
src/cli/studio/studio_chart.cpp                  # guard for `studio chart headroom`
src/cli/factory*.cpp                             # guard wherever a weight profile ranks or accepts candidates
resources/analysis/range/gate-<genre>-v1.json + resources/MANIFEST.json
tests/analysis/range_gate_check.cpp, range_guard_check.cpp
tests/resources/analysis/range/gate/            # synthetic scored tables, picks, key, rotations
```

**Structure Decision**: one new core unit beside MG-3706's; the guard lives in core so CLI, MCP and evolution share it.
The list of guarded call sites is fixed by a search for every `weightProfileFor` caller that ranks or raises (research.md R5).

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Nested CV with an in-fold best-metric baseline | research.md 3-4 requires baselines in outer folds | A single holdout gives AUC CI about ±0.12, too wide to compare |
| Guard at many call sites | The amendment covers the optimiser and the factory | One call site would leave MCP and campaigns open |
