# Implementation Plan: MG-4146 An AI edit applied in the studio is recorded as the model's work

**Branch**: `fix/mg-4146-4147-authorship` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Applying an AI candidate (AI panel, candidate list, MCP chart patch, chart repair) and Create store the person's approval
with a provider naming the model (`req.provider`, which the workspace already allows for approvals). The two readers that
decide "written by a model" (the roll's authorship tracker and the export's AI mark) already treat a stored provider as
model work, so new versions need no reader change. For versions stored before (approvals without a provider), both readers
take an optional lookup that reads the kept candidate named in the version's reason; it never writes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) · **Dependencies**: none new · **Storage**: the song workspace (no schema
change; the provider field exists since MG-378/MG-2887) · **Testing**: Qt Test offscreen in `mg_studio_tests` (studio
document, AI panel with a scripted mock provider, candidate list, MCP server in process, studio CLI in process) ·
**Platform**: Windows x64 of record; Linux/macOS unchanged · **Constraints**: `mg_core` stays Qt-free; no provider call; no
stored record rewritten; undo and `candidate_record.cpp` untouched (slot 6).

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | C++/CMake only; no new tooling. Pass |
| II Offline, deterministic core | Workspace and orchestration stay Qt-free; the lookup reads stored records only. Pass |
| III Modular engines | The lookup is a hook type in the workspace layer, built by orchestration (no upward dependency). Pass |
| V Proportionate verification | One test per AC on the person's way, each with a planted fault. Pass |
| VI Honest quality | A version is never shown as the person's when a model wrote it; unknown stays unknown. Pass |
| VII Provenance | The approver stays the person; the model is named; old records are read, never rewritten. Pass |
| Studio 2.0 human control | Apply stays the person's action; nothing is sent; no silent fallback. Pass |

## Design

1. **Workspace (Qt-free)**, `include/midigenesis/workspace/ai_provenance.h` + `src/workspace/ai_provenance.cpp`:
   - `kUnknownModel = "unknown-model"`; `modelLabel(raw)`: the label reduced to the provider rules (printable ASCII, no
     space, `@` or backslash → `-`; at most 128 bytes); empty or key-like → `unknown-model`.
   - `ApprovalAuthor {Person|Model|Unknown, model}` and `ApprovalAuthorLookup` (a function of `RevisionMetadata`,
     nullopt = not an old candidate approval).
   - `aiProvenanceMark(service, snap, lookup = {})`: a lookup answer Model counts as model-written; `unknown-model` is
     listed as "unknown model".
2. **Chart import** (`chart_project`): `importChart(..., options, provider = nullopt)`: with a provider the version is
   kind approval with an approve decision and the provider; without one it is unchanged.
3. **Orchestration** (`candidate_flow`): `candidateModel(const FlowCandidate&)` (the model label of AI work, else nullopt);
   `apply` sets `req.provider = {"candidate.<source>", label}` for AI work; `approvalAuthorLookup(service)` builds the
   lookup (lazy, one CandidateFlow per branch, reason parsed for `[candidate <id>]`).
4. **Piano roll** (`authorship`): `AuthorshipTracker::update(service, branch, shown, lookup = {})` uses the lookup for user
   approvals without a provider.
5. **Callers**: the AI panel's Create passes `{"ai_verb.create", modelLabel(transport label)}`; the roll editor
   (`pianoroll_edit.cpp`) and `studio export` (`studio_album_export.cpp`) pass `orch::approvalAuthorLookup(service)`.

## Project Structure

```text
include/midigenesis/workspace/ai_provenance.h, chart_project.h    src/workspace/ai_provenance.cpp, chart_project.cpp
include/midigenesis/orchestration/candidate_flow.h                src/orchestration/candidates/candidate_flow.cpp
include/midigenesis/pianoroll/authorship.h                        src/pianoroll/authorship.cpp
src/gui/ai_verb_panel.cpp, src/gui/pianoroll_edit.cpp             src/cli/studio/studio_album_export.cpp
tests/gui/test_mg4146_ai_authorship.cpp                           tests/qt/CMakeLists.txt (links, backlog names)
```

## Complexity Tracking

None: no new dependency, no schema change, no new command or flag.
