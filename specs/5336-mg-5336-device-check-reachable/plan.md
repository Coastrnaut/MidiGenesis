# Implementation Plan: The sound device check can be started by a person

**Branch**: `feat/g17-small-faults` (MG-5336) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

The Instrument preview panel gets a button and a report around the check that exists. The player's way to find the default device can be
replaced, so that a test can plant "no device" for Play and for the check.

## Technical Context

C++20, Qt 6 Widgets and Multimedia. No new dependency, nothing stored, no network. Testing: Qt Test with the studio window (offscreen);
no test opens a real device.

## Constitution Check

Principles I to V: pass (offline; core untouched; nothing starts by itself; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/gui/instrument_preview.{h,cpp}` | button `soundDeviceCheck`, label `soundDeviceReport` |
| FR-002, FR-003 | same | `soundDeviceReport(result)` makes the words; the report is shown and announced |
| FR-004, FR-005 | same | refused while the transport plays; the button is off during the check |
| FR-006 | `src/qt/playback.cpp`, `include/midigenesis/qt/playback.h` | `PreviewPlayer::setDeviceSource`; the check takes the same source; the messages stay |
| lists | `tools/repo_check/data/ux/capability-map.md`, `docs/guides/professional.md` | the two controls |

## Project Structure

`specs/5336-mg-5336-device-check-reachable/` (spec, plan, research, contracts/sound-device-check.md, quickstart, tasks, checklists); the files
above; `tests/gui/test_instrument_preview.cpp`. There is no data-model.md: nothing is stored.
