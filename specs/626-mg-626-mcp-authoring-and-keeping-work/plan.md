# Implementation Plan: MCP authoring and keeping work

**Branch**: `feat/mg-626-mcp-authoring` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/626-mg-626-mcp-authoring-and-keeping-work/spec.md`

## Summary

Four MCP additions (research EP-7, MCP trial P1-P3), all in the Qt-free toolservice layer `mg_mcp`:

1. `mgl.compile_candidate` (built-in, candidate write): MGL text -> candidate. Session target: parse + compile with
   the existing compiler (over the opened project's score when a project id is given, so its locks are kept), lock
   audit with `orch::lockViolations`, stored through a new `WorkspaceSessions::storeCandidate`. Without a project id a
   session-only project (opaque `p_` id, no file, empty base) is created by `WorkspaceSessions::createSessionProject`.
   Song target (`base_revision`): the MG-328 compile path (`orch::wb::loadPlan` over the head score,
   `ws::compiledEnvelope`) and the MG-331 staging path (`ws::saveCandidate` as `agent:assistant` on a draft branch).
2. `evolve.refine_keep` (built-in, candidate write): the same handler body as `evolve.refine` (shared function), then
   stores the best state as a session candidate (`origin = evolve_refine`, replay = the request).
3. Transaction operations documented in the `transaction`/`patch` property descriptions of `candidate.create`,
   `edit.preview` and `edit.apply` from one table (`mgl::txOpDocs()`... kept in `mg_mcp` as `transactionOpsDoc()`),
   checked by a test against `mgl::loadTransactionJson`.
4. `song.export` (song-workspace hosts only, read): returns the approved candidate as canonical MGL text and an SMF
   (base64 + SHA-256) when the person's `approval` version with the same content hash exists on the candidate's
   origin branch after the candidate; otherwise `mcp.song.not_approved`, nothing returned.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets

**Primary Dependencies**: mg_mcp (tool registry, workspace sessions, song tools), mg_core (mgl parser/compiler,
orchestration lockViolations and workbench plan loader, workspace service/bridges, midi SMF writer)

**Storage**: session candidates in memory (unchanged model); song candidates through the existing workspace service
(draft branch, one agent_patch version) - no new storage, no schema change

**Testing**: Qt-free `mg_core_tests mcp_authoring_core_check` (core and full presets; real McpServer over an
in-memory song workspace and over a temp-root session workspace), QtTest additions to `test_mcp_evolution`
(refine_keep) and regenerated MCP catalogue/interop fixtures

**Target Platform**: Windows x64

**Project Type**: library + MCP server tools

**Performance Goals**: compile of a fixture plan well under the 10 s tool budget

**Constraints**: mg_core and mg_mcp stay Qt/network free; no path arguments; no file writes; bounded results

**Scale/Scope**: 3 new tools, 3 schema description changes, 2 new WorkspaceSessions methods

## Constitution Check

- I Native toolchain: C++20/MSVC/CMake only. PASS.
- II Local-first, offline, deterministic: no network; compile and refinement deterministic from seed. PASS.
- III Modular/safe integrations: tools are typed, closed schemas, no shell/file/network tools. PASS.
- IV MIDI correctness: SMF from the existing writer; test parses it back. PASS.
- V Test-first: red-phase log before implementation (.autonomy/evidence/MG-626/). PASS (planned).
- VI Honest quality: the person's approval is simulated in tests and labelled; no listening claims. PASS.
- VII Provenance/privacy: no paths or credentials in results; MIT preserved. PASS.
- Studio 2.0 human control: agents never approve, merge, change locks or write main; candidates persisted before
  display through the one service commit path. PASS.

## Divergence note

Predecessor MG-625 is not recorded; this feature touches disjoint files (src/mcp, include/midigenesis/mcp, tests
core_standalone/unit MCP, docs/mcp) and does not depend on it. MG-619's `mgl.lint` lives in the same file family; the
new tool is placed in `src/mcp/authoring_tools.cpp` to keep `mgl_tools.cpp` untouched.

## Project Structure

```text
include/midigenesis/mcp/workspace.h      # Candidate.origin, createSessionProject, storeCandidate, registerAuthoringTools
include/midigenesis/mcp/tool_registry.h  # (ToolContext unchanged)
src/mcp/workspace.cpp                    # the two new session methods
src/mcp/authoring_tools.cpp              # NEW: mgl.compile_candidate, transactionOpsDoc()
src/mcp/evolution_tools.cpp              # evolve.refine_keep (shared refine body)
src/mcp/workspace_tools.cpp, edit_tools.cpp  # documented ops in descriptions
src/mcp/song_workspace_tools.cpp         # song.export
src/mcp/tool_registry.cpp                # register authoring tools in builtinRegistry
src/mcp/CMakeLists.txt (or src/CMakeLists) # add authoring_tools.cpp
tests/core_standalone/mcp_authoring_check.cpp  # NEW Qt-free journey + negatives
tests/workspace_bridges.cmake            # register core.mcp_authoring_standalone
tests/unit/test_mcp_evolution.cpp        # refine_keep
docs/mcp/tool-catalog.md, docs/mcp/protocol.md, tests/fixtures/mcp/interop/*.expected.jsonl
```

## Complexity Tracking

- One tool with two targets (session vs song) instead of two tools: keeps the research name `mgl.compile_candidate`
  for both hosts; the built-in registry and the song registry are combined in the workspace host, so two tools with
  one name are impossible. Target conflicts are refused explicitly.
