# Implementation Plan: Agent-facing MGL studio commands and grammar bundle

**Branch**: `feat/mg-759-751-relations-fixes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/751-mg-751-agent-facing-mgl-studio-commands-and-grammar-bun/spec.md`

## Summary

Six read-only studio commands under `studio mgl` (grammar, diagnostics, fuzz, roundtrip, validate, repair) that call the
existing core MGL instruments (MG-724 grammar export, MG-735 registry, MG-726 grammar fuzz, MG-166 byte fuzz, MG-734
round-trip check, MG-750 fixes) and one offline repair turn through the R6-032 mock provider with a frozen mechanical
repairer; one read-only MCP tool `mgl.grammar` (listed to clients as `mgl_grammar`); docs/mgl/README.md points to the
bundle. No new exit codes, no workspace writes, offline.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets
**Primary Dependencies**: mg_core (Qt-free) MGL modules; studio command registry (src/cli/studio_*.cpp); MCP tool
registry (src/mcp/mgl_tools.cpp); ScriptedModelProvider (include/midigenesis/ai/provider.h)
**Storage**: none (read-only; inputs are files given with --mgl)
**Testing**: CTest: cli.r6_mgl_grammar, cli.r6_mgl_diagnostics_explain, cli.r6_mgl_fuzz_modes, cli.r6_mgl_repair_offline
(cmake -P scripts over midigenesis_ws and midigenesis), mcp.r6_mgl_grammar_tool (cmake -P over midigenesis_mcp stdio)
**Target Platform**: Windows x64
**Project Type**: CLI + MCP surface over a C++ library
**Performance Goals**: each test under 120 s
**Constraints**: offline, 0 USD, studio exit classes only, Qt-free core unchanged
**Scale/Scope**: 6 studio commands, 1 MCP tool, 5 tests

## Constitution Check

- Qt-free core: the repairer lives in mg_core (src/mgl/repair_turn.cpp, no Qt, no I/O); commands in src/cli. PASS
- Offline default, no silent fallback, mock never counted as a real model: repair accepts only `mock`, labelled
  `provider_class: mock`, 0 USD; every other value exits 7 before any provider object exists. PASS
- No new exit codes; verdicts are outcomes (R6-061). PASS
- Determinism and reproducibility: fuzz and repair deterministic for a seed/input. PASS
- MCP: read-only typed tool, no file system or network access. PASS

## Project Structure

```text
include/midigenesis/mgl/repair_turn.h   # repair levels, reduceDiagnostics, mechanicalRepair, scoreRepair
src/mgl/repair_turn.cpp
src/cli/studio_mgl.cpp                  # addMglCommands: the six verbs and their catalog rows
src/cli/studio_core.h, studio_commands.cpp  # registration line
src/mcp/mgl_tools.cpp                   # mgl.grammar tool
docs/mgl/README.md                      # bundle pointer
tests/r6/mgl/cli/*.cmake                # the five tests
docs/lab/engineering/rounds/round6/contracts/mgl-studio-cli.md  # contract copy
```

**Structure Decision**: one studio source file for the group, one small core module for the repair turn (reused by
later experiment code), the MCP tool beside the other MGL tools.

## Design

1. **grammar** `--format ebnf|json` (default json): result `{format, text, sha256, path}` where text is
   `mglGrammarEbnf()` or `mglGrammarJsonText()` (the generators the committed files are made from; the existing grammar
   freshness test keeps files and generators equal). Bad format: `studio.usage.mgl_format` (2).
2. **diagnostics** `--list` | `--explain CODE`: list = codes of `diagnosticRegistryJson()` in order with stage and
   severity; explain = that code's registry JSON entry plus `fixable` (code in `fixedCodes()`). Unknown code:
   `studio.usage.mgl_code` (2) with the `nearestName` suggestion. Neither or both: `studio.usage.mgl_code`.
3. **fuzz** `--mode grammar|uniform|bytes --seed S --cases N` (1..5000, default 200; outside: `studio.usage.mgl_fuzz`):
   - bytes: `fuzzInputs({text of --mgl}, {seed S, iterations N})`, same function the legacy `midigenesis mgl fuzz` runs;
     result fields cases, parsed, compiled, refused, findings (count) and `finding_list` (kind, stage, index) - the same
     fields the legacy command prints; `--mgl` required.
   - grammar|uniform: `runGrammarFuzz` with mode coverage|uniform, seed S, k = 1, maxCases = N, stability off; result
     cases (valid, invalid), findings, production and alternative coverage, `report_sha256` (sha256 of reportJson()).
   - `outcome`: `clean` (0 findings) | `findings`; exit 0 either way.
4. **roundtrip** `--mgl FILE`: `checkDocument(text)` with shrink off; result `properties` [{id P1..P5, outcome
   held|failed|skipped, reason}] and `outcome` holds | fails; a document that does not load: `studio.parse.mgl` (4).
5. **validate** `--mgl FILE [--fixes]`: `checkPlan(text)`; diagnostics in the MCP shape (severity, code, message,
   path, line, column, hint?, fixes? only with --fixes, through `fixesToJson`); errors exit 4 (no document) or 5
   (`studio.parse.mgl`, `studio.validation.mgl`) with the diagnostics in the error result.
6. **repair** `--mgl FILE --provider mock --info code|locator|hint|fix`:
   - provider other than `mock` (including absent): `studio.provider.unavailable_in_cli` (7), no provider built.
   - the first error diagnostic of `checkPlan` is reduced to the level (`code`: code only; `locator`: + line, column,
     path; `hint`: + message and hint; `fix`: + fixes); the frozen repairer `mechanicalRepair(text, reduced)` returns the
     repaired text by the Clarifications rules; that text is the scripted reply of a `ScriptedModelProvider`; the command
     sends one request (document + reduced diagnostic JSON) and takes the reply; the reply is checked with `checkPlan` and
     scored (`repaired`, `improved`, `unchanged`, `worse`; `not_applicable` without errors, no provider call).
   - result: info, sent (the reduced diagnostic), reply_sha256, errors_before, errors_after, outcome, provider_class
     `mock`, cost_usd 0.
7. **Exit classes**: 0, 2, 3 (`studio.io.mgl` unreadable file), 4, 5, 7; no others.
8. **MCP `mgl.grammar`**: input `{code?: string}`; output `{grammar}` (the grammar JSON object) or `{entry}` (registry
   entry + fixable); unknown code: tool error (isError) naming the nearest code; read-only annotation; not added to any
   role subset (reversible decision: the in-app role subsets and their goldens stay unchanged; every subset stays at 20
   tools or fewer).
9. **Batch**: the commands are ordinary registry rows, so `studio run --script` runs them and records each step in the
   run manifest (MG-697); cli.r6_mgl_grammar runs a two-step script.
10. **Catalog**: rows carry params/output schemas, outcomes, side effect `read`, examples; the command catalog, the action
    audit and the MCP tool catalog are regenerated.

## Traceability

| Spec | Test | Evidence |
|------|------|----------|
| US1 1-2, SC-001, FR-002, FR-009 | cli.r6_mgl_grammar | .autonomy/evidence/MG-751/ |
| US1 3-5, SC-002, FR-003 | cli.r6_mgl_diagnostics_explain | same |
| US2 1-4, SC-003, FR-004..006 | cli.r6_mgl_fuzz_modes | same |
| US3, SC-004, FR-007 | cli.r6_mgl_repair_offline | same |
| US4, FR-010 | mcp.r6_mgl_grammar_tool | same |
| SC-005, FR-012 | all five (no provider other than the in-process mock; no network code path) | same |
| SC-006, FR-008 | every test checks exit codes against {0,2,3,4,5,7} | same |

## Known issues

- Grammar/uniform fuzz map `--cases` to the valid-case cap with k = 1 (the MG-726 campaign is coverage-driven, not
  count-driven); the invalid cases (10 classes x k) are added on top.

## Implementation decisions (reversible, lead, 2026-12-06)

- `--format`, `--mode` and `--info` are plain strings in the catalog schemas (no `enum`), so an unknown value reaches the
  handler and is refused with the contract's own code (`studio.usage.mgl_format`, `studio.usage.mgl_fuzz`,
  `studio.usage.mgl_info`, exit 2) instead of the generic `studio.usage.params`; the allowed values are in each
  description.
- The legacy `midigenesis mgl fuzz` report prints counts only (cases, parsed, compiled, refused, findings as a count), so
  cli.r6_mgl_fuzz_modes compares those five fields; the studio `finding_list` comes from the same `fuzzInputs` call.
  FR-004 and US2-1 were worded to say so (no FR/SC id changed).
- `--seed` is parsed once by the studio runner (`Invocation::seed`); `mgl fuzz` uses it when the params carry no `seed`
  (a script envelope may still pass `params.seed`).
- `cost_usd` is the number 0 (printed `0.0`).
- The MCP wire name is `mgl.grammar`, as for the other MGL tools; Claude Code shows it as `mcp__midigenesis__mgl_grammar`.
- `midigenesis_mcp` does not link studio_mgl.cpp; the goldens front end judged it stale by file times after a no-op
  Ninja build, so its time stamp was refreshed before `cmake -DCLASS=mcp,pins -P cmake/goldens_update.cmake`.
