# Data model: RP-073 (C09-R4)

## Reason (C09-R4)
| Field | Change |
|---|---|
| `links[]` | + Hentschel et al. (direct, provisional); + Polfreman et al. only if its locator supports the positive half |
| `contrary[]` | + Boutard and Guastavino; + Polfreman et al. otherwise |
| `argument_note` | rewritten, <= 4 sentences |
| `no_direct_search` | one-line string only if no direct link survives verification |

## Merged item
All scout fields kept, plus `revision`: 3, `merged_from`: `"scout-repro"`, `directness` (verified),
`scout_directness` (when different), `bearing` (contrary items), `verification` {identity, sha256_match,
locator_read, date}, `review_status`: `"awaiting re-review"`.

## Screening row / search-log line
As RP-070, with `claim_reason` C09-R4 and notes tag `RP-073`.

## State
candidate → verified → merged (awaiting re-review) | dropped (logged).
