# Data model: Evidence C01-R3 (RP-040)

Reuses `specs/rp-001-evidence-round2/data-model.md` and the merged-item shape of
`specs/rp-038-c01-r1-evidence/data-model.md`.

## Link (merged): Music Atelier
All candidate fields kept (`work_key doi:10.24963/ijcai.2026/614`, locator Sec 4.3 / Table 4 / Fig 3, cache
`ijcai2026-music-atelier.pdf`, sha256 `d103542f...28e00f`); set `revision: 3`, `merged_from: "scout-music"`, add
`verified`. Validation: `access == "full_text"`, hash match, `directness` per D1, limitations per D1.

## Link (corrected): Yuan et al. 2025
`directness: "indirect"` (was "direct" in working copy).

## No-direct search record (`no_direct_search`, only if no direct link survives)
`{"concluded": "none found", "date", "queries": [{"source","query","filters","returned","examined"}...],
"sources": ["OpenAlex","Crossref"], "prior_queries_ref": "search-log-C01.jsonl lines ... ; scout-music search-log"}`
Validation: `len(queries) >= 6`, `len(set(sources)) >= 2`.

## Reason C01-R3 (after)
- `links`: Atil, Ouyang, Yuan (indirect) + Music Atelier (direct) → 4, 1 direct; or 3, 0 direct + trail.
- `argument_note`: <= 4 sentences per research D4.

## State
candidate → merged (unreviewed) → re-reviewed | candidate → dropped → `no_direct_search` written.
