# Data model: RP-058 (C06-R1)

Schema of `lit/C06.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; this feature adds fields only as listed.

## Reason (C06-R1)
| Field | Change |
|---|---|
| `links[]` | + merged Saunders et al. (if verified) |
| `contrary[]` | + merged Valmeekam et al. (if verified) |
| `argument_note` | rewritten, <= 4 sentences |
| `no_direct_search` | new: one-line string summary (queries, sources, result, date); the full query trail stays in `lit/search-log-C06.jsonl`, each line tagged in `notes` with the RP id (lead decision 2026-12-03) |

## Merged link / contrary item
All scout fields kept, plus:
- `revision`: 3
- `merged_from`: `"scout-hci"` or `"scout-contra"` (list if two scouts)
- `directness`: verified value; `scout_directness`: scout's label when different
- `verification`: `{"identity": "openalex|crossref id", "sha256_match": true, "locator_read": true, "date"}`
- `review_status`: `"awaiting re-review"`

## Item found by the directness search (not a scout candidate)
Same fields as a merged item, verified the same way, but `found_by` (the RP id and search step) replaces `merged_from`. If such a direct link is merged, the reason gets no `no_direct_search` field; the trail stays in the search log.

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (stage `full_text`, `claim_reason` `C06-R1`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-058 no-direct`.

## State
candidate → verified → merged (awaiting re-review) → counted (after lead's re-review); or candidate → dropped (logged).
