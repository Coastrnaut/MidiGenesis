# Data model: RP-102 (C17-R1)

Schema of `lit/C17.json` per `docs/lab/paper/evidence/literature/WORKER-BRIEF.md`; this feature adds or changes fields only as listed.

## Reason (C17-R1)
| Field | Change |
|---|---|
| `links[]` | + StructureNet (if verified); `directness` of Jazz Transformer, Theme Transformer, de Berardinis et al. → `indirect` |
| `contrary[]` | + NotaGen (if verified) |
| `argument_note` | rewritten, <= 4 sentences |
| `no_direct_search` | new one-line string; full trail in `lit/search-log-C17.jsonl` tagged `RP-102` |
| `note` | appended "Revision 3: ..." sentence (merges, directness alignment) |

## Merged item
All scout fields kept, plus:
- `revision`: 3
- `merged_from`: `"scout-music"` or `"scout-contra"`
- `music_domain`: `true`
- `verification`: `{"identity": "<registry record>", "sha256_match": true, "locator_read": true, "date": "..."}`
- `review_status`: `"awaiting re-review"`
- contrary items keep `bearing`

## Trace row (`specs/rp-102-c17-r1-evidence/trace.md`)
| target (work_key / field) | old | new | source |

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason` (stage `full_text`, `claim_reason` `C17-R1`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; notes tag `RP-102 no-direct` or `RP-102 identity`.

## State
candidate → verified → merged (awaiting re-review) → counted at lead re-review; or candidate → dropped (logged).
