# Implementation Plan: MG-442 Arrangement templates

**Branch**: `442-mg-442-arrangement-templates` (worktree branch `worktree-agent-a3139ac6dc0c37cfe`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/arrange/templates.h` / `src/arrange/templates.cpp` (module `arrange`, mg_core): catalog
summaries and filters over the unchanged MG-251 catalog (`gen::arrangementTemplates()`), and `adaptToTemplate()`, a pure
function that re-arranges the song's own material into the template's sections (source mapping by type, then closest
energy; repeat/cut; role filtering; key continuity; unique note ids) and reports the mapping, totals, notices and the
locks the alternative would break (`orch::lockViolations` plus lock-summary equality, the workspace's own rule).
`include/midigenesis/arrange/template_alternative.h` / `src/arrange/template_alternative.cpp` stores the result without
overwriting: `saveTemplateAlternative()` creates an Alternative branch by the person forked at the previewed head and
commits one manual-edit version there (main untouched); `writeTemplateAlternativeFile()` writes a new `.mgproj` and
refuses existing paths (legacy mode). The Qt `ArrangementTemplatePanel` (undocked) browses, previews and creates.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-251 catalog (`generators/arrangement_templates.h`), MG-322 workspace service
(`createBranch`, `commit`, `snapshot`), MG-320 envelope (`envelopeWithScore` via the MG-327 bridge helpers), MG-432
`tl::songFingerprint`, MG-437 ownership rule (onset bar), `orch::lockViolations` / `lockSummaryOf`.

**Storage**: no schema change. Alternative = one revision on a new `alternative` branch (existing tables); legacy = a
new `.mgproj` written with `saveProject` after an existence check.

**Testing**: `core.arrangement_templates` (Qt-free; catalog listing/filter oracle; adaptation oracle on hand-built
songs; every catalog template x fixtures validates with exact section/bar totals and unique ids; locks refused;
meter-varies refused; stale refused; workspace on the in-memory store: main head token/hash unchanged, new alternative
branch with one user manual_edit revision equal to the adaptation, unique names on repeat, read-only refused with no
branch; file: existing path and open-song path refused, new file loads equal; 100,000-note song x longest template
timing printed). `test_arrangement_template_panel` (Qt): list/filter/detail, preview text, create in legacy (file) and
attached (workspace) modes, document unchanged (token, undo state), keyboard access and accessible names.

**Target Platform**: Windows x64. **Project Type**: core extension + Qt widget.

**Performance Goals**: adaptation O(material x repeats + sections); one pass bucketing items by source section.

**Constraints**: Qt-free and network-free core; nothing mutates the open song; the alternative is committed by the
person (Actor::user, ChangeKind::ManualEdit), never by an agent, never to main.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets only. |
| II Qt-free offline core | Pass: arrange module links mg_core only; no network. |
| III Modular engines | Pass: catalog reused unchanged; adaptation is a separate module. |
| IV MIDI correctness | Pass: integer ticks; ownership by onset bar; exact bar arithmetic with one meter. |
| V Test-first | Pass: red-phase log before implementation. |
| VI Honest quality | Pass: no musical-quality claim; timing recorded as measurement only. |
| VII Provenance | Pass: S620 registered; templates are generic forms (MG-251). |
| Studio 2.0 | Pass: one durable workspace path (service commit), stale + lock checks before storing, main never changed. |

Post-design re-check: pass.

## Project Structure

```text
specs/442-mg-442-arrangement-templates/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/template-adapt.md
include/midigenesis/arrange/templates.h, include/midigenesis/arrange/template_alternative.h
src/arrange/templates.cpp, src/arrange/template_alternative.cpp (added to the mg_core arrange sources)
src/gui/arrangement_template_panel.{h,cpp}
tests/core_standalone/arrangement_templates_check.cpp, tests/arrangement.cmake, tests/gui/test_arrangement_template_panel.cpp
docs/round3/research/mg-442-arrangement-templates.md, docs/round3/ux/capability-map.md (rows)
```

## Thread and transaction boundaries

UI thread. Adaptation is pure and synchronous. Storing is one `createBranch` plus one `commit` on the workspace
service (the service's own transactions); refusals checked before the branch is created (stale fingerprint/token,
locks, envelope validity) so a refusal leaves nothing behind; a commit failure after branch creation leaves an empty
alternative branch at the base head (reported, harmless, never main).

## Complexity Tracking

No violations.
