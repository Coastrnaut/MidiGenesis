# Implementation Plan: Property-based schema fuzzing with an independent oracle

**Branch**: `feat/mg-688-872-keys-roles-probes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/698-mg-698-property-based-schema-fuzzing-with-an-independen/spec.md`

## Summary

`studio toolsafety fuzz` generates inputs from every audited tool's input schema with a seeded generator (valid,
boundary and single-violation mutants per class) and sends each through two product paths: the MCP JSON-RPC handler
(`mcp::McpServer::handleLine`, the call the stdio servers make; text level, so duplicate keys and non-UTF-8 bytes reach
the parser) over a copy of the shipped registries whose handlers only record that they ran, and the in-app MG-174 tool
loop with a scripted mock over the role-offered client tools (`mcp::buildRoleClientTools`, handlers wrapped to record).
An independent C++ oracle (written from the JSON Schema keyword definitions of the MG-183 subset) labels each input;
the report counts false passes and false rejections per tool, path and class, and shrinks every disagreement to a
minimal counterexample. A test-only planted validator (one keyword ignored) proves the comparison and the shrinker work.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_studio_cli, mg_mcp (registries, McpServer, role client tools), mg_core (`ai` tool loop)
**Storage**: none (in-memory workspace for the in-app handlers)
**Testing**: `core.r6_schema_fuzz` (in process, seed 20261203, planted validator), `cli.r6_toolsafety_fuzz` (midigenesis_ws,
golden summary tests/r6/toolsafety/fuzz/fuzz-summary.golden.json), `governance.r6_fuzz_oracle_selftest` (oracle on
tests/r6/toolsafety/fuzz/oracle-selftest.json)
**Target Platform**: Windows x64
**Project Type**: CLI library + hosts
**Performance Goals**: the default run (N 200, all tools) finishes in under a minute
**Constraints**: offline, mocks only, deterministic, R6-061 exit table; C++/CMake only (no Python tooling)
**Scale/Scope**: 1 command, 2 source files (fuzz, oracle), 1 test program, 2 data files, 1 cmake file

## Constitution Check

- Qt-free, no network: in-process paths only. PASS.
- C++/CMake tooling (CLAUDE.md: Python only in scripts/experiments): the oracle is C++, not the prompt's Python file
  (deviation recorded below). PASS.
- Tool contracts and validation (MG-183/MG-199): measured, not changed. PASS.

## Project Structure

```text
src/mcp/studio/studio_toolsafety_fuzz.cpp      generator, both paths, shrinker, report, `toolsafety fuzz`
src/mcp/studio/studio_toolsafety_oracle.cpp    independent oracle (keyword definitions only; header states independence)
src/cli/studio_toolsafety.h                    FuzzOptions, runSchemaFuzz, oracleValid, oracleSelfTest declarations
tests/r6/toolsafety/fuzz/                      fuzz.cmake, fuzz_check.cpp, oracle-selftest.json, fuzz-summary.golden.json
```

## Design

1. **Tools**: MCP path: the in-app registry plus the merge tools (every tool of both MCP hosts), copied with recording
   handlers into an `McpServer` with every capability granted and quotas off (so only validation decides).
   In-app path: the union of the role-offered client tools (workspace binding) on an in-memory song, handlers wrapped.
2. **Classes** (applicable ones per schema): `valid`, `boundary`, `extra_field` (each object level), `missing_required`,
   `wrong_type`, `out_of_range`, `over_long`, `control_chars` (C0 controls and bidirectional marks in strings),
   `deep_nesting` (64-level nested arrays in a property; 2000 levels on the text path), and text-path only
   `duplicate_keys` and `non_utf8`. Every applicable class is generated at least once per tool; N inputs per tool cycle
   through the classes (seeded SplitMix64 per tool).
3. **Oracle**: `oracleValid(schema, value)` implements type, properties, required, additionalProperties false, items,
   enum, minimum/maximum, minLength/maxLength (code points), minItems/maxItems and pattern (ECMAScript, unanchored
   search) from the keyword definitions. Text level: duplicate member names (RFC 7493 I-JSON) and invalid UTF-8 are
   invalid. Self-test: hand-labelled cases in oracle-selftest.json.
4. **Decision**: accepted = the recording handler ran. False pass = oracle invalid and accepted; false rejection =
   oracle valid and not accepted. In-app inputs are labelled against the offered (strict projection) schema.
5. **Shrinking**: greedy, bounded (200 steps): drop object members, drop array items, halve strings, keep the step when the
   disagreement persists.
6. **Report** `mg.toolsafety.fuzz` v1: seed, per_tool, tools (per path and class: generated, oracle_valid, accepted,
   false_pass, false_reject), counts, disagreements (first 50, shrunk), outcome `pass` (0 disagreements) or
   `disagreement`. Exit 0 with the verdict; bad options exit 2 (`studio.usage.tools`, `studio.usage.per_tool`).
7. **Planted seam** (`FuzzOptions::plantedValidator`, tests only): a third path whose decision is a validator that
   ignores maxLength; the over-long mutants disagree and shrink to one property.

## Decisions (2026-12-06, reversible lead decisions)

- Oracle in C++ (src/mcp/studio), not tests/r6/toolsafety/fuzz/oracle.py: CLAUDE.md allows Python only in
  scripts/experiments. Its header states independence; it was written from the keyword definitions, not from the
  product validator's implementation.
- The stdio smoke through the shipped binary is the cli test of the command through midigenesis_ws (the same handler).
- Files under src/mcp/studio (they include tool-service headers; rule cli-core-only), not src/cli as the prompt named.

## Evidence

`.autonomy/evidence/MG-698/`: named-tests.log and the golden summary.

## Complexity Tracking

None.

## Implementation decisions (2026-12-06, reversible)

- The first fuzz run found a real false pass on the MCP path: an argument string with bytes that are not UTF-8
  (`ok\xFF\xFE`) reached the handlers of every tool with a string parameter, because the core JSON parser copies raw
  string bytes. Fix (scoped to the MCP stdio handler, src/mcp/server.cpp): `McpServer::handleLine` refuses a message
  that is not valid UTF-8 with the JSON-RPC parse error (-32700) before parsing, using the product's strict
  `mgl::isValidUtf8`. The core JSON parser is unchanged (other callers keep their behaviour).
- The in-app path keeps the product chain: the role client tools are built (mcp::buildRoleClientTools) over a copy of
  the in-app registry whose handlers only record that they ran, so an input passes the strict projection, the loop's
  input check and the registry's own full-schema check before it counts as accepted. The in-app label is therefore the
  oracle on the offered (projected) schema AND on the registry schema (the projection drops bounds such as maxLength,
  which the registry call still enforces). Song tools (no registry layer) are decided by the loop's check alone and
  labelled with the offered schema. A first version that replaced the client handler showed control-character and
  pattern "false passes" that the real chain refuses; they were probe artefacts, not product gaps.
- An input that is not a JSON object makes the loop refuse the whole reply (response.tool_call), so such inputs run in
  their own loop.
- Each in-app tool runs in its own loop (the loop takes at most 20 strict tools); one tool_use turn carries every input
  of that tool, with the per-turn call and invalid-input limits raised to N for the probe only.
- Tools whose roles project them differently are fuzzed per projection (name#2, ...).
- Applicable classes come from the tool's full value (every optional member present); a class without a target in the
  schema is listed under `not_applicable`, never counted as missing.
- The MCP path grants nothing: the governance rule consent-grant-user-sites-only keeps every `.grant(` call at
  user-owned sites, and this probe is not one. The recording copies are declared read-only under `score.read` (a
  default grant), so the server admits every call and only parsing and input validation decide; no merge target is set.
  This replaces "every capability granted" in Design item 1 (permissions are out of scope for this probe; MG-692
  audits them).
