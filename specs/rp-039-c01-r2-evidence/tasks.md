# Tasks: Evidence C01-R2 (RP-039)

**Input**: specs/rp-039-c01-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-038 (serialized writes to lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ (create if missing) for extracted text and registry responses

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json and snapshot C01-R2's links (3, 1 direct) and contrary keys (ChatMusician, MuPT, Tam et al.) to the scratch dir

## Phase 3: User Story 1 - Cost of typed constraints on the record (P1)
Goal: Grammar-Aligned Decoding verified and merged as contrary, or dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Resolve identity of doi:10.52202/079017-0774 via Crossref and arXiv 2405.21047 via OpenAlex (bearer header, never printed); compare title, authors (Park; Wang; Berg-Kirkpatrick; Polikarpova; D'Antoni), year 2024, venue NeurIPS with lit/candidates/scout-contra/C01.json; log each call to lit/search-log-C01.jsonl with notes tagged "RP-039"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2405.21047.pdf; must equal the candidate's `cache_sha256` in lit/candidates/scout-contra/C01.json
- [X] T005 [P] [US1] Extract text to the scratch dir and read Abstract, Sec 1 and Sec 4 (Figs 5-7); confirm tasks are SyGuS and constituency parsing, `directness` "indirect", and correct the finding if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check against C01-R2.contrary only (ChatMusician may stay in both lists)
- [X] T007 [US1] If T003-T006 pass, append the item to C01-R2.contrary in lit/C01.json with every candidate field, "revision": 3, "merged_from": "scout-contra", "verified" {identity, hash_match, locator_read, date}, and the OpenAlex ID from T003
- [X] T008 [US1] If any check fails, do not merge; the reason goes to the T010 screening row (decision=exclude) (not needed: all checks passed)

## Phase 4: User Story 2 - Note follows only from counted evidence (P1)
Independent test: quickstart.md step 3.
- [X] T009 [US2] Rewrite C01-R2.argument_note in lit/C01.json per research.md D4 (<= 4 sentences): ChatMusician malformed output; Synchromesh/PICARD prevention in code/SQL; strongest counterevidence ChatMusician fine-tuned 99.6% parseable (and MuPT representation fix); cost side Tam et al. + Grammar-Aligned Decoding, with MidiGenesis's post-generation validation labelled "design property of this system" and the retry cost conceded; no claim that typed output improves musical quality (drop the design clause first if 4 sentences cannot hold it)

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T010 [US3] Append one screening row for 2405.21047 to lit/screening-C01.csv (stage=full_text, decision, reason, claim_reason=C01-R2)
- [X] T011 [US3] Ensure every T003 call has a line in lit/search-log-C01.jsonl

## Phase 6: Polish
- [X] T012 Run quickstart.md steps 1-5; fix failures in the three lit files only
- [X] T013 Validate lit/C01.json parses; C01-R2 still 3 counted / 1 direct; status for the lead "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 [P] → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013. Starts after RP-038 T013.

## Parallel opportunities
T003-T005 (registry, hash, reading) are independent.

## Implementation strategy
MVP = US1 merge decision; then US2 note; then US3 logs; polish. Writes only to the three lit files; no git writes.
