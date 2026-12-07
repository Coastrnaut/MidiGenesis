# Data model: RP-104 (C17-R3)

Schema of `lit/C17.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; changes only as listed.

## Reason (C17-R3)
| Field | Change |
|---|---|
| `links[]` | + up to 6 merged supports; Chang et al. `directness` → `indirect` |
| `contrary[]` | + de Clercq 2017 (if verified) |
| `dropped_links[]` | unchanged (SketchNet); Huang et al. is logged in screening if dropped, not added here |
| `argument_note` | rewritten, <= 4 sentences |
| `note` | appended "Revision 3: ..." sentence |

## Merged item
All scout fields kept, plus `revision` 3, `merged_from` (`"scout-hci"` or `"scout-music"`), `music_domain` true,
`verification` `{"identity","sha256_match","locator_read","date"}`, `review_status` "awaiting re-review"; `directness`
set by research D2 (scout value overridden only with a trace row); contrary item keeps `bearing`.

## Trace row (`trace.md`)
| target (work_key / field) | old | new | source |

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (`claim_reason` C17-R3).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-104 identity`.

## State
candidate → verified → merged (awaiting re-review) → counted at lead re-review; or dropped (logged).
