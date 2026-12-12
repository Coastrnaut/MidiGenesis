# Implementation Plan: Mock dispatch results emit payload and transport categories

**Branch**: `feat/mg-1273-1281-evidence-arms` (ledger MG-1281) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The studio's single dispatch point (`dispatchProvider`) reads the request object it passes to the mock or
replay provider's `send` (by reference, so the provider receives that very object), derives `payload_categories` from it, compares it with the caller's declared categories
and writes the result keys into the `mg.studio.provider_run` manifest. Offline manifests get the two transport counters.
Two pure helpers (category list, category report) are exported so planted requests can be tested without a workspace.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_studio_cli (Qt-free), mg_core ai types
**Testing**: `core.r6_studio_mock_categories` (new mode `categories` of r6_studio_provider_check), existing
`core.r6_studio_*`, `cli.r6_studio_provider`, `research.r6_e14`, `research.r6_e15`
**Constraints**: no network code (studio CLI), offline default, manifests additive only (no existing key changes)
**Scale/Scope**: ~80 lines in studio_provider.cpp, 1 line in studio_song.cpp, one test mode

## Constitution Check

| Principle | Status |
|---|---|
| Offline default / no silent fallback | Pass: nothing new is contacted; offline still touches no consent or budget |
| Qt-free core | Pass: studio CLI library stays Qt-free |
| Test-first, planted failures | Pass: planted undeclared and absent categories; offline-after-mock isolation |
| Honest claims | Pass: transport counters carry their source label (no network code), not a measured probe |
| Privacy | Pass: payload text goes only to the local result; no credentials are ever in a request |

Post-design: unchanged.

## Project Structure

```text
src/cli/studio/studio_provider.h     # payloadCategories(), categoryReport(), declared parameter
src/cli/studio/studio_provider.cpp   # categories from the sent request, manifest keys
src/cli/studio/studio_song.cpp       # declares system, user_text, assistant_text
tests/cli/studio/provider/studio_provider_check.cpp, provider.cmake   # mode categories
```

## Complexity Tracking

None.
