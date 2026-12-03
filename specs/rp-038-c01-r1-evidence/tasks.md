# Tasks: Evidence C01-R1 (RP-038)

**Input**: specs/rp-038-c01-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Create scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json after "proceed" and record C01-R1's current links (3, 1 direct) and contrary keys as the pre-merge snapshot in the scratch dir (guards against concurrent edits)

## Phase 3: User Story 1 - Counterevidence complete and answered (P1)
Goal: NotaGen verified and merged as contrary, or dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [X] T003 [US1] Resolve identity of doi:10.24963/ijcai.2025/1134 via Crossref (plain User-Agent `MidiGenesis-research/0.1`) and arXiv 2502.18008 via OpenAlex (bearer header from openalex_key, never printed); compare title, authors, year, venue with the candidate in lit/candidates/scout-contra/C01.json; log each call to lit/search-log-C01.jsonl with notes tagged "RP-038"
- [X] T004 [US1] Recompute sha256 of docs/pdf/arxiv-2502.18008.pdf and compare with `b10f17fd4e0a5914f50a491b5c7a473d8cf6c755691521e8573197f4e6bf1431`
- [X] T005 [US1] Extract text of docs/pdf/arxiv-2502.18008.pdf to the scratch dir and read Sec 4.2/Table 2 and Sec 4.3/Fig 4; correct the paraphrased finding if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check: work_key, DOI and arXiv ID against all C01-R1 links and contrary items in lit/C01.json
- [X] T007 [US1] If T003-T006 pass, append NotaGen to C01-R1.contrary in lit/C01.json keeping every candidate field, setting "revision": 3, adding "merged_from": "scout-contra" and "verified" {identity, hash_match, locator_read, date}; fill `openalex` from T003
- [X] T008 [US1] If any check fails, do not merge; record the reason (T010 row decision=exclude) (not needed: all checks passed)

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Goal: C01-R1.argument_note, at most 4 sentences, names only counted links and contrary items.
Independent test: quickstart.md step 3.
- [X] T009 [US2] Rewrite C01-R1.argument_note in lit/C01.json per research.md D4: MuseCoco + FIGARO + Dai 2021 entail "followed, checkable targets"; strongest counterevidence = end-to-end models (Text2midi, NotaGen if merged) reaching attribute adherence without an explicit layer; answer by scope (general-purpose LLMs, fine-grained attributes); concede the 21-prompt preprint comparison

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T010 [US3] Append one screening row for 2502.18008 to lit/screening-C01.csv (stage=full_text, decision include|exclude, reason, claim_reason=C01-R1)
- [X] T011 [US3] Confirm every T003 registry call has a search-log line in lit/search-log-C01.jsonl

## Phase 6: Polish
- [X] T012 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [X] T013 Validate lit/C01.json parses and C01-R1 still has 3 counted links and 1 direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T006 (T004, T005 parallel with T003) → T007/T008 → T009 → T010 → T011 → T012 → T013.
US2 depends on US1's merge decision; US3 records US1's calls.

## Parallel opportunities
- T003 [registry], T004 [hash], T005 [read] touch different resources and can run together.
- Across features: none on lit/C01.json; RP-038..RP-041 serialize their writes to lit/C01.json.

## Implementation strategy
MVP = US1 (merge decision). Then US2 note, then US3 logs, then polish. Writes limited to lit/C01.json,
lit/search-log-C01.jsonl, lit/screening-C01.csv; no git writes.
