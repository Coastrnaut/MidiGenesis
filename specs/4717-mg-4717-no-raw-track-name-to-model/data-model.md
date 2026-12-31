# Data model: MG-4717

## StudyWindow (`include/midigenesis/orchestration/full_song_workflow.h:57-65`)

| Field | Change | Rule |
|-------|--------|------|
| `track` | unchanged | the reference song's own name; local use only (plan, records, batching), never sent |
| `trackId` | **new**, `StableId` | the reference track's id, set in `studyWindows` |
| `key` | unchanged | the plan's key; never sent, and the one name of the window in every record, tool log, receipt and checkpoint (FR-008). The sent `task` field is `track<i>@<from>-<to>` (or `track@...`), never built from a name (contract); `windowOfSentTask` leads back from it |

## WindowPlace (`include/midigenesis/orchestration/result_ingestion.h:176-180`)

| Field | Change | Rule |
|-------|--------|------|
| `section`, `fromBar`, `toBar` | unchanged | numbers only |
| `track` | unchanged, never written into output | kept for callers' records |
| `trackId` | **new**, `StableId`, default 0 | 0 = unknown, gives "the window's track"; every caller passes the window's id, and test songs and the canonical song use nonzero track ids |

## Window track words (derived, not stored)

One of three forms (contract `contracts/window-place.md`):

| Condition in the base snapshot | Words |
|--------------------------------|-------|
| track with `trackId` exists, its name matches exactly one track, its sent name has 3+ characters, no private part | its sent name (`SentTrackNames::at`) |
| track exists, any other case (2+ matches, sent name under 3 characters, private part or unreadable marks) | `track at position N (counted from 0)` |
| no track with `trackId` (or `trackId` = 0) | `the window's track` |

## Audit row (research.md R5)

site (file:line), what is written, destination, decision from the closed list of spec FR-006 (fixed here + test / safe + one
of its listed reasons / handed to a named id / proposed follow-up).
