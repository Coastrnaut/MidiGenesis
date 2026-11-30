# Tasks: MG-143 Revised architecture contracts

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/arch-check-cli.md, quickstart.md
**Tests**: required (constitution §V).

## Phase 1: Setup

- [x] T001 Create `docs/architecture/adr/` and `.autonomy/evidence/MG-143/`

## Phase 2: Foundational tests (red first)

- [x] T002 Write `tests/scripts/test_arch_check.py` (stdlib unittest) building temp repo trees with the real rules file and ADRs copied in: clean tree passes; seeded violations each fail naming rule and location — (1) `src/core/x.cpp` includes `<QString>`, (2) `src/generators/y.cpp` includes `<winsock2.h>`, (3) `src/mgl/z.cpp` includes `"midigenesis/qt/llm.h"`, (4) `src/CMakeLists.txt` links `midigenesis` to `Qt6::Core`, (5) core `mg_core` links `Qt6::Gui`, (6) `midigenesis_mcp` links `mg_gui`; plus transitive (CLI links `mg_gui`), commented include ignored, ADR with status Proposed rejected, rule citing missing ADR rejected
- [x] T003 Register `governance.architecture_negative` and `governance.architecture` (`scripts/arch_check.py`) in `tests/CMakeLists.txt` in the block that runs in every preset; record failing run to `.autonomy/evidence/MG-143/red-phase-test.log`

## Phase 3: User Story 1 - Enforced boundaries (P1) MVP

- [x] T004 [US1] Write `docs/architecture/dependency-rules.json` (layers core/service/toolservice/studio/cli with paths and targets; include rules for core: Qt headers `^Q[A-Za-z]|^Qt[A-Z]`, network headers per spec clarification, project headers `midigenesis/(qt|gui|mcp)/`; include rules for service (`src/qt`, `include/midigenesis/qt`: no `midigenesis/(gui|mcp)/`, no Qt Widgets headers), CLI (`src/cli`: no Qt headers, no `midigenesis/(qt|gui|mcp)/`) and tool service (`src/mcp`: no `midigenesis/gui/`, no Qt Widgets headers) per FR-008; link rules: mg_core and midigenesis forbid `Qt6::.*|mg_qtsupport|mg_gui` transitively; midigenesis_mcp forbids `mg_gui|Qt6::Widgets|Qt6::Gui`; each with `adr`)
- [x] T005 [US1] Implement `scripts/arch_check.py` per contract (comment/string stripping, multi-line `target_link_libraries`, transitive closure over project targets, missing layers/targets inert)

## Phase 4: User Story 2 - Decisions recorded (P1)

- [x] T006 [US2] Write ADRs 0001–0006 in `docs/architecture/adr/` (Status Accepted, Context, Decision, Consequences, Rules) and validate them in `arch_check.py`
- [x] T007 [US2] Update `docs/architecture/boundaries.md` with the round-2 layer diagram, allowed directions (spec FR-008) and links to the ADRs and rules file

## Phase 5: Polish

- [x] T008 Full Debug/Release/core CTest green; commit; gate MG-143; ledger (divergence if MG-142 still open); push

## Dependencies

T001 → T002 → T003 (red) → T004 → T005 → T006 → T007 → T008.

## Implementation Strategy

MVP = US1 checker + rules; US2 records the reasoning.
