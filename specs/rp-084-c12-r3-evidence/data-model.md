# Data model: RP-084 (C12-R3)

Schema of `lit/C12.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; this feature adds fields only as listed.

## Reason (C12-R3)
| Field | Change |
|---|---|
| `links[]` | + verified scout-sys candidates (up to 6) |
| `contrary[]` | + idempotency-key and verify-before-retry findings; + back-off retry finding (incident study) |
| `argument_note` | rewritten, <= 4 sentences; `argument_note_revision` incremented |
| `no_direct_search` | one-line string only if no direct link verifies; trail in the search log tagged `RP-084 no-direct` |

## Merged item
All scout fields kept, plus `revision` 3, `merged_from` "scout-sys", `music_domain`, verified `directness`
(`scout_directness` if changed), `verification` {identity, sha256_match, locator_read, date}, `review_status`
"awaiting re-review".

## Audit trace (`verification.md`)
One row per candidate: work key, identity, cache file, sha256 match, locator read, decision, destination, note.

## Screening row / search-log line
As in RP-082, with `claim_reason` C12-R3 and notes tag `RP-084`.

## State
candidate → verified → merged (awaiting re-review) → counted; or dropped (logged).
