# Implementation Plan: MG-589 Local model auto-detect

**Branch**: `589-mg-589-local-model-auto-detect` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/589-mg-589-local-model-auto-detect/spec.md`

## Summary

A loopback-only detector in the Qt service layer (`mg_qtsupport`): `detectLocalModels()` probes `127.0.0.1` on port
1234 and on the configured local endpoint's port, reads LM Studio's native model list (REST v1, then the beta v0,
then the OpenAI-compatible list) through the existing guarded transport in local-only mode, excludes embedding
models, picks the first loaded chat model with its loaded context length and builds a "Use local model <name>" offer
with parameters from an injected deriver (MG-588 seam; interim deriver until then). Probing is gated by the trigger
and an injected acceptance gate (MG-585 seam). `LocalDetectService` runs detection off the GUI thread and reports the
result by signal for the start screen (MG-586) and the AI settings page (MG-591). `applyLocalOffer()` turns an
accepted offer into provider settings; nothing is sent to the model.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Qt 6 Core/Network/Concurrent
**Primary Dependencies**: `guardedPostJson` (MG-168 transport), MG-139 network policy (local-only mode), MG-486
consent rule, MG-178 token target, MG-172 provider settings
**Storage**: none for detection results; an accepted offer is saved by the caller as provider settings (QSettings
group `providers/`, per-user application settings, not musical work, so no workspace revision)
**Testing**: QtTest suite `tests/qt/test_local_detect.cpp` with scripted loopback servers (`MockHttpServer`, labelled
mock); never port 1234 in tests (the host's real LM Studio is busy and must not be contacted)
**Target Platform**: Windows x64
**Project Type**: desktop application, Qt service layer
**Performance Goals**: request timeout 1500 ms; at most 6 requests per run
**Constraints**: loopback literal only, no DNS; zero connections at a plain launch; mg_core untouched
**Scale/Scope**: up to `kMaxListedModels` (500) models per list; response cap 512 KiB

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass: MSVC/CMake/Qt 6, no new dependency |
| II Local-first, offline core | pass: mg_core untouched; detection runs only after acceptance or a settings visit; loopback only |
| III Safe optional integrations | pass: LM Studio optional; no download, no model loading |
| V Test-first | pass: red log before implementation; scripted servers only |
| VI Honest claims | pass: mock replies labelled; no real model run claimed |
| VII Privacy | pass: no prompt or musical data sent; token redacted; results not persisted |
| Studio 2.0 human control | pass: an offer needs one explicit confirm; nothing switches automatically |

Post-design re-check: no violations.

## Design

See [research.md](research.md), [data-model.md](data-model.md) and [contracts/local-detect.md](contracts/local-detect.md).

- Probe order per port: `GET /api/v1/models` → (404/405/unexpected shape) `GET /api/v0/models` → (same)
  `GET /v1/models`. Connection refused or timeout on a port ends that port. 401/403 marks "token required".
- Aggregation over ports in order: first loaded chat model wins; else (only OpenAI-compatible lists) exactly one chat
  model; states in priority Found > NoChatModel > TokenRequired > Malformed > NoServer.
- Gate first (no request when not allowed), consent second (MG-486 `ModelList` action), then cancellation.
- Thread boundary: `detectLocalModels` is blocking and thread-safe (no shared state); `LocalDetectService` runs it via
  `QtConcurrent::run` and emits `finished` on the GUI thread; `cancel()` sets the atomic flag. One run at a time.
- Seams: `AiAcceptanceGate = std::function<bool()>` (MG-585), `LocalParameterDeriver` (MG-588).

## Project Structure

```text
include/midigenesis/qt/local_detect.h   detector, parsers, seams, service
src/qt/local_detect.cpp
tests/qt/test_local_detect.cpp          scripted loopback servers (mock)
docs/guides/provider-operations.md      LM Studio section: auto-detect paragraph
docs/round3/research/mg-589-local-model-auto-detect.md, docs/research/sources.json, docs/research/source-register.md (S1040, S1041)
.autonomy/evidence/MG-589/              red/green logs
```

**Structure Decision**: Qt service layer only (network code may not live in mg_core); GUI consumers come with MG-586
and MG-591.

## Complexity Tracking

None.
