# Implementation Plan: Factory judge hold rules and rule sets (MG-3670)

**Branch**: `feat/mg-3657-factory-post` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-3657 factory judge with two named rule sets (`judge-400`, `judge-strict`), the unreadable-line and warnings
guards that tell them apart, a rule id on every guard, the constants hash over the rule set, and the facts the harness wrote
(roles, own, doubles, industrial tuning). `factory post --rules` chooses the set; under judge-400 a chart with 1-4 check
errors is still compiled.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: mg_core only (chart check MG-3593, chart
compiler MG-3571) | **Storage**: song folders of MG-3657 | **Testing**: CTest (`analysis.factory_judge_*`,
`cli.factory_post`) | **Target Platform**: Windows x64 (Linux, macOS dev) | **Project Type**: library + CLI |
**Performance Goals**: judging one song well under a second | **Constraints**: Qt-free core, offline, no Python, thresholds
unchanged | **Scale/Scope**: one song per call.

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Local-first, offline, deterministic: no network, no model call, deterministic judge. PASS
- III Modular: judge stays in analysis/, post-step in orchestration/, CLI in its own file. PASS
- IV Verified MIDI: judge-strict keeps midi-export bytes; judge-400 builds are recorded as such (FR-004). PASS
- V/VI Honest verification: planted pass/fail per rule; guards are guards, never quality claims. PASS
- VII Provenance: rule set and constants hash recorded per song. PASS

## Project Structure

```text
include/midigenesis/analysis/factory_judge.h     # RuleSet, ChartFindings, Facts; judgeSong(view, profile, rules, findings)
src/analysis/factory_judge.cpp                   # unreadable, warnings guards; rule ids; facts; constants over rule set
include/midigenesis/orchestration/factory_post.h # PostOptions::rules
src/orchestration/factory_post.cpp               # build under judge-400 with 1-4 errors; rule_set in post.json
src/cli/factory_post_cli.cpp                     # --rules judge-400|judge-strict
tests/analysis/factory_judge_check.cpp           # cases rulesets, facts
tests/cli/factory_post.cmake                     # --rules on a chart with 2 planted errors
docs/cli/README.md                               # --rules
```

**Structure Decision**: extend the MG-3657 files; no new module.

## Complexity Tracking

None.
