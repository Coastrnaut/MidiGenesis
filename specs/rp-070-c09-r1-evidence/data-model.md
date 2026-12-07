# Data model: RP-070 (C09-R1)

Schema of `lit/C09.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; this feature adds fields only as listed.

## Reason (C09-R1)
| Field | Change |
|---|---|
| `links[]` | unchanged (3 counted: Haerder-Reuter, Gray, Pillai) |
| `contrary[]` | + Mohan et al. 2018, + Rebello et al. 2020 (if verified) |
| `argument_note` | rewritten, <= 4 sentences (keeps NTFS and WAL corrections) |
| `no_direct_search` | new one-line string (queries, sources, result, date); full trail in `lit/search-log-C09.jsonl` tagged `RP-070` |

## Merged contrary item
All scout fields kept (including `entailment`, `cache_file`, `source_url`), plus:
- `bearing`: how it limits the reason (Rebello has one; Mohan gets one derived from its `entailment`/`counterevidence`)
- `revision`: 3
- `merged_from`: `"scout-repro"` or `"scout-contra"`
- `verification`: `{"identity": "<registry id or page>", "sha256_match": true, "locator_read": true, "date": "..."}`
- `review_status`: `"awaiting re-review"`

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (stage `full_text`, `claim_reason` `C09-R1`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-070 no-direct`.

## State
candidate → verified → merged (awaiting re-review) → accepted at lead re-review; or candidate → dropped (logged).
