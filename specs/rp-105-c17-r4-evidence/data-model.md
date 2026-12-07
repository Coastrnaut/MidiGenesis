# Data model: RP-105 (C17-R4)

Schema of `lit/C17.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; changes only as listed.

## Reason (C17-R4)
| Field | Change |
|---|---|
| `links[]` | + MusIAC (if verified) |
| `contrary[]` | unchanged (FaderNets, MuseCoco, Ebrahimzadeh et al.) |
| `argument_note` | rewritten, <= 4 sentences, round-2 numbers unchanged |
| `note` | appended "Revision 3: ..." sentence superseding "Only 2 support links" |

## Merged item
All scout fields kept, plus `revision` 3, `merged_from` "scout-music", `music_domain` true, `verification`
`{"identity","sha256_match","locator_read","date"}`, `review_status` "awaiting re-review".

## Trace row (`trace.md`)
| target (work_key / field) | old | new | source |

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (`claim_reason` C17-R4).

## Search-log line
notes tag `RP-105 identity`.

## State
candidate → verified → merged (awaiting re-review) → counted at lead re-review; or dropped (logged).
