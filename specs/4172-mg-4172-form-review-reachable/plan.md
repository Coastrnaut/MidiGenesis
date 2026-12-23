# Implementation Plan: The form review of a song from the studio command line and over MCP (MG-4172)

**Branch**: `feat/mg-4172-form-review` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4172-mg-4172-form-review-reachable/spec.md`

## Summary

Two thin, read-only routes to the existing MG-214 library review: a studio command `studio analyze form-review` and an
MCP tool `score.form`. Each builds the library's input from what it is given, calls `orch::analyseForm` offline (no
provider in the role context) and puts `orch::formReviewToJson(review)` unchanged in its result. No new analysis.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux/macOS)
**Primary Dependencies**: mg_core (orchestration form specialist, MCP tool registry, studio command registry); no Qt
**Storage**: none written; the studio command reads the song workspace given by `--project` or `--input`
**Testing**: CTest: one Qt-free core check (in process: `studio::run` with a test host, the MCP registry, the library)
and one command-line test of the real executable (`cmake -P`)
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: library plus command line plus MCP server (existing)
**Performance Goals**: the library's cost; a song of up to 64 sections reviews in well under a second (not measured)
**Constraints**: offline, deterministic, read-only, Qt-free (both routes live in mg_core libraries)
**Scale/Scope**: 2 routes, about 150 lines of product code, 2 tests, generated lists refreshed

## Constitution Check

- I Native toolchains: CMake targets only; no new tool. Pass.
- II Local-first, offline, deterministic: the review is called with a default role context (no provider), so nothing is
  sent; same input, same bytes. Pass.
- III Modular, safe integrations: the MCP tool is read-only with no file, shell or network access; it addresses projects
  by id only. Pass.
- IV MIDI correctness: nothing is written. Pass.
- V Proportionate verification: one in-process check per route against the library, one test of the real executable,
  each with a planted fault. Pass.
- VI Honest quality: the review's metrics stay labelled as the library labels them; no quality claim. Pass.
- VII Provenance and privacy: MCP answers use the song's plain names (MG-3551), as every MCP score tool. Pass.

## Design

1. `src/cli/studio/studio_analyze_form_review.cpp` (new, beside MG-920's form-score):
   - `cmdFormReview(Invocation&)`: `inv.service.snapshot(inv.branch())` (default branch `main`, the studio family's
     rule); `mgl::Project{envelope.plan or empty, envelope.score}`; `orch::buildSnapshot(project,
     envelope.constraints, revision.sequence, 0)`; `orch::analyseForm(snap)`; result `{"schema": "mg.form_review/1",
     "branch", "revision" (revision id), "review": formReviewToJson(review), "text"}`.
   - The review's `error` `orch.form.no_sections` becomes the command failure `orch.form.no_sections` (exit 5, the
     validation class: one line in `exitCodeFor` in src/cli/studio/studio_core.cpp, since an unlisted code falls
     through to 3), with no result.
   - Catalogue row: params `{branch}`, output schema (schema, branch, revision, review object, text), side effect
     `read`, base revision `optional`, one example; registered in `studio_commands.cpp` with a declaration in
     `studio_core.h`.
2. `src/mcp/tools/inspection_tools.cpp`: tool `score.form` after `score.sections`: `resolveTarget`; project with
   `score = shown()` (MG-3551 plain names) and the target's plan; `buildSnapshot(project, {}, 1, 0)` (MCP projects
   carry no intent constraints); result `{"revision", "candidate", "review"}`; not paged; read only; `scoreCaps()`.
   A song without sections fails with `orch.form.no_sections`.
3. Generated lists (regenerated in the shared build with their own `--write` commands, never by hand):
   `tests/cli/studio/toolsafety/census.golden.json` (`mg_core_tests r6_toolsafety_audit_check census ... --write`),
   `tests/fixtures/mcp/interop/tools.catalog.txt` (`tests/cmake/mcp_stdio_test.cmake -DWRITE_TOOLS=`),
   `tests/resources/generated/reference/cli/command-catalog.md` (`mg_core_tests r6_studio_catalog_check docs ... --write`)
   and `cli-reference.md` (its generator, same family). `docs/mcp/README.md` and `docs/cli/README.md` get one line each
   by hand.
4. Not changed: `studio analyze form-score` (MG-920), the form specialist role, the per-role curated MCP subsets (the
   new tool is not offered to roles).

## Tests

- Core check `core.mg4172_form_review` (`tests/core_standalone/mg4172_form_review_check.cpp`, links `mg_studio_cli`,
  `mg_mcp` as the existing MCP checks do, and `mg_core`): the A, B, A song (plain names); in process: the command's
  `review` equals `formReviewToJson(analyseForm(...))` of the same version; `score.form`'s `review` equals it too; the
  two are the same text; a song with a `form` intent constraint gets its constraint findings on the command route;
  no sections gives `orch.form.no_sections` on both; an unknown project and candidate give the MCP codes; MG-3551: a
  song whose track name came from a file shows the plain name over MCP; no existing file of the song folder is changed; planted
  fault: a copy that drops `climax` from the review fails the equality on each route. Mode `oracle FILE` prints the
  library review of a `.mgproj` (for the command-line test).
- Command-line test `cli.mg4172_form_review` (`tests/cli/studio/analyze_outputs/form_review_cli.cmake`): the real
  `midigenesis_ws studio analyze form-review --input SONG.mgproj --json` and the text form; the `review` member equals
  the oracle's output for the same file; no section song exits 5 with `orch.form.no_sections`; MG-920's form-score
  example still runs unchanged.
- Regex: `^(core\.mg4172_form_review|cli\.mg4172_form_review|core\.r7_form_score|cli\.r7_form_score|core\.r6_toolsafety_census|governance\.r6_studio_catalog_docs|mcp\..*interop.*)$`
  (the last three are the lists the tool and command change; names confirmed with `ctest -N` first).

## Project Structure

### Documentation (this feature)

```text
specs/4172-mg-4172-form-review-reachable/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/form-review.md
└── checklists/
```

### Source Code (repository root)

```text
src/cli/studio/studio_analyze_form_review.cpp   (new)
src/cli/studio/studio_commands.cpp, studio_core.h (registration)
src/mcp/tools/inspection_tools.cpp               (score.form)
tests/core_standalone/mg4172_form_review_check.cpp (new), registered in tests/core/CMakeLists.txt
tests/cli/studio/analyze_outputs/form_review_cli.cmake (new), registered in analysis_outputs.cmake
```

**Structure Decision**: existing command and tool families; no new library.

## Complexity Tracking

None.
