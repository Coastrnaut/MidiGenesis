# Data model: MG-4717

## StudyWindow (`include/midigenesis/orchestration/full_song_workflow.h:57-65`)

| Field | Change | Rule |
|-------|--------|------|
| `track` | unchanged | the reference song's own name; local use only (plan, records, batching), never sent |
| `trackId` | **new**, `StableId` | the reference track's id, set in `studyWindows` |
| `key` | unchanged | internal; the sent `task` field is derived separately (contract) |

## WindowPlace (`include/midigenesis/orchestration/result_ingestion.h:176-180`)

| Field | Change | Rule |
|-------|--------|------|
| `section`, `fromBar`, `toBar` | unchanged | numbers only |
| `track` | unchanged, never written into output | kept for callers' records |
| `trackId` | **new**, `StableId`, default 0 | 0 = unknown, gives "the window's track" |

## Window track words (derived, not stored)

One of three forms (contract `contracts/window-place.md`):

| Condition in the base snapshot | Words |
|--------------------------------|-------|
| track with `trackId` exists and its name matches exactly one track | its sent name (`SentTrackNames::at`) |
| track exists, its name matches 2+ tracks | `track at position N (counted from 0)` |
| no track with `trackId` (or `trackId` = 0) | `the window's track` |

## Audit row (research.md R5)

site (file:line), what is written, destination, decision (fixed here / safe + reason / proposed follow-up).
