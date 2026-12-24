# Implementation Plan: Imported material asks for its send rights on every provider route

**Branch**: `fix/mg-4036-import-rights` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free rule decides whether a request may leave the machine; the provider chain, which every real connection
uses, applies it first. Requests built from an opened song carry the song's material (origin and identity). Each way
that sends song material asks the person once per song and run (GUI), or takes the flag `--send-rights-confirmed`
(command line, MCP host), and records one `mg.send_rights/1` line. A source check proves that every file building a
provider chain either attaches material or declares that it sends no opened song.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev platforms), CMake presets.
**Primary Dependencies**: mg_core (Qt-free: the rule, the book, the tagging layer, contextual actions); Qt 6 support
library (provider chain, consent gate); Qt Widgets (two questions); midigenesis_ws (studio critique, MCP host);
mg_repo_check (source check).
**Storage**: append-only `send-rights.jsonl` in the studio's per-user data folder (GUI); standard error lines (command
line, MCP). Nothing is added to own songs and stored projects replay unchanged; a song built from an imported one holds the
same `source` as the song it was built from (FR-015), in the field every import already writes.
**Testing**: CTest; stand-in providers and stand-in loopback servers only (MG_NO_LIVE_CALLS=1 holds for every test).
**Target Platform**: Windows x64 of record; Linux/macOS development builds.
**Constraints**: no network, no provider call, no spend in tests; own-song request bytes unchanged; no metric or
registry change (decision 325); no silent fallback.

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first: the rule is Qt-free in mg_core; nothing new is sent; refusals happen before any connection. Pass.
- III Safe integrations: the change narrows what the provider integrations may send. Pass.
- IV MIDI correctness: no note changes; the kept origin is a text field of the song beside its notes (FR-015). Pass.
- V Proportionate verification: one planted fault per way plus the source check. Pass.
- VI Honest claims: the privacy line says only what every way now does and names the gap (FR-012); the question says what
  its Yes covers (FR-006). Pass.
- VII Provenance and privacy: confirmation lines hold hashes, ids and labels only; no notes, text or keys. Pass.

## Design

| Piece | File(s) | What changes |
|---|---|---|
| Rule, book, tagging layer | include/midigenesis/ai/send_rights.h, src/ai/consent/send_rights.cpp | `Material.songKey`; origin of any non-empty `source`; `RightsBook` (process-wide, per run); `checkRequest`; `MaterialTaggingProvider`; `songRecordLine`/`appendSongRecord` |
| Request field | include/midigenesis/ai/provider.h | `std::optional<sendrights::Material> material` on `StructuredRequest` (never serialised or hashed) |
| Chain check | src/qt/provider_factory.cpp | `ProviderChain::send` refuses before any layer (`send.rights_unconfirmed`) |
| Consent gate | src/qt/consent.cpp | imported request without a song confirmation: `consent.rights_required`, whatever grant |
| W2 contextual actions | contextual_actions.{h,cpp}, context_action_dialog.cpp, ai_connection.cpp | material on the call; question before `create`; material copied onto each request |
| W3 composer session | composer_session.{h,cpp} | question in `chooseProvider`; provider wrapped in the tagging layer |
| W4/W5 studio critique | studio_critique.cpp, studio_critique_s5a.cpp, studio_host.cpp | `--send-rights-confirmed`; requests tagged; host checks before its chain |
| W6 MCP host | src/cli_ws/mcp_main.cpp | branch heads checked at start; `--send-rights-confirmed` |
| W1, W7..W9 declarations | cli_studio_route.cpp, factory_cli_route.cpp, panels.cpp, provider_studio.cpp, mainwindow.cpp | one `MG-4036 send-rights:` marker line each |
| Source check | tools/repo_check/checks/send_rights_routes.cpp, tests/repo_check/batches/send-rights-routes.cmake | markers and planted self-test |
| Privacy line | include/midigenesis/ai/privacy_summary.h | widened text with the gap of decompiled plans and imported charts (FR-012); no window shows it (MG-4336) |
| Public pages | docs/cli/README.md (local critic), docs/mcp/README.md, docs/guides/privacy-security.md | the same gap in plain words (FR-012) |
| Question endings | send_rights.h/.cpp `YesCovers`; context_action_dialog.cpp, composer_session.cpp | W2 and W3 use `ThisRun`, W1 keeps `ThisSend` (FR-006) |
| Origin | include/midigenesis/core/provenance_rights.h, src/core/provenance_rights.cpp | `importOrigin` (unset only for a song without `source`; empty or not readable gives `unknown`); `keepImportOrigin(to, from)` copies `source` and its rights note when `to` has none (FR-002, FR-015) |
| Origin kept: plans | src/mgl/compiler.cpp, src/orchestration/state.cpp, src/orchestration/specialists/specialist_util.cpp | a plan compiled over a base; a plan revision; a specialist's dry run |
| Origin kept: versions | src/workspace/selective_merge.cpp, merge_conflicts.cpp, take_comp.cpp, commands.cpp; src/mcp/tools/song_workspace_tools.cpp | a merge that takes something, a conflict answered with the other side, a picked take, a sent score without its origin (`change.stage`, `change.commit`, `song.propose`) |
| Origin kept: new songs | src/arrange/song_from_source.cpp, clip_form.cpp; src/generators/harmonize.cpp; src/evolution/evolution.cpp, crossover_catalog.cpp; src/pianoroll/edit.cpp | skeleton, clips, accompaniment, crossover, pasted notes (the clipboard carries the origin) |

## Overlap with other branches

`src/gui/composer_session.cpp` and `.h` are also changed on `feat/locks-central` (tip 39a26aee8b). This feature edits
only `chooseProvider` (not in that branch's hunks) and adds one setter beside `setConsentPrompter` in the header.
`src/qt/cli_studio_route.cpp` gets one marker comment line only.

## Splits

None over 3 h on its own: core rule (1.5 h), chain and gate (1 h), W2+W3 GUI (2 h), W4..W6 command line (1.5 h),
source check (1 h), tests per way (2.5 h). The GUI parts are two question boxes in existing windows.

## Project Structure

Spec folder: specs/4036-mg-4036-rights-every-route/ (spec, plan, research, data-model, contracts/send-rights-routes.md,
quickstart, tasks, checklists).
