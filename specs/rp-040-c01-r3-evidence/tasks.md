# Tasks: Evidence C01-R3 (RP-040)

**Input**: specs/rp-040-c01-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md,
contracts/no-direct-search.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-039 (serialized writes to lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ for extracted text and registry responses

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json and snapshot C01-R3's links (Atil, Ouyang, Yuan) with their directness labels to the scratch dir

## Phase 3: User Story 1 - Music-domain direct link or documented absence (P1)
Goal: Music Atelier verified and merged as direct, or dropped; 6+ trail queries logged either way.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Resolve identity of doi:10.24963/ijcai.2026/614 via Crossref and OpenAlex W7213429028 (bearer header, never printed); compare title, authors (Hu; Liu; Zhang; Fontaine; Chen), year 2026, venue IJCAI-26 with lit/candidates/scout-music/C01-R3.json; log calls to lit/search-log-C01.jsonl with notes tagged "RP-040"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/ijcai2026-music-atelier.pdf; must equal `d103542fda99d2e06c67423161dff61822b86bbd34529a9b24eae5763f28e00f`
- [X] T005 [P] [US1] Extract text and read Sec 4.3 "Stability of Realization under Fixed Reasoning" (Insight 5, PDF p.7) and Table 4 / Fig 3 (PDF p.6); confirm repeated runs from identical intent and reasoning gave different ABC output; note whether sampling settings are stated anywhere in the paper; correct the finding if needed (quotes < 15 words)
- [X] T006 [US1] Decide directness per research.md D1 ("direct if Sec 4.3 shows repeated LLM runs from identical input giving different symbolic music"); set limitations to state idea-level measurement, one worked example (11 runs) and sampling settings (stated or "not stated")
- [X] T007 [US1] Duplicate check against C01-R3.links; if T003-T006 pass, append the item to C01-R3.links in lit/C01.json with every candidate field, "revision": 3, "merged_from": "scout-music", "verified" {identity, hash_match, locator_read, date}
- [X] T008 [US1] Run at least 6 new queries across OpenAlex and Crossref (publication_year 2023-2026 where useful, per-page <= 10) for music-domain LLM run-to-run variation: synonyms run-to-run variability / nondeterminism / reproducibility / repeated generations / consistency × symbolic music / ABC notation / MIDI / LLM composition, plus one forward-chaining step (OpenAlex `cites:` on Atil et al., filtered for music); log each to lit/search-log-C01.jsonl tagged "RP-040 trail"
- [X] T009 [US1] If no direct link survives T007, write C01-R3.no_direct_search in lit/C01.json per contracts/no-direct-search.md ("len(queries) >= 6", ">= 2 distinct sources", conclusion, date, prior_queries_ref) (not needed: Music Atelier survived as a direct link; the 8-query trail is in the search log)

## Phase 4: User Story 2 - Directness label matches the review (P1)
Independent test: quickstart.md step 1 (Yuan indirect).
- [X] T010 [US2] Set Yuan et al. 2025 (doi:10.52202/085713-5653) `directness` to "indirect" in C01-R3.links of lit/C01.json if not already, and add a screening note row "aligned with review-round2-C01-C02-C03-C17" to lit/screening-C01.csv

## Phase 5: User Story 3 - Honest note scope (P1)
Independent test: quickstart.md step 4.
- [X] T011 [US3] Rewrite C01-R3.argument_note in lit/C01.json per research.md D4 (<= 4 sentences): hosted APIs vary at temperature 0 and fixed seed (Atil, Ouyang); mechanism (Yuan) and music-domain realisation variation (Music Atelier, if merged); repeatability must come from a downstream seeded stage, a design property tested in X1, not literature; concede local FP32 near-determinism and the idea-level, single-example music evidence

## Phase 6: Polish
- [X] T012 Append screening rows (Music Atelier decision; any trail hits screened) to lit/screening-C01.csv
- [X] T013 Run quickstart.md steps 1-5; fix failures in the three lit files only
- [X] T014 Validate lit/C01.json parses; report C01-R3 counts (4/1 or 3/0 + trail); status "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 [P] → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014. Starts after RP-039.

## Parallel opportunities
T003-T005 independent; T008 queries may run while T005 reading proceeds (respect OpenAlex limits).

## Implementation strategy
MVP = US1 (merge decision plus trail). Then US2 label, US3 note, polish. Writes only to the three lit files; no git writes.
