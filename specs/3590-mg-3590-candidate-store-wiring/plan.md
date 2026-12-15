# Implementation Plan: Candidate store, theme clone and person-only promotion wired into the studio and MCP

**Branch**: `feat/mg-3588-3592-proof-d` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

Persist the MG-3578 record through the existing MG-363 workspace candidate storage as `mg.candidate/2`, and route every
product path that proposes a change (AI verbs, Use variant, generate tools, autonomy) through one Qt-free
`CandidateFlow` (keep → reserve → commit → confirm/release → undo). The studio gets a candidate list with Apply, Discard
and Undo; MCP candidate tools return the full record; the theme clone is called automatically for cell-scoped motif
edits; promotion and merge stay person-only.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (generators/candidate_record, generators/edit, mgl theme_isolation, orchestration
candidate_store MG-363, orchestration autonomy, workspace service), mg_mcp (workspace_tools candidate tools, write_class),
mg_gui (panels Use variant, candidate_browser_panel)
**Storage**: workspace candidate storage (blobs + records), versioned `mg.candidate/2`
**Testing**: Qt-free `core.candidate_flow` (persist/restore, apply/undo, sibling, altered, stale, orphan, legacy read,
autonomy draft-only, theme clone in result); MCP `mcp.candidate_record_tools`; GUI `gui.candidate_flow` (offscreen: Use
variant through the store, list/apply/discard/undo)
**Target Platform**: Windows x64 of record; Linux and macOS compile
**Project Type**: desktop application + libraries + MCP server
**Performance Goals**: listing 500 candidates under 1 s; apply under 1 s for a 32-lane song
**Constraints**: one durable store; no MCP tool added; existing project fixtures open unchanged; MG-3578 rules unchanged
**Scale/Scope**: hundreds of candidates per song

## Constitution Check

- Studio 2.0 single durable workspace, atomic commits, stale refusal: pass (one store; commit with base token).
- II Deterministic core: pass. VII Provenance: pass (records carry tool, version, parameters, seed; no prompts or
  credentials). Qt-free mg_core: pass (CandidateFlow in orchestration).
- Preserve historical fixtures: pass (v1 records read unchanged; no fixture rewrites).

Post-design re-check: pass.

## Project Structure

```text
specs/3590-mg-3590-candidate-store-wiring/ plan.md research.md data-model.md quickstart.md contracts/candidate-flow.md tasks.md
```

```text
include/midigenesis/orchestration/candidate_flow.h   NEW  CandidateFlow: keep, list, apply, discard, undo over the store + workspace
src/orchestration/candidates/candidate_flow.cpp      NEW
src/orchestration/candidates/candidate_store.cpp     EDIT mg.candidate/2 write and read; v1 read as legacy; orphan state
src/orchestration/autonomy/autonomy_loop.cpp         EDIT kept steps become candidates on the draft branch
src/orchestration/variants/variant_jobs.cpp          EDIT variant adoption kept as a candidate (tool variant.use)
src/mcp/tools/workspace_tools.cpp                    EDIT candidate.create/list/discard return the full record
src/mcp/tools/generator_tools.cpp (+ other generate-class tools) EDIT stage through CandidateFlow; cell-scoped motif edits clone the theme
src/gui/panels.cpp                                   EDIT Use variant through CandidateFlow (variant.* refusals kept)
src/gui/candidate_browser_panel.cpp                  EDIT list (id, source, tool, scope, state, legacy), Apply (diff first), Discard, Undo
tests/core/test_candidate_flow.cpp                   NEW  core.candidate_flow
tests/mcp/test_candidate_record_tools.cpp            NEW  mcp.candidate_record_tools
tests/gui/test_candidate_flow_gui.cpp                NEW  gui.candidate_flow
```

**Structure Decision**: one Qt-free flow object owns the order of store and workspace calls so every caller gets the same
refusals and the same atomicity.

## Complexity Tracking

None.
