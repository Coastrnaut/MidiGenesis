---

description: "Task list for RP-054 Evidence C05-R1"
---

# Tasks: Evidence C05-R1 (tool observations ground reasoning)

**Input**: Design documents from `specs/rp-054-c05-r1-evidence/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/c05-r1-merge.md, quickstart.md

**Tests**: No automated tests requested; validation is the quickstart checks (T013).

**Organization**: Tasks are grouped by user story. Paths are relative to the repository root; `SCRATCH` is
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c05/`.
All shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-054-c05-r1-evidence` and `SPECIFY_FEATURE_NO_PERSIST=1`.
Writes go only to `docs/lab/paper/lit/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; no git writes.

## Phase 1: Setup

- [X] T001 Confirm the lead's "proceed" message has arrived and that no other agent is editing docs/lab/paper/lit/C05.json (compare its mtime and content hash with a copy saved to SCRATCH/C05.before.json)
- [X] T002 [P] Extract full text of docs/pdf/arxiv-2601.11556.pdf, docs/pdf/arxiv-2306.09541.pdf and docs/pdf/acl-2024.emnlp-main.637.pdf with `pdftotext -layout` into SCRATCH/txt/

## Phase 2: Foundational

- [X] T003 Recompute sha256 of the three cached PDFs in docs/pdf/ and compare with each candidate's `cache_sha256` (lit/candidates/scout-hci/C05-R1.json, lit/candidates/scout-contra/C05.json); record match or mismatch in SCRATCH/verify-r1.md
- [X] T004 Resolve identity of the three works via OpenAlex (bearer header from openalex_key, never printed) or Crossref `works/DOI`; append one line per lookup to docs/lab/paper/lit/search-log-C05.jsonl as `{date, source, query, filters, returned, examined, notes}`

## Phase 3: User Story 1 - Reason gains a verified music-domain link (P1)

**Goal**: CSyMR merged as a direct link if verified; Ferdowsi screened out for C05-R1.
**Independent Test**: quickstart steps 2-4 and 6.

- [X] T005 [US1] Read CSyMR's locator (Abstract; Sec 4 Table 1 p3-4; Fig 4 case study p4-5) in SCRATCH/txt/arxiv-2601.11556.txt; confirm 61.9 vs 57.9 vs 59.5 and the fabricated-pitch case; correct any locator detail and note the arXiv version read in `limitations`
- [X] T006 [US1] Merge CSyMR into reasons[0].links of docs/lab/paper/lit/C05.json keeping all candidate fields plus `revision: 3`, `merged_from: "scout-hci"`, `directness: "direct"` (skip if its work key or arXiv id is already present)
- [X] T007 [US1] Append screening rows to docs/lab/paper/lit/screening-C05.csv: CSyMR (full_text, include, verified; claim_reason C05-R1) and Ferdowsi et al. (full_text, exclude, "grounds a human's judgement, not the model's reasoning; screened under C05-R3"; claim_reason C05-R1)
- [X] T008 [US1] Append a `wording_log` entry to docs/lab/paper/lit/C05.json: "2026-12-03 RP-054: propose softening C05-R1 clause 'not yet for note inspection' to 'tested once for symbolic-score QA (CSyMR, pending re-review)'"; leave `revised_text` unchanged

## Phase 4: User Story 2 - Counterevidence recorded and answered (P1)

**Goal**: ToolBeHonest merged as contrary; note rewritten.
**Independent Test**: quickstart steps 3 and 5.

- [X] T009 [US2] Read ToolBeHonest's locator (Abstract; Sec 4 Table 2) in SCRATCH/txt/acl-2024.emnlp-main.637.txt and confirm the scores (Gemini-1.5-Pro 45.3, GPT-4o 37.0, open-weight 3.7-14.6)
- [X] T010 [US2] Merge ToolBeHonest into reasons[0].contrary of docs/lab/paper/lit/C05.json with all candidate fields, `revision: 3`, `merged_from: "scout-contra"`; append its screening row (include as contrary) to docs/lab/paper/lit/screening-C05.csv
- [X] T011 [US2] Rewrite reasons[0].argument_note in docs/lab/paper/lit/C05.json: at most 4 sentences; joint entailment from ReAct, CRITIC, Toolformer and CSyMR (pending re-review); concede ToolBeHonest and ReAct search errors and CSyMR's own weaker category; no link outside matrix rows 57-59 and the revision-3 entries

## Phase 5: User Story 3 - No-direct trail if no direct link survives (P2)

**Goal**: only if CSyMR fails verification.
**Independent Test**: quickstart step 6.

- [X] T012 [US3] If CSyMR was dropped: run >= 6 queries over OpenAlex and Crossref (symbolic music LLM tool use; music21 agent; score analysis tool grounding; music theory question answering tools; MIDI analysis function calling; music information retrieval LLM agent), log each in docs/lab/paper/lit/search-log-C05.jsonl and add `no_direct_search` to reasons[0] of docs/lab/paper/lit/C05.json; otherwise mark this task not needed — not needed: CSyMR verified and merged; CRITIC is direct under the C04-C06 label

## Phase 6: Polish

- [X] T013 Run quickstart.md checks 1-7 against docs/lab/paper/lit/C05.json, screening-C05.csv and search-log-C05.jsonl; record results in SCRATCH/verify-r1.md — PASS (checklist gate: evidence.md 18 open by lead design; proceeded)
- [X] T014 Report to the lead: links merged or dropped for C05-R1, the CRITIC label discrepancy, the wording_log proposal; status "implemented, awaiting re-review"

## Dependencies & Execution Order

- T001 blocks all; T002 [P] and T003/T004 can run together after T001.
- US1 (T005-T008) and US2 (T009-T010) are independent after Phase 2; T011 needs T006 and T010.
- US3 (T012) runs only if T005/T006 drop CSyMR.
- T013-T014 last. RP-055..RP-057 edit other reasons of the same file: run their merges sequentially, not concurrently.

## Parallel Example

```text
T002 pdftotext extraction  ||  T004 identity lookups
T005 (CSyMR locator)       ||  T009 (ToolBeHonest locator)
```

## Implementation Strategy

MVP = US1 (verified CSyMR merge). Then US2 (contrary + note). US3 only on CSyMR failure.

## Phase 7: Convergence

- [X] T015 Correct the CSyMR entry in reasons[0].links of docs/lab/paper/lit/C05.json from the raw (non-layout) Table 1 extraction: tool agent 66.67, vanilla ReAct 61.11, CoT-FS 61.90; better in Editing (73.08 vs 50.00), worse in Genre (35.71 vs 64.29), Structural-Textural (52.17 vs 56.52) and the Exam subset (53.66 vs 56.10 GPT-FS); accuracy not hallucination; verdict partial, not countable (review-round3-C05) per FR-002 (contradicts)
- [X] T016 Rewrite reasons[0].argument_note in docs/lab/paper/lit/C05.json with CSyMR as context only (corrected numbers, 126 items, one model, no test) and ToolBeHonest as tool-specific hallucinations on built-to-fail tasks per FR-006 (partial)
- [X] T017 Reword the ToolBeHonest entailment/bearing in reasons[0].contrary of docs/lab/paper/lit/C05.json: diagnostic scores on deliberately unsolvable or tool-missing tasks, no tool-free baseline; "the 2024 open-weight models scored far lower" (drop "smaller") per FR-002 (partial)
- [X] T018 Apply the reviewer's wording as the lead directs: reasons[0].revised_text ending "(shown for search, calculators and interpreters; for scores, only one small multiple-choice QA benchmark, where music21 operators raised accuracy without measuring hallucination)" and the reviewer's revised_claim tail in docs/lab/paper/lit/C05.json; log both and the rejected RP-054 proposal in wording_log per FR-011 (contradicts)
- [X] T019 Log at least one music tool-grounding query for C05-R1 (OpenAlex) in docs/lab/paper/lit/search-log-C05.jsonl tagged RP-054 per FR-007 (missing)
- [X] T020 Re-run the quickstart checks (verify.py C05-R1) and record in SCRATCH/verify-r1.md per SC-004 (partial)
