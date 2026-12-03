# Implementation Plan: Whole-mix register planner

**Branch**: `feat/mg-638-register-planner` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/638-mg-638-whole-mix-register-planner/spec.md`

## Summary

A deterministic, Qt-free register planner (research EP-17) with two cores and three surfaces:

1. **Score core** (`mg::arrange`, `register_planner.h`): measures register collisions exactly as the product metric
   `arrangement.register_collisions` does, lists per-pair overlap flags, and proposes whole-octave shifts per pitched
   track (coordinate descent over {0, -12, +12, -24, +24}, accepted only when the colliding-note count strictly falls),
   keeping notes inside each track's gate range, the bass lowest and locked tracks/notes fixed.
2. **Plan core** (`mg::mgl`, `register_plan.h`): builds up to five candidate whole-mix REGISTER layouts for an MGL
   plan (role-lane layout for every engine track; role-lane layout only for engine tracks without REGISTER; octave
   layout derived from the score core on the compiled song; lanes plus octaves; lanes with comping parts in the
   under-melody band D2..D4), widens bands to the engines' measured minimums inside
   the gate range, compiles the current plan and each candidate over fixed seeds, and suggests the candidate with the
   lowest mean collision rate only when it is strictly lower than the current one. The proposed plan is returned as
   a new document and canonical text; the input is never modified.
3. **Surfaces**: CLI `midigenesis mgl registers`, MCP tool `mgl.registers` (read-only), studio Tools > Register
   planner dialog (review; one approval on Apply through `StudioDocument::approve`).

Proof of acceptance: `scripts/register_layout_measure.py` measures the 16 lab songs read-only (as written, and with
REGISTERs removed) before/after through the Release CLI, evidence in `.autonomy/evidence/MG-638/`; CTest covers a
committed fixture plan and score cases.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 for the measuring script and checks
**Primary Dependencies**: mg_core (mgl parser/semantic/arrangement/compiler, generators registry, theory instrument
catalogue), mg_mcp (tool registry), Qt 6 Widgets (studio dialog only)
**Storage**: none new; studio acceptance goes through the existing song workspace approval
**Testing**: core standalone check program in `mg_core_tests` (CTest `core.register_planner`), MCP unit test in the
existing MCP test (`test_mcp_registry`), studio offscreen test in `mg_studio_tests` (`gui.register_planner`), CLI
smoke via CTest, golden refresh of the MCP catalogue/interop fixtures
**Target Platform**: Windows x64
**Project Type**: desktop app + CLI + MCP server over one Qt-free core
**Performance Goals**: plan mode bounded by (1 + candidates) x seeds compiles = at most 18 compiles; score mode
precomputes per-note collision masks once (O(sum Na*Nb) over time-overlapping pairs) and evaluates each shift in
O(notes x tracks)
**Constraints**: core Qt/network-free; deterministic; never mutates inputs; no persisted state
**Scale/Scope**: songs up to the MGL compile limits; overlap list capped at 64

## Constitution Check

- I Native toolchain: MSVC/CMake presets only. PASS.
- II Offline deterministic core: pure functions in mg_core; fixed seeds; no network. PASS.
- III Modular engines: uses the existing registry and `probeEngine` (MG-619); no new engines. PASS.
- IV MIDI correctness: octave shifts keep notes in 0..127 and inside the gate range; compiled candidates are only
  measured. PASS.
- V Test-first: red-phase log before implementation (`.autonomy/evidence/MG-638/red-phase.log`). PASS (planned).
- VI Honest metrics: collisions are guards; before/after measured from actual compiles; no listening claims. PASS.
- VII Provenance/privacy: lab plans read-only; nothing copied into tests (fixture plan written fresh). PASS.
- Studio 2.0 human control: proposals only; one approval through the durable workspace; stale/lock refusals from
  the service; locked tracks/notes never shifted. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/638-mg-638-whole-mix-register-planner/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/register-planner.md
├── checklists/requirements.md, checklists/planner.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/arrange/register_planner.h   # score core (new)
src/arrange/register_planner.cpp                  # (new)
include/midigenesis/mgl/register_plan.h           # plan core (new)
src/mgl/register_plan.cpp                         # (new)
src/cli/mgl_cli.cpp                               # + `mgl registers` (additive)
src/mcp/mgl_tools.cpp                             # + `mgl.registers` (additive)
src/gui/register_planner_dialog.{h,cpp}           # studio review dialog (new)
src/gui/mainwindow.cpp                            # + Tools > Register planner... (additive)
tests/core_standalone/register_planner_check.cpp  # core checks (new)
tests/fixtures/mgl/register_planner/*.mgl         # fixture plans (new)
tests/gui/test_register_planner_dialog.cpp        # studio offscreen test (new; location per existing layout)
tests/unit/test_mcp_registry.cpp                  # + mgl.registers cases (additive)
scripts/register_layout_measure.py                # lab measurement (new)
docs/round3/ux/capability-map.md                  # + actionRegisterPlanner row
docs/reference/ ... (CLI reference row if one lists mgl subcommands)
```

**Structure Decision**: score logic in `arrange` (already hosts Qt-free score read models), plan logic in `mgl`
next to the lint it reuses (`probeEngine`, gate range rules). Surfaces only adapt.

## Thread and transaction boundaries

- Core functions are pure and synchronous. The studio dialog computes on the GUI thread when opened (score mode is
  cheap: no compile) and holds a copy of the composition and the revision token captured at open.
- Apply calls `StudioDocument::approve(proposed, tokenAtOpen, "Register layout")`: one version and one undo step;
  stale (song changed) and locked refusals come from the existing service; the dialog shows the refusal and stays
  open. Nothing is persisted otherwise.
- CLI `--out` writes atomically (`writeTextAtomic`) to a path different from the input.

## Complexity Tracking

No constitution violations.
