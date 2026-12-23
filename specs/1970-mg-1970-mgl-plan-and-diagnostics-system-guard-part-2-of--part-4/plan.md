# Implementation Plan: MGL name validation (MG-1970)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free core function finds invisible code points in the title and reserved names in plan entries; the workspace's
single plan commit path (`ws::compilePlan`, src/workspace/plan_bridge.cpp) refuses a commit with a new finding before
anything is written; plan reading (`mgl::checkPlan` used by `mgl validate`, MCP `mgl.validate` and the studio check)
reports the same findings as warnings. The parser and the compiler are not changed.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (mgl), mg_workspace · **Storage**: none new (refusal
writes nothing) · **Testing**: CTest via `mg_core_tests` check program · **Target Platform**: Windows x64 (record),
Linux/macOS dev · **Project Type**: library + CLI · **Performance Goals**: linear in title and name bytes ·
**Constraints**: parse unchanged, version corpus unchanged, offline · **Scale/Scope**: 4 source files, 1 new header pair,
1 check program

## Constitution Check

| Principle | Result |
|---|---|
| II Offline, deterministic, Qt-free core | pass: the finder lives in mg_core, no I/O |
| IV MIDI correctness | pass: compile output unchanged; the version corpus proves it |
| V Proportionate verification | pass: one test with planted cases plus the existing corpus tests |
| Studio 2.0 durable composition (atomic, validated commits, refusals leave the song intact) | pass: refusal before any write |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/mgl/name_rules.h     # new: NameFinding, nameFindings(doc, parent), invisibleCodePoints(), reservedNames()
src/mgl/name_rules.cpp                   # new (src/CMakeLists.txt globs src/mgl/*.cpp; re-run the configure preset)
src/mgl/editor.cpp                       # mgl::checkPlan (include/midigenesis/mgl/editor.h): warnings joined to the plan check
src/mgl/diagnostic_registry.cpp          # mgl.name.invisible_code_point, mgl.name.reserved
src/mgl/fixits.cpp                       # delete-code-point fix for mgl.name.invisible_code_point (MG-750 text fix form)
src/workspace/plan_bridge.cpp            # compilePlan: refuse ws.plan.name with the findings, before compiledEnvelope
tests/mgl/name_validation_check.cpp      # new check program
tests/mgl/CMakeLists.txt                 # mgl.name_validation
tests/fixtures/mgl/mg1970/               # planted plans
```

**Structure Decision**: a small new mgl module, because the rules are shared by the read path and the commit path and
own a fixed list (contract). The commit refusal sits in the one commit path so every store (studio apply, AI adoption,
CLI `studio`, MCP edits: 11 callers of `compilePlan`) is covered.

## Design notes

- `nameFindings(const Document& doc, const Document* parent)`: walks `doc.title` (UTF-8 decode; invalid bytes are left
  to the existing rules) and the names of `tracks`, `sections`, `themes`, `phrases`, `harmonies`, `patches`. A title
  finding is suppressed when `parent` has an identical title; a name finding when `parent` has an entry of the same kind
  with the same name. Locations come from `doc.titleLoc` and the entries' `loc`.
- The keyword list is `mgl::keywords()` (src/mgl/lexer.cpp `kKeywords`), exact upper case; plus names starting with
  `id:` (only reachable from the JSON form).
- Read path: `parent = nullptr` gives every finding, as warnings (Severity::Warning), so `validate`'s ok/exit stays as before.
- Commit path: after `orch::wb::loadPlan` succeeds, parse the head's plan text (`planViewOf(bridge.head().envelope).planText`,
  empty for a song without a plan) as the parent and call `nameFindings`; any finding returns
  `R::fail("ws.plan.name", ...)` naming each code point (U+XXXX NAME, position) or reserved name and entry kind. Nothing
  is written, so the song keeps its revision.
- Code point names: a fixed table for the listed code points only (contract), no Unicode database.
- Messages pass through `sanitizeText`, so the invisible character itself is never printed raw.

## Planted faults (for tasks)

- F1: check names only, not the title → the U+200B title is stored.
- F2: drop the parent comparison → an old song with an existing reserved name cannot be edited.
- F3: compare reserved names without case → a track named `rhythm` is refused.
- F4: run the commit check after the write → the revision advances on refusal.

## Complexity Tracking

None.
