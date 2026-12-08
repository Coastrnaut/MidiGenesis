# Data model: RP-103 (C17-R2)

Schema of `lit/C17.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; changes only as listed.

## Reason (C17-R2)
| Field | Change |
|---|---|
| `links[]` | + Van Balen et al. 2013, + Agres et al. 2016, + Kaneshiro et al. 2017 (each if verified) |
| `contrary[]` | unchanged (empty) |
| `dropped_links[]` | unchanged (Hooked stays dropped) |
| `argument_note` | rewritten, <= 4 sentences |
| `note` | appended "Revision 3: ..." sentence (merges, Hooked skipped) |

## Merged item
All scout fields kept, plus `revision` 3, `merged_from` (`"scout-music"` or `"scout-theory"`), `music_domain` true,
`verification` `{"identity","sha256_match","locator_read","date"}`, `review_status` "awaiting re-review"; Kaneshiro et
al. also gets the resolved `openalex` ID.

## Trace row (`trace.md`)
| target (work_key / field) | old | new | source |

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (`claim_reason` C17-R2; Hooked rows `exclude`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-103 identity`.

## State
candidate → duplicate? (skip, logged) → verified → merged (awaiting re-review) → counted at lead re-review; or dropped.
