# Data model: RP-059 (C06-R2)

Schema of `lit/C06.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; this feature adds fields only as listed.

## Reason (C06-R2)
| Field | Change |
|---|---|
| `links[]` | + verified candidates that are direct or add a new method; Snell et al. once |
| `contrary[]` | unchanged unless a candidate's finding is contrary on reading |
| `argument_note` | rewritten, <= 4 sentences |
| `no_direct_search` | new only if no music link is merged: one-line string summary (queries, sources, result, date); the full query trail stays in `lit/search-log-C06.jsonl`, each line tagged in `notes` with the RP id (lead decision 2026-12-03) |

## Merged link / contrary item
All scout fields kept, plus:
- `revision`: 3
- `merged_from`: `"scout-hci"`, `"scout-llm"` or a list (Snell et al.: `["scout-llm","scout-contra"]`)
- `directness`: verified value; `scout_directness`: scout's label when different
- `verification`: `{"identity": "openalex|crossref id", "sha256_match": true, "locator_read": true, "date"}`
- `review_status`: `"awaiting re-review"`

## Item found by the directness search (not a scout candidate)
Same fields as a merged item, verified the same way, but `found_by` (the RP id and search step) replaces `merged_from`. If such a direct link is merged, the reason gets no `no_direct_search` field; the trail stays in the search log.

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (stage `full_text`, `claim_reason` `C06-R2`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-059 no-direct`.

## State
candidate → verified → merged (awaiting re-review) → counted (after lead's re-review); or candidate → dropped (logged).

## Additional fields for RP-059
- `scout_work_key`: the scout's identifier when the resolved identifier differs (D2).
- `halves`: `"damage"`, `"confined"` or `"both"`: which half of the reason the link supports.
