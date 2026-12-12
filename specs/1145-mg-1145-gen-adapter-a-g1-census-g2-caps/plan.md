# Implementation Plan: GEN adapter a, G1 census and G2 caps

**Branch**: `round8/specs` (planning; implementation on the S1 group branch) | **Date**: 2026-12-10 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/spec.md`

## Summary

G1 adds a no-send census command, `real_validation gen-census`, that builds the exact request the tools study's T arm
would send for each (role, stage), serializes it with the same function the Claude adapter uses
(`qt::buildMessagesBody`), and writes one deterministic JSON document listing every offered tool with its
projected-schema sha256 (over the schema bytes as they sit in that serialized body), description sha256, handler
digest, side-effect class, snapshot read and parameter counts, plus the census's own hash, the study binary sha256 and
the arm settings. G2 adds one Qt-free check, `ai::checkGenRequest`, that counts tools, strict tools, optional and
union-typed parameters on the parsed serialized body and applies the request-byte and per-attempt turn bounds; the
census and a provider decorator on the GEN route (`GenRequestGate`) call the same function, so census and run cannot
disagree. A result-byte bound is added to the tool loop as an opt-in option (off by default) that replaces an
over-bound result with the refusal `gen.result_too_large`. Nothing changes when the GEN route options are absent.

Implementation steps:

1. `include/midigenesis/ai/gen_census.h`, `src/ai/provider/gen_census.cpp` (Qt-free, mg_ai): `GenCaps`
   {toolsPerRole 16, strictTools 20, optionalParameters 24, unionParameters 16, resultBytes 16384, requestBytes,
   turnBound}; `GenRequestCounts`; `checkGenRequest(const Json& serializedBody, const GenCaps&, role, stage,
   requestIndex) -> std::optional<ProviderFailure>` (codes `gen.cap_exceeded`, `gen.turn_bound`, MG-1127's
   request-byte code reused); `handlerDigest(source, entry, behaviourVersion)` = sha256 of the canonical line
   `source\tentry\tversion\n`; `canonicalCensus(Json) -> bytes` and `censusSha256`.
2. `include/midigenesis/ai/toolloop.h`, `src/ai/provider/toolloop.cpp`: `ToolLoopOptions::resultBoundBytes = 0`
   (0 = today's clip at `maxResultChars`); when > 0, a handler result whose UTF-8 content exceeds the bound is sent as
   an `is_error` tool_result `gen.result_too_large: <size> bytes > bound <B>` and the event note says so; the loop goes
   on. `ClientTool` gains `ToolIdentity identity` {source, handlerEntry, behaviourVersion, sideEffect, snapshotRead}
   (not serialized; empty by default).
3. `src/mcp/tools/role_tools.cpp` (`buildRoleClientTools`): fill `identity` from the registry `ToolSpec`
   (source `registry` or `core_song_tool`, entry = MCP name, behaviourVersion = `ToolSpec::version`, side effect,
   snapshot read: `draft_branch` for song tools bound to the draft, `base` for main-head readers, `stateless` for
   catalog/material tools, `workspace_session` for tools that need an opened file workspace). Harness tools declare
   their identity where they are defined (source `harness`, a `k...BehaviourVersion` constant beside the handler).
4. `tests/tools/real_validation.cpp`: (a) command `gen-census` with its strict option row; (b) `GenRequestGate`, a
   `ModelProvider` decorator inserted inside the wire guard only on the GEN route (the T arm of MG-1133's tool-subset
   option); it serializes each request with `qt::buildMessagesBody`, parses it, calls `checkGenRequest` and refuses
   before the inner send; `beginAttempt()` resets the request index per attempt; (c) `--tool-result-bytes N`
   (1024..65536, default 16384) on the GEN route, passed to `ToolLoopOptions::resultBoundBytes`; (d) the guard
   `genRunAllowed()` used by `gen-census` and by mock runs with GEN options: refuses (exit 7) with `gen.quiet_window`
   while the marker file `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout and with
   `gen.protected_path` when `--out` or the running executable lies under a protected root listed in the marker file
   or the sibling `protected-roots.txt` (`MG_QUIET_WINDOW` and `MG_PROTECTED_ROOTS` are test overrides only); (e) `testing::setCensusBinaryPath` for the in-process tests.
5. Tests (mock adapter and transport spy only): `gen.census_digests` (tests/qt/gen/gen_census_digests.cpp) and
   `gen.serialized_caps` (tests/qt/gen/gen_serialized_caps.cpp), registered in tests/qt/CMakeLists.txt like
   `qt.real_song_resume_commits_once` (mg_qt_tests runner, linked to mg_real_validation, RUN_SERIAL, TIMEOUT 300).
   Existing tool-loop, role-tool and real_validation tests stay unchanged (SC-005, FR-010).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC/Clang, Apple Clang)

**Primary Dependencies**: mg_ai (Qt-free tool loop, provider schema checks), mg_mcp (registry, role tools),
mg_real_validation (Qt command library: `qt::buildMessagesBody`, wire guard, transport spy); no new third-party code

**Storage**: one census JSON file under `--out`; no workspace, checkpoint or spend file is written by the census

**Testing**: CTest `gen.census_digests`, `gen.serialized_caps`; regressions `core.final_turn`, `core.role_tool_use`,
`test_mcp_role_tools`, `test_real_validation_authz`, `test_real_validation_budget`, `test_real_validation_leaks`

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (CI)

**Project Type**: desktop app with CLI developer tools (command library `real_validation`, client `mg_real_run`)

**Performance Goals**: census of the full T-arm set in under 10 s on the dev machine (no provider, no workspace I/O)

**Constraints**: 0 provider sends (spy), no key file read, no provider chain built by the census; options absent =
byte-identical requests and outputs; Qt-free mg_ai; never runs in a quiet window or under a protected root

**Scale/Scope**: 20 roles x the T arm's stages, at most 16 tools each; about 4-5 h (one feature, not split)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|-----------|--------|
| I Native toolchains (no platform `#ifdef`; path checks through Qt/`std::filesystem`) | PASS |
| II Qt-free core (`gen_census` and the result bound live in mg_ai; Qt serializer only in mg_real_validation) | PASS |
| III Safe integrations (no outbound connection, no key read, no fallback; refusals before send; no resend) | PASS |
| IV MIDI correctness (no MIDI path touched) | N/A |
| V Evidence (failing-first tests; spy = 0; planted caps, drift and bounds; mocks never count as real models) | PASS |
| VI Honest claims (census is evidence for research's qualification; engineering does not declare GEN qualified) | PASS |
| VII Privacy (census holds hashes and names only; no prompt text, no keys; logs redacted as today) | PASS |

Post-design re-check: PASS (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/gen-census.md      # command, census JSON, refusal codes, request gate
├── checklists/
└── tasks.md                     # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/ai/gen_census.h        (new)
src/ai/provider/gen_census.cpp             (new; listed in the mg_ai sources)
include/midigenesis/ai/toolloop.h          (resultBoundBytes, ToolIdentity)
src/ai/provider/toolloop.cpp               (result bound)
src/mcp/tools/role_tools.cpp               (identity from the registry)
tests/tools/real_validation.cpp            (gen-census, GenRequestGate, --tool-result-bytes, guard)
tests/tools/real_validation.h              (testing hook)
tests/qt/gen/gen_census_digests.cpp        (new)
tests/qt/gen/gen_serialized_caps.cpp       (new)
tests/qt/CMakeLists.txt                    (two registrations)
```

**Structure Decision**: existing modules only. The Qt-free counting and digest logic sits in mg_ai beside the tool
loop; everything that needs the Qt serializer stays in the real_validation command library. Shared files with other
S1 features: `tests/tools/real_validation.cpp` (MG-1144 validator call, MG-1146 snapshot checks, MG-1147 replay and
receipts) and `toolloop.h/.cpp` (MG-1146/1147 may add options). MG-1145 lands first in the S1 group (MG-1146 and
MG-1147 depend on it); later features add their own blocks and options and never change the census fields or caps.

## Divergence notes

- MG-1127, MG-1133 and MG-1134 have no spec folder on this branch yet. The plan relies only on their scope in
  round8-plan.md: the mock adapter and request-byte bound (MG-1127), the fixed tool subset per arm and `--tool-turns`
  (MG-1133), the run records (MG-1134). The GEN route is "the T arm selected by MG-1133's tool-subset option"; if
  MG-1133 names the option differently, only the option row changes, not this feature's behaviour.
- MG-1141 (truncated roles) and MG-1144 D1 (shared validator) are predecessors by ordering only; no code of theirs is
  called here.

## Complexity Tracking

None.

## Divergence note (implement, T001, 2026-12-10)

Checked on the S1 group branch (round8/specs + fix/g-r8-1-gate2) and on origin/main, origin/round8/integ: MG-1127,
MG-1133 and MG-1134 have no code yet (no request-byte bound or code, no tool-subset option, no `--tool-turns`). Lead
default (reversible): the GEN route carries minimal stand-ins until those features land, and they replace only the option
rows and constants, never this feature's behaviour:

- `--tool-subset gen-t` (only value; absent = no GEN route) stands in for MG-1133's T-arm selector. The T arm is the
  `tool_use` variant with the three MG-374 evaluation tools plus the harness window tools (the `--rich-tools yes` set).
- `--tool-turns N` (1..32, default 8) is the per-attempt turn bound; on the GEN route it also sets the window loop's
  `maxIterations`, so the gate's `gen.turn_bound` is the independent backstop (reached by request N + 1).
- `--request-bytes N` (1024..8388608, default 262144, `ai::kGenRequestBytesDefault`) and the code `gen.request_bytes`
  stand in for MG-1127's request-byte bound and code.
- MG-1134 fields are not used by this feature.
- `GenRequestGate` wraps the provider each window job gets (directly inside the window context, before the chain and
  its wire guard), not between the wire guard and the adapter: it serializes the request exactly as the window sends it,
  a refusal writes no wire dispatch line and does not set the guard's `halted` flag (data-model State), and the chain is
  untouched on every other route.
- Stages: the fullsong window loop sends requests with tools at `draft` (attempt 0) and `repair` (attempts > 0); its
  review stage runs the native critique loop and sends nothing. The census still lists `critique` as the third window
  request (a repair attempt carrying a critique finding) so the tool set of every stage name research uses is pinned;
  the tool set is the same for all three stages.
- Before its first send, a GEN run builds the census entries of its own settings and stops with exit 7 and
  `gen.cap_exceeded` when any cap fails (FR-006), so the loop's own earlier `tool.schema_unsupported` check is never the
  first refusal. `FullSongOptions::toolLoop` (default = the loop defaults) carries the GEN turn and result bounds into
  the window loop; src/orchestration/full_song_workflow.{h,cpp} is touched for that one option only.
