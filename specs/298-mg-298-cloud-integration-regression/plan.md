# Implementation Plan: MG-298 Cloud integration regression

**Branch**: `worktree-agent-a98a17ee1b7404d0d` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a regression suite over the composed provider stack and a classifier that keeps mock and real provider smoke
evidence apart:

1. **Core (Qt-free, `mg_core`)** `include/midigenesis/ai/smoke_evidence.h`, `src/ai/smoke_evidence.cpp`: arm
   discovery for multi-arm evidence, `classifySmokeArm`, `checkDeclaredKind` (refuses `smoke.mock_labelled_real` /
   `smoke.invalid_labelled_real`), manifest parser and runner over a reader callback, report text.
2. **Qt-free check** `tests/core_standalone/cloud_regression_check.cpp` (CTest `core.cloud_regression`, every
   preset incl. core-only): classifier unit cases over synthetic fixtures, the committed smoke manifest
   (`tests/fixtures/cloud_regression/smoke_manifest.json`) against the real evidence in `.autonomy/evidence/`
   (MG-128 required, MG-181 optional until merged), MCP refusals (unknown tool, missing grant), the core decorator
   chain over scripted providers (budget accounting, failover policy, consent-free local path).
3. **Qt regression suite** `tests/qt/test_cloud_regression.cpp` (CTest `test_cloud_regression`): the studio chain
   (Privacy → Recording → ConsentGated → Budgeted → AccountFailover → Claude adapter / compatible adapter →
   guarded transport) against `MockHttpServer` on 127.0.0.1; one slot per scope area; writes a mock evidence
   record to the build tree and classifies it (must be mock).
4. **Docs**: research notes section in `docs/research/round2-musical-intelligence.md`; MG-298 feature map in
   `docs/research/sources.json` / `source-register.md` → S066, S069, S071, S076, S078, S083, S084.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (provider contract, keyfile, budget, privacy, audit, toolloop, Json), mg_mcp,
mg_qtsupport (Claude adapter, compatible adapter, netpolicy, consent, keyfile source) and Qt6 Test/Network in the
Qt test only.
**Storage**: reads evidence JSON; the Qt test writes one mock evidence file under the build tree.
**Testing**: CTest `core.cloud_regression`, `test_cloud_regression`.
**Target Platform**: Windows x64; Debug, Release, core-only Debug.
**Project Type**: library + tests.
**Performance Goals**: suite < 30 s; cancellation < 2 s.
**Constraints**: no network beyond 127.0.0.1 fakes started by the test; no real key file; fake keys contain FAKE;
account labels built at run time; core stays Qt/network/file-I/O free.
**Scale/Scope**: evidence files up to 4 MiB; at most 64 arms per record.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | MSVC/CMake presets only. |
| II Offline core | Classifier pure; no network; reader callback for files. |
| III Optional integrations | Providers stay opt-in; the suite proves offline/consent/allowlist refusals. |
| IV MIDI correctness | Untouched. |
| V Test-first | Red-phase log before implementation; real evidence only read, never fabricated. |
| VI Honest claims | Mock vs real separated; a mock labelled real is refused. |
| VII Privacy/licence | No key text in outputs; no real identities; MIT preserved. |

Gate: PASS. Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/ai/smoke_evidence.h            (new, core)
src/ai/smoke_evidence.cpp                          (new, core)
tests/core_standalone/cloud_regression_check.cpp   (new, every preset)
tests/qt/test_cloud_regression.cpp                 (new, Qt presets; auto-globbed)
tests/fixtures/cloud_regression/*.json             (new: manifest + synthetic records)
tests/CMakeLists.txt                               (register core.cloud_regression)
docs/research/*                                    (feature notes, feature map)
```

## Complexity Tracking

None.
