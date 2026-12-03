# Data model: RP-058 (C06-R1)

Schema of `lit/C06.json` per `docs/lab/paper/lit/WORKER-BRIEF.md`; this feature adds fields only as listed.

## Reason (C06-R1)
| Field | Change |
|---|---|
| `links[]` | + merged Saunders et al. (if verified) |
| `contrary[]` | + merged Valmeekam et al. (if verified) |
| `argument_note` | rewritten, <= 4 sentences |
| `no_direct_search` | new: `{"queries": [<search-log refs>], "sources": [...], "result": "no direct study found", "date"}` |

## Merged link / contrary item
All scout fields kept, plus:
- `revision`: 3
- `merged_from`: `"scout-hci"` or `"scout-contra"` (list if two scouts)
- `directness`: verified value; `scout_directness`: scout's label when different
- `verification`: `{"identity": "openalex|crossref id", "sha256_match": true, "locator_read": true, "date"}`
- `review_status`: `"awaiting re-review"`

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (stage `full_text`, `claim_reason` `C06-R1`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-058 no-direct`.

## State
candidate → verified → merged (awaiting re-review) → counted (after lead's re-review); or candidate → dropped (logged).
