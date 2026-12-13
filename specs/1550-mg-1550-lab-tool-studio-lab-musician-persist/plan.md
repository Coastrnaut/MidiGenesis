# Implementation Plan: MG-1550

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-12 · **Lane**: macOS music lane (src/generators and its tests)

## Technical Context

C++20, `mg_core` (Qt-free, network-free). Change in `generateDrums` (`src/generators/rhythm_arrangement.cpp`), the
`DrumSpec` (`include/midigenesis/generators/generators.h`) and the six `drums_*` registry entries
(`src/generators/catalog.cpp`). MG-1550 and MG-1493 share one opt-in switch, `rules` 2, as the lead asked
(2026-12-12 21:19: "a new strategy version; the old one stays").

## Design

- `DrumSpec::rules` (default 1) and `kDrumRulesLatest = 2`. Rules 1 keeps the exact expressions and random draws of
  before, so every stored song, seed, fixture and fingerprint keeps its notes; the strategy `version` stays 2.
- Every `drums_*` engine declares an opt-in integer parameter `rules` [1, 2], default 1. People reach it through
  `midigenesis preview drums_<style> --param rules=2`, the AI through MCP `generator.drums`/`generator.run`
  `params` and through MGL/AI role parameters; the song builder keeps 1 unless a role parameter sets it.
- Rules 2 masks the step pattern after it is built and before hits are written (see spec FR list).

## Constitution Check

Qt-free core: yes. No network. Existing outputs byte-identical (rules 1 default). Tests written and compiled, not
run (owner 2026-12-12). No artist imitation. Pass.

## Files

`include/midigenesis/generators/generators.h`, `src/generators/rhythm_arrangement.cpp`, `src/generators/catalog.cpp`,
`tests/core_standalone/drum_rules_check.cpp`, `tests/generators/CMakeLists.txt`,
`tests/resources/generated/reference/catalog/strategies.md` (parameter column of the six drum rows).
