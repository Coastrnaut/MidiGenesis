# Implementation Plan: The architecture check finds indirect forbidden dependencies

**Branch**: `feat/g-leftovers` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2005-mg-2005-build-gate-and-release-system-guard-part-2/spec.md`

## Summary

`mg_repo_check architecture` keeps its direct pass and gets a second pass per include rule: a breadth-first walk from the
files of the layer through repository files outside it. Link edges unwrap generator expressions and follow aliases. The
new option `--indirect` runs the planted indirect cases first and then the present tree; CTest
`governance.architecture_indirect` uses it.

## Technical Context

**Language/Version**: C++20, standard library and the Qt-free JSON reader

**Primary Dependencies**: none new

**Storage**: none; reads source files and `docs/architecture/dependency-rules.json`

**Testing**: planted trees in the check's self-test; CTest `governance.architecture_indirect`, `governance.architecture`,
`governance.architecture_negative`

**Target Platform**: Windows x64 of record; Linux and macOS run the same check

**Project Type**: repository check (tools/repo_check)

**Performance Goals**: the default test limit of 300 s holds; each file is read once

**Constraints**: no process start, no network; direct findings keep text and order; the rule file is not changed

**Scale/Scope**: about 2,000 source files, 10 include rules, 9 link rules

## Constitution Check

*GATE: passed before research and again after design.*

| Principle | Status |
|---|---|
| I. Native toolchains | Pass: portable C++, no platform call |
| II. Local-first, deterministic core | Pass: strengthens the guard of the Qt- and network-free core; sorted walk |
| III. Modular engines | Not touched |
| IV. MIDI correctness | Not touched |
| V. Test-first, evidence-backed | Pass: planted cases; fail check in quickstart.md |
| VI. Honest quality claims | Pass: what an exception lets in is printed, not hidden |
| VII. Provenance and license | Not touched |

## Project Structure

```text
tools/repo_check/checks/architecture.cpp      include walk, link expressions and aliases, planted cases, --indirect
tests/repo_check/batches/mg-2005.cmake        registers governance.architecture_indirect
tests/gate_scope.cmake                        the name in the product gate's list
docs/architecture/README.md                   how the rules are enforced (the sentence on indirect dependencies)
specs/2005-.../contracts/indirect-findings.md output lines
```

**Structure Decision**: extend the one checker; a second program would need the same rules and allow-lists twice.

## Complexity Tracking

None.
