# Implementation Plan: Stop button for a provider batch (MG-3847)

**Branch**: `feat/g-findings-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add a Stop button to the provider window's Batch route group. It calls the existing `BatchSender::cancel` once per open batch (one cancel request to the provider, one read of what it still returns, close), never submits, and shows which requests were answered and which were cancelled. The batch record gains an optional per-request `outcome` mark, written only in state `cancelled`, so finished records stay byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets (mg_gui, provider window only); `src/ai/provider/batch_send.cpp` (Qt-free)
**Storage**: the song folder's batch records (`batches/<key>.json`, schema `mg.ai.batch/2`, MG-3802)
**Testing**: QtTest program `tests/gui/test_batch_stop.cpp` (CTest `test_batch_stop`, offscreen, stand-in server `tests/support/mock_http_server.h` on 127.0.0.1); existing `backlog.cap_0044.*` batch tests and the batch record tests as regressions
**Target Platform**: Windows x64 (Linux, macOS dev)
**Project Type**: desktop studio
**Constraints**: no real provider; no resend; Qt-free core untouched by Qt; finished-batch records byte-identical

## Constitution Check

- Offline default and consent (Principle on providers): Stop only contacts a provider that already received the batch, at the address it was sent to; no new consent path. PASS
- No automatic resend: Stop never submits; checked by the test with a planted resend. PASS
- Qt-free core: the record change is in the Qt-free batch code; no Qt include. PASS
- Accessibility: accessible name, description with the shortcut, tab order, a scoped shortcut that takes no menu access key. PASS
- Preserve historical fixtures: finished records unchanged; the schema id stays `mg.ai.batch/2` (an optional field, readers before this feature ignore unknown fields). PASS

## Project Structure

```text
include/midigenesis/ai/batch_send.h    # BatchRequestRecord::outcome
src/ai/provider/batch_send.cpp         # write/read outcome; close() sets it when cancelled
src/gui/provider_studio.h/.cpp         # Stop button, stopBatches(), Alt+W, enable state
tests/gui/test_batch_stop.cpp          # new QtTest program
tests/resources/generated/engineering/rounds/round3/ux/inventory.md  # regenerated (new control)
```

**Structure Decision**: extend the existing batch sender and provider window; no new window.
