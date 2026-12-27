# Implementation Plan: MG-2523 Provider profile name on role task cards (extends MG-468)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`buildTaskCard` and `roleTaskCardsFor` (`src/orchestration/roles/role_task_cards.cpp`) gain an optional pointer to the
configured `ai::ProviderProfileRegistry`. With it, the provider line (today `"provider profile " + id`, line 105) becomes
`"provider <name> (<kind>, model <model>), profile <id>"`, or the "not configured on this computer" text; without it the
MG-468 text is unchanged. Secret-like labels are detected with the existing redaction helpers (`ai/secret_scan.h`).

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core orchestration (`role_task_cards.h`) and ai
(`provider_profile.h`, `secret_scan.h`). **Storage**: none; read-only. **Testing**: CTest, Qt-free standalone check in
`mg_core_tests` registered in `tests/agentviz.cmake` beside `agentviz_task_cards_check`. **Target Platform**: Windows of
record, Linux/macOS dev. **Project Type**: desktop app, Qt-free core. **Performance Goals**: none new.
**Constraints**: mg_core Qt-free; no key or credential ever shown; callers without profiles see MG-468 text.
**Scale/Scope**: one session's cards.

## Constitution Check

- II Qt-free deterministic core: PASS. VI honest labelling (mock and unknown model texts kept): PASS.
- VII privacy: labels screened by the existing redaction rules; only label, kind, model and id shown: PASS.
Post-design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_task_cards.h   # TaskCard: optional profileName, profileConfigured; a last argument const ai::ProviderProfileRegistry* = nullptr
src/orchestration/roles/role_task_cards.cpp           # provider line with name; unchanged path when registry is null
tests/core_standalone/task_card_profile_name_check.cpp  # new: ac01 + planted reversion
tests/agentviz.cmake                                  # register backlog.r8_250.ac01
src/gui/role_task_cards_panel.*, role_views_host.*, studio_shell.cpp  # a live source of the configured profiles
tests/gui/test_role_task_cards_panel.cpp              # the screen names the provider
```

**Structure Decision**: the defaulted argument keeps every other caller (`ai_activity.cpp`,
`task_timeline_events.cpp`, both standalone checks) on the MG-468 text.

## Complexity Tracking

None.
