# Implementation Plan: Studio CLI guide and experiment cookbook (MG-738)

**Branch**: `feat/mg-731-754-critique-cli-docs` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/738-mg-738-studio-cli-guide-and-experiment-cookbook/spec.md`

## Summary

Rewrite the studio section of `docs/cli/README.md` into the guide a Claude Code session starts from (overview, opening a
song, envelope, determinism flags, provider and consent rules, script mode, a command index with one row per studio
command linking to the catalog; the existing exit-code and error-code tables stay), add the cookbook
`docs/lab/reference/cli/cookbook-experiments.md` with six runnable recipes, and check both with a Qt-free C++ test
program: `governance.r6_cli_docs` (guide vs command table, error-code rows, cookbook command names) and
`docs.r6_cli_cookbook_runs` (runs every recipe line through the Release `midigenesis_ws`, checks exit codes and
optional result values, writes the transcript).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Markdown
**Primary Dependencies**: mg_studio_cli (`builtinRegistry()`, `exitTable()`, `studioErrorCodes()`), mg_core (Json)
**Storage**: files only (docs, the transcript in the test binary folder, recipe work folders in the build tree)
**Testing**: one mg_core_tests program `r6_cli_docs_check`, two CTest entries; mode cookbook prints `skip: ...` without midigenesis_ws
**Target Platform**: Windows x64
**Project Type**: documentation plus tests
**Performance Goals**: the cookbook run under 3 minutes on the Release build
**Constraints**: offline (mock and replay only), 0 USD, no product behaviour change, no Python tooling (owner 2026-12-04)
**Scale/Scope**: 82 studio commands in the index, 6 recipes of 3-8 lines each

## Constitution Check

- I Native Windows toolchain: C++ test program in the existing CMake/CTest tree. PASS.
- II Offline, deterministic core: recipes are offline; mock scripts only; fixed `--seed`/`--clock` where output is compared. Qt-free program (links mg_studio_cli, mg_core). PASS.
- III Safe optional integrations: real providers appear only as a named, unrun optional extension. PASS.
- V Test-first, evidence: tests named in the spec; transcript as evidence. PASS.
- VI Honest claims: verification checks; the cookbook states descriptors are guards, not quality. PASS.
- VII Provenance and license: no copied music; fixtures are the project's R6 test songs and mock scripts. PASS.

## Project Structure

```text
docs/cli/README.md                                  guide (studio section rewritten; tables kept)
docs/lab/reference/cli/cookbook-experiments.md      cookbook (six recipes)
tests/cli/studio/docs/docs.cmake                    CTest registrations (included from tests/CMakeLists.txt)
tests/cli/studio/docs/docs_check.cpp                r6_cli_docs_check: modes docs, cookbook
```

## Design

1. **Guide index**: a table under `### Command index` with rows `| \`studio <command>\` | purpose | [catalog](...#studio-...) |`.
   The check parses the rows between that heading and the next heading and compares the names with
   `builtinRegistry().rows()` both ways.
2. **Error codes**: the rows under `## Error codes` must equal `studioErrorCodes()` (code and exit, both ways); the exit
   table rows under `## Exit codes` must list every code of `exitTable()` with the same key.
3. **Recipes**: each recipe is `### <family>` with a fenced block whose info string is `sh recipe=<family>`. Each
   non-empty line: `midigenesis_ws <args> # exit N [json.path=value ...]`. Arguments split on spaces with double quotes
   grouping. Placeholders: `{songs}` (tests/fixtures/r6/main/songs), `{mocks}` (tests/cli/studio/provider/fixtures),
   `{work}` (a fresh folder per recipe). Blocks with info string `jsonl file=<name>` or `json file=<name>` are written
   into `{work}` before the recipe's lines run. Lines run in order with `{work}` as the working folder; the first wrong
   exit code or value fails the recipe. Families must be exactly the six names.
4. **Cookbook command names**: every `studio <words>` in a recipe line must be a registry command (checked in mode docs
   without running anything).
5. **Transcript**: `r6_cli_cookbook_transcript.txt`: `<recipe> <line> -> exit N [code] [checks ok]`.
6. **Providers**: a recipe line naming `--provider` with a value other than `mock:` or `replay:` fails mode docs.

## Complexity Tracking

None.
