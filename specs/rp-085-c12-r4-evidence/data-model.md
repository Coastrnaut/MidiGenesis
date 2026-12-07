# Data model: RP-085 (C12-R4)

Schema of `lit/C12.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; this feature adds fields only as listed.

## Reason (C12-R4)
| Field | Change |
|---|---|
| `links[]` | + verified scout-sys candidates (up to 4) |
| `contrary[]` | + Budget Boundary Effects reporting caveat if it bears against (otherwise none) |
| `argument_note` | rewritten, <= 4 sentences; `argument_note_revision` incremented |
| `no_direct_search` | not added (2 counted direct links) |

## Merged item
All scout fields kept, plus `revision` 3, `merged_from` "scout-sys", `music_domain`, verified `directness`
(`scout_directness` if changed), `verification` {identity, sha256_match, locator_read, date}, `review_status`
"awaiting re-review".

## Audit trace (`verification.md`)
One row per candidate: work key, identity, cache file, sha256 match, locator read, decision, destination, note.

## Screening row / search-log line
As in RP-082, with `claim_reason` C12-R4 and notes tag `RP-085`.

## State
candidate → verified → merged (awaiting re-review) → counted; or dropped (logged).
