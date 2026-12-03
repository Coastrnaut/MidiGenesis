# Implementation Plan: MGL plan lint

**Branch**: `feat/mg-619-plan-lint` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/619-mg-619-mgl-plan-lint/spec.md`

## Summary

A Qt-free lint over a parsed MGL plan (`mg::mgl::lintPlan`) with eleven deterministic rules (research EP-24, pilot
P0/P1a, lab songs2), each finding carrying rule id, severity, location, message and fix hint. Two front ends: the CLI
flag `midigenesis mgl validate --lint [--json]` and one strict read-only MCP tool `mgl.lint`. Engine facts (register
minimum, how long an engine holds notes) are measured by probing the registered engine with the catalogue fixture
input, so no engine table is duplicated; the gate range is read from the same source the hard gate uses.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets

**Primary Dependencies**: mg_core modules mgl (parser, semantic, timeline, harmony, motif, arrangement), generators
(GeneratorRegistry, catalogue fixture input), theory (instrument ranges); mcp tool registry for the MCP tool

**Storage**: none (pure function; nothing persisted)

**Testing**: Qt-free `mg_core_tests mgl_lint_check <fixture dir>` (core and full presets), CLI CTest cases via the
existing `mg_mgl_cli` helper, QtTest additions in `tests/unit/test_mcp_registry.cpp` for the MCP tool, regenerated
MCP catalogue/interop fixtures

**Target Platform**: Windows x64

**Project Type**: library + CLI + MCP tool

**Performance Goals**: a pilot-size plan (8 sections, 9 tracks) lints in under 1 s (engine probes are cached per
engine/role/register)

**Constraints**: mg_core stays Qt/network free; lint never mutates the plan; bounded output (100 findings + 1)

**Scale/Scope**: 11 rules; plans up to the parser limits

## Constitution Check

- I Native toolchain: MSVC/CMake only. PASS.
- II Local-first deterministic core: lint is in mg_core, offline, deterministic (fixed probe seed 619). PASS.
- III Modular engines: engines are probed through the public registry; no engine code changed. PASS.
- IV MIDI correctness: no MIDI output changed; compile path untouched. PASS.
- V Test-first: red-phase log before implementation (`.autonomy/evidence/MG-619/red-phase.log`). PASS (planned).
- VI Honest quality: lint findings are guards, not quality judgements; the P0 round-1 fixtures are reconstructions
  from the revision log and are labelled as such. PASS.
- VII Provenance: fixtures are the lab's own MGL text (project material); no copied music. PASS.
- Studio 2.0 rules: no workspace mutation; read-only MCP tool (`mgl.read`, read_only). PASS.

## Divergence notes

- Predecessor MG-618 (gate failure reasons, PROGRAM-aware gate ranges) is not built. Lint reads the gate range through
  one helper (`gateRange` in `src/mgl/lint.cpp`, currently `theory::defaultInstrumentFor(role)`, the same call
  `analysis::hardGate` makes); when MG-618 lands that helper must call MG-618's range function so lint and gate agree.
- MG-616 (repaired corpus) is not built: lint is run over the current corpus in the test as a documented baseline
  (findings expected); the "repaired corpus reports nothing" assertion is completed after MG-616.
- The P0 round-0/round-1 plans were not committed by research; fixtures are reconstructed from the final plans and the
  revision log of `docs/lab/ep-pilot/REPORT.md` section 2. The P1a refused Qwen plans were not kept (F-P1-2); their
  classes are reproduced as fixtures.

## Design

- `include/midigenesis/mgl/lint.h`, `src/mgl/lint.cpp`: `lintPlan`, `formatLintFinding`, `lintReportJson`,
  `probeEngine`, `lintRules`. Contract: [contracts/lint.md](contracts/lint.md).
- Rules that need a semantically valid plan (band, loop length, section length, strong beats) run only when
  validation, timeline, arrangement and harmony realization succeed; otherwise they are listed as skipped.
- Sustained harmony part: role in {pad, strings, chords, piano, guitar, other}, engine cell (not a THEME), probed mean
  polyphony >= `kSustainedPolyphony` (0.75) in its register. Band overlap: overlap > 50% of the narrower register in
  the same section. Threshold justification with measured values in [research.md](research.md).
- CLI (`src/cli/mgl_cli.cpp`, `cmdValidate`): `--lint` runs lint after `previewCompile` on the same document (also
  when validation fails, so structural findings reach the author); prints `formatLintFinding` lines to stdout and `lint errors=N warnings=M`; `--json`
  prints `lintReportJson`. Exit: validation code if validation failed, else 5 (validation class) if lint errors, else 0.
- MCP (`src/mcp/mgl_tools.cpp`): tool `mgl.lint`, capability `mgl.read`, read_only, input `{source}` (same strict
  schema as mgl.validate), output `{ok, parseOk, findings[], rulesSkipped[]}` (additionalProperties false). Parse
  failure returns `parseOk=false`, the parse diagnostics as findings with rule `mgl.parse`.
- Shared-file edits kept minimal: mgl_tools.cpp (one tool), mgl_cli.cpp (one flag), tests/CMakeLists.txt (tests),
  docs/mcp/tool-catalog.md and the two MCP interop expected fixtures (generated tool list), docs/mgl/README.md (CLI
  usage line).

## Project Structure

### Documentation (this feature)

```text
specs/619-mg-619-mgl-plan-lint/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lint.md
├── checklists/requirements.md, checklists/lint.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/mgl/lint.h        # new
src/mgl/lint.cpp                      # new (mg_core)
src/cli/mgl_cli.cpp                   # --lint flag
src/mcp/mgl_tools.cpp                 # mgl.lint tool
tests/core_standalone/mgl_lint_check.cpp   # new, Qt-free
tests/fixtures/mgl/lint/{rules,p0,p1a,songs2}/*.mgl
tests/CMakeLists.txt                  # core + CLI tests
tests/unit/test_mcp_registry.cpp      # MCP tool test
```

## Complexity Tracking

None.
