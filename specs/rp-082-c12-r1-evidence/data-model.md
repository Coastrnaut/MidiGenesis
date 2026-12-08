# Data model: RP-082 (C12-R1)

Schema of `lit/C12.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; this feature adds fields only as listed.

## Reason (C12-R1)
| Field | Change |
|---|---|
| `links[]` | + verified scout-sys candidates (up to 6) |
| `contrary[]` | + Do NOT Think That Much; + Budget Boundary Effects (strict-cap finding) |
| `argument_note` | rewritten, <= 4 sentences; `argument_note_revision` incremented |
| `no_direct_search` | not added (counted direct link L1 exists) |

## Merged link / contrary item
All scout fields kept, plus:
- `revision`: 3
- `merged_from`: `"scout-sys"` or `"scout-contra"`
- `music_domain`: `false` or `true`
- `directness`: verified value (review label wins); `scout_directness`: scout label when different
- `verification`: `{"identity": "<registry record>", "sha256_match": true, "locator_read": true, "date": "..."}`
- `review_status`: `"awaiting re-review"`

## Audit trace (`verification.md` in this directory)
One row per candidate: work key, identity source and result, cache file, sha256 match, locator read (yes/corrected),
decision, destination (links/contrary/dropped), note.

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (stage `full_text`, `claim_reason` `C12-R1`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-082 verify`.

## State
candidate → verified → merged (awaiting re-review) → counted (after lead's re-review); or candidate → dropped (logged).
