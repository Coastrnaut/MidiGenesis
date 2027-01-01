# Implementation Plan: MG-2721 One end-user journey for the RP-178 fixes (extends MG-828)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One new Qt-free check program, `rp178_journey_check`, runs seven steps in one fresh in-memory workspace, each reusing its
predecessor check's fixture and public calls, and a `--plant <step>` self-test mode. It is registered as
`backlog.r8_448.ac01` (normal run) plus `backlog.r8_448.ac01_plants` (every plant must fail at its own step).

## Technical Context

**Language/Version**: C++20. **Primary Dependencies** (all mg_core, Qt-free): `OnlineOfferPolicy` and `withdraw`
(include/midigenesis/ai/online_offer.h:79-109); `readSmf` (include/midigenesis/midi/smf.h:52) with the MG-830 marker and
key-change fixtures (tests/r6/midi_fidelity/smf_import_markers_check.cpp, smf_import_key_changes_check.cpp); region locks
by track id (include/midigenesis/core/region_locks.h:50-59, tests/r6/locks_identity/lock_by_track_id_check.cpp,
lock_duplicate_names_check.cpp); MCP/CLI validate parity by running `midigenesis mgl validate` and `midigenesis_ws_mcp`
(`midigenesis_ws` makes its workspace) (tests/r6/mgl_parity/parity_check.cpp, registered at tests/mcp/CMakeLists.txt:172-181); per-request cancel
with a scripted slow provider (tests/r6/provider_cancel/cancel_is_per_request_check.cpp); session limit refusal and journal
records (tests/r6/spend_safety/role_request_journalled_check.cpp, workspace/provider_budget.h, workspace/service.h);
`promoteDraft` three-way merge (include/midigenesis/orchestration/collaborative_mode.h:96-105) and approval provenance
(tests/r6/drafts_provenance/approval_provenance_check.cpp). **Testing**: CTest, `mg_core_tests`.
**Constraints**: scripted providers only, so no outbound connection and 0 USD (by construction, not watched); fixtures copied, never modified.
**Scale/Scope**: 7 steps, 7 plants.

## Finding: the not-detected sentence is Qt

The MG-828 explanation sentences live in include/midigenesis/qt/local_detect.h (Qt). The Qt-free journey therefore covers
MG-828's offer half (cancel restores the offer: `withdraw(before)` leaves the mode unchanged, as
core.r6_online_offer_withdraw does) and the sentence half stays with gui.r6_connect_local_not_ready_explained, carried into
the proposed studio-window split MG-2721-gui. The spec's FR-001 and US1 scenario 1 are narrowed accordingly (research R1).

## Constitution Check

- Qt-free core and tests: the journey links mg_core (and runs the ws executables as processes). PASS
- Offline default, mocks never real, 0 USD. PASS
- Stored projects unchanged: fixtures copied to a temp folder. PASS
- No new behaviour, metric or registry row. PASS
Post-design: PASS.

## Project Structure

```text
tests/r6/rp178_journey/rp178_journey_check.cpp   # new: 7 steps + --plant <step>
tests/r6/rp178_journey/SOURCES.md                # step -> predecessor test and fixture map
tests/mcp/CMakeLists.txt                         # register backlog.r8_448.ac01 and ac01_plants beside MG-831 (needs ws and ws_mcp targets)
tests/r6/rp178_journey/plants.cmake              # runs the seven plants
```

**Structure Decision**: Registered beside the MG-831 parity test pattern: only `if(TARGET midigenesis_ws_mcp AND TARGET
midigenesis_ws)`, with the same ENVIRONMENT settings; the journey fails (not skips) when an executable path is missing.

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| ~4-5 h, over the 3 h guide | 7 predecessor APIs in one workspace | Split proposal MG-2721a (steps 1-4) and MG-2721b (steps 5-7) |
