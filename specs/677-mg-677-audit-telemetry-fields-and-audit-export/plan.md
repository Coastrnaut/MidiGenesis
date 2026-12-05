# Implementation Plan: Audit telemetry fields and audit export

**Branch**: `feat/mg-677-audit-telemetry` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/677-mg-677-audit-telemetry-fields-and-audit-export/spec.md`
**Ids**: MG-677, R6-043 (theme T9; informs C11-R3, C11-R4; moves no claim reason). Predecessors R6-001, R6-061.

## Summary

Main already records per-call latency and the raw stop reason (audit format 2, merge 71c309d2) and the cache-creation
and cache-read token counts (src/ai/audit.cpp). This feature adds only what is still missing:

1. Four always-written record fields in the Qt-free session audit: `provider_class`, `runtime`, `weight_format`,
   `quantisation`. The three telemetry values come from a run-level local-model declaration (set by the host, like the
   MG-657 model selection) and are applied to `local` records only; other classes get `not_applicable`, undeclared
   local records `unknown`. Values are redacted (secrets and paths) before they are stored. The format version stays 2;
   older audits read with defaults.
2. A content-free, deterministic JSON-lines export with a per-configuration summary, as a core function
   (`exportAudit`) and as the studio command `studio audit export <audit> --out F` (RP-169 U7), with result
   `{outcome, calls[{provider,class,model,runtime,weight_format,quantisation,stop_reason,stop_reason_raw,failure_code,failure_kind,tokens,usd,millis,tool_count,seq}], summary[...], output, records, overflow}`,
   the R6-061 envelope and the R6-061 exit-code table (0 ok, 2 usage, 3 io, 4 parse, 7 existing output; verdict
   `result.outcome` = `exported`).

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)
**Primary Dependencies**: mg_core (ai module: audit, privacy, budget price table), mg_studio_cli (R6-061 core)
**Storage**: files only: the input audit (raw JSON or `MGAUDIT1 plain <sha256>` file) and the explicit `--out` file
**Testing**: CTest; `core.r6_audit_fields` (mg_core_tests program, every preset), `cli.r6_audit_export` (C++ check
program driving `midigenesis_studio_core`, the Qt-free host, so no Qt PATH is needed)
**Target Platform**: Windows x64 native
**Project Type**: desktop app with Qt-free core and CLI
**Performance Goals**: an audit of the 1000-record cap exports in well under a second (linear pass)
**Constraints**: Qt-free (ai is mg_core, cli/mg_studio_cli is Qt-free); offline, 0 USD; no content in the export;
deterministic bytes; no new exit code
**Scale/Scope**: at most kMaxAuditRecords (1000) records per audit; input file at most 64 MiB (same as the Qt store)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake only; new tests registered in tests/core and tests/cli lists |
| II Offline deterministic core | Pass: no network, no provider call; export byte-identical for the same audit |
| III Optional integrations, no telemetry | Pass: "telemetry" here is the local audit file only; nothing is sent anywhere; no probe request |
| V Test-first, evidence | Pass: named tests written first, evidence under `.autonomy/evidence/MG-677/` |
| VI Honest claims | Pass: unknown values stay `unknown`/`null`, never zero or guessed; mock labelled `mock` |
| VII Privacy | Pass: export carries counts and codes only; declared values and codes are redacted |

Re-check after design: no violation; no complexity tracking needed.

## Design

### Core (src/ai/audit.cpp, include/midigenesis/ai/audit.h; mg_core, Qt-free)

- `LocalModelDeclaration {runtime, weightFormat, quantisation}` (empty = undeclared) and `SessionAudit::localModel`.
- `AuditRecord` gains `providerClass`, `runtime`, `weightFormat`, `quantisation` (defaults: class derived, telemetry
  `unknown`). Constants `kTelemetryUnknown = "unknown"`, `kTelemetryNotApplicable = "not_applicable"`.
- `providerClassFor(kind name, remote, mock, provider name)`: `replay` (mock and name starts `replay:`), `mock`,
  `local` (local-compatible, not remote), `cloud` (claude, or local-compatible remote), `offline`.
- RecordingProvider stamps the four fields on every record; a declared value is passed through `redactText` with the
  default policy (secrets and paths) and capped at 64 characters.
- `auditToJson` writes the four fields always; `auditFromJson` reads them when present, otherwise telemetry `unknown`
  and class derived (remote unknown, so a stored `local-compatible` reads as `local`).
- `kAuditRecordFields` gains the four names; docs/guides/privacy-security.md "Recorded fields" lists them
  (`docs.audit_fields`); `core.provider_ops` keeps checking that auditToJson writes exactly the declared list.
- `AuditExport exportAudit(const SessionAudit&, const PriceTable&)` returns `{jsonl, calls, summary}`:
  - call objects (one per record, sorted by `seq`): `seq`, `provider`, `class`, `model`, `runtime`, `weight_format`,
    `quantisation`, `stop_reason`, `stop_reason_raw`, `failure_code`, `failure_kind`, `tokens` {input, output,
    cache_creation, cache_read, reasoning, reported}, `usd` (0 for mock/replay, user-priced estimate when a price is
    given, else null), `millis` (latency or null), `tool_count`.
  - summary objects, one per configuration (provider, class, model, runtime, weight_format, quantisation), sorted by
    the canonical JSON of the configuration: `configuration`, `calls`, `failures`, `tokens` totals plus
    `unreported_calls`, `usd` (sum, null when any call is unknown), `usd_unknown_calls`, `millis_total`,
    `millis_known_calls`, `stop_reasons` {name: count}.
  - JSON lines: each call object with `"line":"call"`, then each summary with `"line":"summary"`; canonical dump
    (sorted keys, no spaces), `\n` after every line; empty audit = empty file.
  - every string copied from the audit goes through secret/path redaction and a 64-character cap; no hash, request id,
    tool name, transcript or text field is read by the export.

### CLI (src/cli/studio_audit.cpp; mg_studio_cli, Qt-free)

- `addAuditCommands(Registry&)` registers `audit export` (summary, writes never, exit codes {0,1,2,3,4,7},
  `songOptional = true`); called from `addBuiltinCommands` (one line) and declared in studio_core.h (one line).
- Shared core edit, minimal: `CommandRow` gets a trailing `bool songOptional = false;` (aggregate initialisers of
  other rows stay valid); in `run()`, a song-optional row without `--project`/`--input` runs on an empty in-memory
  workspace and reports `revision`/`content_hash` null (documented already: "null when no song could be opened").
- Audit argument: the first positional word after the command (`params.args[0]`) or `params.audit` (request form).
  Missing: `studio.usage.audit` (2). `--out` missing: refused by the MG-684 parameter-schema check with `studio.usage.params` (2) before the handler runs. Read failure or over 64 MiB:
  `studio.io.audit` (3). `MGAUDIT1 dpapi` file: `studio.io.audit_encrypted` (3; decryption needs the Qt/DPAPI layer
  and the person, never done here). Plain header with a wrong sha256, invalid JSON or not a session audit:
  `studio.parse.audit` (4).
- Optional `params.prices`: array of `{model, input_per_mtok, output_per_mtok, cache_write_per_mtok,
  cache_read_per_mtok}`; invalid: `studio.usage.params` (schema) or `studio.usage.prices` (price-table rule) (2).
- MG-684 catalog record (`row.catalog`): closed parameter schema (args, audit, out, overwrite, prices; `out` required),
  output schema, outcome `exported`, side effect `read`, base revision `none`, two `--json` run examples. The catalog
  placeholders name no audit file, so the examples show the documented refusals (exit 3 missing audit, exit 2 no audit).
- Output through `Invocation::writeOutput` (format `jsonl`): missing folder or write failure 3, existing target 7
  without `--overwrite`, dry run writes nothing.
- Envelope result: `{outcome: "exported", records, overflow, calls, summary, output}`; overflow > 0 adds a warning.
- docs/cli/studio-cli.md Commands table gains the `audit export` row and the note that it needs no song.

### Files

- include/midigenesis/ai/audit.h, src/ai/audit.cpp (core)
- src/cli/studio_audit.cpp (new), src/cli/studio_core.h, src/cli/studio_core.cpp, src/cli/studio_commands.cpp
  (one-line registration and the song-optional flag)
- docs/guides/privacy-security.md (recorded-field table), docs/cli/studio-cli.md (command row)
- tests/r6/audit/r6_audit_fields_check.cpp, tests/r6/audit/r6_audit_export_check.cpp,
  tests/r6/audit/export.golden.jsonl (export golden), registrations in tests/core/CMakeLists.txt and
  tests/cli/CMakeLists.txt
- Boundary (P2): mg_core (Qt-free): ai; Qt-free non-core: cli.

### Data and fixtures

Mock calls only: ScriptedModelProvider (isMock true) and a test-only offline double that reports kind
local-compatible and isMock false (never contacts anything) to exercise the `local` class. The CLI test builds its
audit in process from mock calls with planted content in the opt-in transcript (prompt, answer, tool argument and a
key-like string assembled at run time so no key-like literal is committed), fixes each record's latency, writes it as
raw JSON and as an `MGAUDIT1 plain` file, and compares the export with the committed golden. The check program's
`--write-golden` mode rewrites the golden from the same in-process audit (used once, output reviewed for content).
The export key `class` (RP-169 U7 naming) carries the record field `provider_class`.

### Evidence

`.autonomy/evidence/MG-677/<stamp>/`: ctest logs of both named tests (command, exit code, log sha256, revision), the
export golden sha256, full Release ctest log summary.

## Assumptions

- The local-model declaration is supplied by the host that starts the run (no host sets it yet; wiring the Qt studio's
  LM Studio listing into it is follow-up work, not part of this feature). The feature stores and exports it.
- Remote compatible endpoints are `cloud` because they are not on this machine; older audits cannot tell remote from
  loopback and read `local-compatible` as `local`.
- `stop_reason_raw` is a provider code (for example `end_turn`); it is exported redacted and capped at 64 characters.
- Cost uses the existing user price table semantics (`estimateCost`); a missing price is unknown (`null`), never 0.
- Exit codes 4 and 7 are rows of the one R6-061 table (parse, existing target), not new codes.
- `--clock`/`--seed` are irrelevant to the export bytes; the export has no timestamp.

## Known issues

- Analyze E1 (MEDIUM): SC-005 (zero outbound connections) holds by construction (mock providers and local files only);
  no test polls sockets for this feature.
- Analyze B1 (LOW): the performance goal is informational, not tested.
- Catalog (LOW): no success run example in the MG-684 catalog, because no placeholder names an audit file; an
  `{audit}` placeholder would be a catalog change (MG-684 owner), not part of this feature.

## Project Structure

### Documentation (this feature)

```text
specs/677-mg-677-audit-telemetry-fields-and-audit-export/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/studio-audit-export.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/audit.h
src/ai/audit.cpp
src/cli/studio_audit.cpp        (new)
src/cli/studio_core.h|.cpp      (song-optional flag, registration declaration)
src/cli/studio_commands.cpp     (one registration call)
tests/r6/audit/                 (two check programs, export golden)
```

**Structure Decision**: existing single-project layout; one new studio handler file picked up by the
src/cli/studio_sources.cmake glob (no CMake edit for the source).

## Complexity Tracking

None.
