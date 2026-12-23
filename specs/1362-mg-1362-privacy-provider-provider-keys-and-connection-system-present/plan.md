# Implementation Plan: MG-1362 Show assumed model limits and the model's retirement date

**Branch**: `feat/spec-ahead-3` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two parts, gated together or apart:

| Part | Id | Scope | Estimate |
|------|----|-------|----------|
| Core + service | MG-1362 | read `retires_at` from the Claude model list; carry the date, the state and the previous date in the saved model metadata (old snapshots unchanged); a Qt-free retirement view; the parameter store keeps the previous date on a refresh that changes it | about 1.5 h |
| Studio window | MG-1362-gui | the MG-588 Advanced provider parameters panel labels unstated limits "assumed" (from the existing MG-2577 limits view) and shows the retirement line | about 1.5 h |

AC-1 is fully a window change: the Qt-free rule that a limit nobody stated is a working assumption is already on main
(`mg::ai::limitsView`, include/midigenesis/ai/model_parameters.h:162-176, MG-2577), but no screen uses it
(`git grep limitsView` finds only the core and tests/core_standalone/provider_limits_check.cpp). The panel shows
`describeParameters` rows only (src/gui/provider_parameters_panel.cpp:141-151), whose source column reads "MidiGenesis
default" or "from the documented model table" with no "assumed" label.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), Qt 6 Widgets for the panel only
**Primary Dependencies**: mg_core (`mg::ai` model parameters, Claude connect parser), mg_qt (`ProviderParameterStore`), mg_gui
**Storage**: per-user settings, `providers/parameters/<kind>/metadata` JSON text version 1 (src/qt/provider_parameters.cpp:91-96)
**Testing**: CTest; Qt-free `mg_core_tests provider_limits_check <mode>`; QTest slots of `test_provider_parameters_panel` (offscreen, scripted models port)
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Constraints**: mg_core stays Qt-free; zero outbound connections; no provider request; old snapshots read back unchanged

## Code facts (read 2026-12-22)

- Official model list reference (platform.claude.com, List Models): each model has `retires_at` (RFC 3339 or null, "the
  currently scheduled retirement date", may be revised; a past date on a deprecated model means overdue, `lifecycle` is
  the retirement signal), `deprecated_at` and `lifecycle` (active | deprecated | retired).
- src/ai/provider/claude_connect.cpp:195-213 parses each entry; `lifecycle` is read (line 204), `retires_at` is not.
  `parseRfc3339` (line 151, declared claude_connect.h:71) returns 0 when unreadable.
- include/midigenesis/ai/claude_connect.h:46-57 `ListedClaudeModel`.
- include/midigenesis/ai/model_parameters.h:35-47 `ModelMetadata`; `metadataFromListedModel` (model_parameters.cpp:56);
  `metadataToJson` (300-317, version 1, optional keys written only when set) and `metadataFromJson` (319-344, unknown
  keys ignored).
- src/qt/provider_parameters.cpp:121-129 `deriveAndApply` saves the new metadata over the old; callers
  src/qt/claude_connect_service.cpp:167 (Claude connect) and src/gui/ai_connection.cpp:216 (local).
- tests/gui/test_provider_parameters_panel.cpp (slots at 74-81, scripted MOCK models port, no provider contacted) is
  registered by the glob in tests/qt/CMakeLists.txt:521; tests/qt/CMakeLists.txt is included at tests/CMakeLists.txt:44,
  before tests/privacy_provider.cmake (line 250), so a guarded `if(TEST test_provider_parameters_panel)` there works.

## Design

Core (MG-1362):
1. `ListedClaudeModel` gains `std::string retiresAt` (as given, clipped to 64 characters) and `std::int64_t retiresEpoch`
   (`parseRfc3339`, 0 = not stated or unreadable). Parsed in claude_connect.cpp beside `lifecycle`.
2. `ModelMetadata` gains `retiresOn` (UTC date `YYYY-MM-DD`, empty = not stated), `lifecycle` (empty = active or not
   stated; only "deprecated" or "retired" are kept) and `previousRetiresOn` (empty = no change to show).
   `metadataFromListedModel` fills the first two. `metadataToJson` writes `retires_on`, `lifecycle` and
   `previous_retires_on` only when non-empty, so a snapshot without them is byte-identical to today's;
   `metadataFromJson` reads them when they are strings of the right shape and ignores them otherwise (never fails on
   them, so old and odd snapshots read back as before).
3. New Qt-free `RetirementView retirementView(const ModelMetadata& m, std::string_view todayUtc)` in model_parameters.h:
   state `not_stated | scheduled | changed | overdue | retired`, the date, the previous date and the line of text (see
   contracts/retirement-view.md). Local models: "No retirement date stated by the local server".

Service (MG-1362, src/qt):
4. `ProviderParameterStore::deriveAndApply`: before saving, read the stored metadata of the same kind. Same model id and
   a stored non-empty date different from the new one: `previousRetiresOn` = stored date. Same date, another model or no
   stored metadata: `previousRetiresOn` empty. Nothing else changes; no workspace, project or song is touched.

Window (MG-1362-gui, src/gui):
5. `ProviderParametersPanel::showValues` reads `mg::ai::limitsView(p)`; for the context window and model output maximum
   rows with authority `unknown`, the source label reads "assumed: <source>" (object names unchanged, accessible
   description says "assumed, not stated by the provider"). Provider and your-setting rows are unchanged.
6. A new read-only row `paramsRetirement` (label "Retirement") shows `retirementView(...).text`, with the same
   accessible name pattern; refreshed in `refresh()`.

## Constitution Check

- Qt-free core: items 1-3 live in mg_core; the store and panel stay in mg_qt and mg_gui. PASS.
- Offline default, no provider calls in tests: the screen reads saved metadata; tests use the scripted models port. PASS.
- Replay: snapshots without the new keys read and write unchanged (FR-007); no project data is written (FR-006). PASS.
- No metric registry rows; no spend. PASS.
- GUI split: item 5-6 is MG-1362-gui. PASS.

## Project Structure

```text
include/midigenesis/ai/claude_connect.h      # ListedClaudeModel: retiresAt, retiresEpoch
src/ai/provider/claude_connect.cpp           # parse retires_at
include/midigenesis/ai/model_parameters.h    # ModelMetadata fields; RetirementView, retirementView
src/ai/provider/model_parameters.cpp         # fill, JSON, view
src/qt/provider_parameters.cpp               # previous date on a changed refresh
src/gui/provider_parameters_panel.{h,cpp}    # assumed labels, retirement row (MG-1362-gui)
tests/core_standalone/provider_limits_check.cpp  # modes cap0076_ac02_core
tests/gui/test_provider_parameters_panel.cpp     # slots assumedLimitsLabelled, retirementDateShownAndChanged
tests/privacy_provider.cmake                 # registrations
```

## Complexity Tracking

None.
