# Implementation Plan: Specialists that did not run

**Branch**: `feat/b1000-ai-music-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One small function gets the session's roles and the skipped roles and returns the four entries. The studio, the two commands and
the role list print them.

## Technical Context

**Language/Version**: C++20, Qt-free core | **Testing**: one new case in `plan_honesty_check`, two Qt tests extended
**Constraints**: no change to the roles, requests or notes; no regular expressions

## Constitution Check

I to VII: pass. C++ only, offline, no lock or approval touched, planted case written, no claim of quality, no recorded file changed.
Post-design re-check: unchanged.

## Design

1. `orchestration/specialist_stage.h`: `songSpecialists(roleOrder, skippedRoles)`, `songSpecialistsWithoutRoles()` for the command,
   `songSpecialistsText` and `songSpecialistsJson`.
2. `AiSongFlow::composerUpdated` adds the text after "Staged per role".
3. `studio song create` and `song status` add `specialists`.
4. `RoleCatalogEntry::detail` adds its line for a role that `aiSongSessionRoles()` does not hold and that is one of the four.
5. `docs/guides/ai-composer.md`: one entry in the list under "Routing roles to providers"; the table of the durable session in the
   reference guide gets the same sentence.

## Project Structure

```text
include/midigenesis/orchestration/specialist_stage.h, src/orchestration/specialists/specialist_stage.cpp
src/orchestration/roles/role_catalog_view.cpp, src/gui/ai_song_flow.cpp, src/cli/studio/studio_song.cpp
docs/guides/ai-composer.md, docs/lab/reference/guides/ai-composer.md
tests/mgl/plan_honesty_check.cpp, tests/gui/test_ai_song_flow.cpp, tests/gui/test_role_catalog_panel.cpp
```

**Structure Decision**: no data-model.md; the fields are in [contracts/specialists.md](contracts/specialists.md).
