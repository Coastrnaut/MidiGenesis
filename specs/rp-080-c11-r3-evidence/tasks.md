# Tasks: Evidence C11-R3 (RP-080)

**Input**: specs/rp-080-c11-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/reason-check.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" and after RP-079 (which may place CoIn in C11-R3.contrary).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [ ] T001 Ensure the scratch dir sk-c11/ exists (files prefixed rp-080-)

## Phase 2: Foundational
- [ ] T002 Re-read lit/C11.json and save C11-R3's links, contrary keys and argument_note as sk-c11/rp-080-before.json; note whether RP-079 merged CoIn into C11-R3.contrary

## Phase 3: User Story 1 - The argument note claims no latency evidence (P1)
Goal: note states per-call cost records are needed, latency descriptive only, caveats conceded. Independent test: quickstart.md step 2.
- [ ] T003 [US1] Compare C11-R3.argument_note in lit/C11.json with the round-2 verdict in lit/review-round2-C10-C11-C12-C14.json (cost, not latency; "latency is recorded descriptively"); record pass or the failing phrase in sk-c11/rp-080-note-check.md
- [ ] T004 [US1] If CoIn is in C11-R3.contrary, add one clause conceding that provider-reported hidden reasoning tokens cannot be verified by the client (CoIn; Tran and Kiela), so cost records state their source; keep <= 4 sentences; set "argument_note_revision": 4. If CoIn is absent and T003 passed, leave the note unchanged
- [ ] T005 [US1] Count sentences (<= 4); confirm every named work is in C11-R3.links or C11-R3.contrary and no latency claim is attributed to FrugalGPT, Kapoor et al. or Hybrid LLM

## Phase 4: User Story 2 - Empty candidate set and labels confirmed (P2)
Goal: logged empty candidate set; labels match the matrix. Independent test: quickstart.md steps 1-4.
- [ ] T006 [P] [US2] List every lit/candidates/scout-*/ folder (8 folders) and confirm no file targets C11-R3; append a search-log line to lit/search-log-C11.jsonl `{"date","source":"local","query":"list candidates/scout-*/ for C11-R3","filters":"","returned":0,"examined":8,"notes":"...","rp":"RP-080"}`
- [ ] T007 [P] [US2] Compare each C11-R3 link's `directness` in lit/C11.json with its claim-evidence-matrix.csv label (FrugalGPT direct, Kapoor direct, Hybrid LLM indirect); if any differs, write the review label to `directness` and keep the worker value in `directness_worker`; log the check with RP-080
- [ ] T008 [P] [US2] Recompute sha256 of docs/pdf/arxiv-2305.05176.pdf, docs/pdf/arxiv-2407.01502.pdf, docs/pdf/arxiv-2404.14618.pdf and compare with `cache_sha256` (035ae8b9..., 1681013e..., c0ebc210...); a mismatch is logged and escalated to the lead, not silently fixed

## Phase 5: Polish
- [ ] T009 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [ ] T010 Validate lit/C11.json parses; C11-R3 has 3 counted links and 2 direct; record the latency gap for the lead; status "implemented, awaiting re-review" if anything changed, otherwise "verified, no change"

## Dependencies
RP-079 done → T001 → T002 → T003 → T004 → T005; T006-T008 [P] after T002; T009 → T010 last.

## Parallel opportunities
- T006 (folder listing), T007 (labels) and T008 (hashes) are independent reads.

## Implementation strategy
MVP = US1 (note correctness). Then US2 confirmations, then polish. Writes limited to lit/C11.json,
lit/search-log-C11.jsonl, lit/screening-C11.csv; no git writes; `.specify/feature.json` untouched.
