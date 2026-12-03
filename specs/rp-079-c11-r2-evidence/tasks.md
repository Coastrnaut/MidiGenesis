# Tasks: Evidence C11-R2 (RP-079)

**Input**: specs/rp-079-c11-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" and after RP-078's writes to lit/C11.json.
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [ ] T001 Ensure the scratch dir sk-c11/ exists (shared with RP-078; files prefixed rp-079-)

## Phase 2: Foundational
- [ ] T002 Re-read lit/C11.json and save C11-R2's links, contrary keys and argument_note, and C11-R3's contrary keys, as sk-c11/rp-079-before.json

## Phase 3: User Story 1 - Candidates verified and merged or dropped (P1)
Goal: Verma (and ReasonIF if it qualifies) in C11-R2.links, ToolBeHonest in C11-R2.contrary, CoIn in C11-R3.contrary, or each dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [ ] T003 [P] [US1] Resolve identity of Verma (arxiv:2610.33949, OpenAlex W7223812092): title, single author, year, venue; log calls to lit/search-log-C11.jsonl with `"rp":"RP-079"`
- [ ] T004 [P] [US1] Resolve identity of ReasonIF via Crossref works/10.18653/v1/2026.findings-acl.1456 (User-Agent `MidiGenesis-research/0.1`) and the ACL Anthology page; log with RP-079
- [ ] T005 [P] [US1] Resolve identity of CoIn via Crossref for both `10.18653/v1/2026.findings-emnlp.363` and the recorded `10.18653/2026.findings-emnlp.363`, and OpenAlex W4415020634; record the DOI exactly as resolved, or keep `version: "preprint"`, cite arXiv 2505.13778 and move the unresolved DOI to `doi_unresolved`; log with RP-079
- [ ] T006 [P] [US1] Resolve identity of ToolBeHonest via Crossref works/10.18653/v1/2024.emnlp-main.637; fill `openalex` via OpenAlex (bearer header from openalex_key, never printed); log with RP-079
- [ ] T007 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2610.33949.pdf, docs/pdf/acl-2026.findings-acl.1456.pdf, docs/pdf/arxiv-2505.13778.pdf, docs/pdf/acl-2024.emnlp-main.637.pdf and compare with `cache_sha256` (a14799a5..., 176ef94d..., 52d96500..., 6fff4d5e...)
- [ ] T008 [US1] Extract the four PDFs' text to sk-c11/ and read the locators: Verma Sec 3.2 and Sec 4.1 Table 2; ReasonIF Abstract, Sec 4, Fig. 2 and word-limit rows (does it show per-model compliance differences?); CoIn Abstract, Sec 1, Sec 5; ToolBeHonest Sec 4 Table 2; correct findings that do not match (quotes < 15 words); record Verma's model versions as reported
- [ ] T009 [US1] Duplicate check of all four against every C11 reason's links and contrary lists in lit/C11.json
- [ ] T010 [US1] Assess directness under the C10-C12 definition: Verma expected "direct" (scout value kept if unchanged); ReasonIF "indirect"; changed values keep the scout's in `directness_scout`
- [ ] T011 [US1] Re-read lit/C11.json, then append passing Verma (and ReasonIF only if T008 shows per-model differences; narrow its `entailment` to "declared or instructed limits are not uniformly followed across models", original in `entailment_scout`) to C11-R2.links with every candidate field, "revision": 3, "merged_from": "scout-llm", "music_domain": false, "verified" {..., by: "RP-079"}
- [ ] T012 [US1] Append passing ToolBeHonest to C11-R2.contrary with "revision": 3, "merged_from": "scout-contra", "music_domain": false, "verified"
- [ ] T013 [US1] Append passing CoIn to C11-R3.contrary (not C11-R2) with every candidate field, "revision": 3, "merged_from": "scout-llm", "target_reason_original": "C11-R2", "music_domain": false, "verified", and a `bearing` written from its finding (client cannot verify provider-reported hidden reasoning tokens)
- [ ] T014 [US1] For any candidate failing T003-T009 (or ReasonIF failing the per-model condition): do not merge; record the reason for T017

## Phase 4: User Story 2 - Budget clause stated only as strongly as the evidence allows (P1)
Goal: C11-R2.argument_note, at most 4 sentences. Independent test: quickstart.md step 3.
- [ ] T015 [US2] Rewrite C11-R2.argument_note in lit/C11.json per research.md D4: JSONSchemaBench, Chen, Gao (counted) and merged Verma entail per-provider and pinned-version checks; budget controls stay "documented, not measured" (Tran and Kiela, partial); concede that checks prevent unsupported requests, not weak answers (ToolBeHonest), that validation retries absorbed most of Verma's failures, and that some detected deviations were small in task terms (Gao); set "argument_note_revision": 4
- [ ] T016 [US2] Count sentences (<= 4); confirm no budget statement cites ReasonIF, CoIn or any other non-measuring work; every named work is in C11-R2.links or C11-R2.contrary

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [ ] T017 [US3] Append one row per candidate to lit/screening-C11.csv (stage=full_text, decision include|exclude, reason starting "RP-079:", claim_reason = placement reason); CoIn's row also names "RP-080" and the reassignment
- [ ] T018 [US3] Confirm every T003-T006 registry call has a line in lit/search-log-C11.jsonl tagged RP-079

## Phase 6: Polish
- [ ] T019 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [ ] T020 Validate lit/C11.json parses; C11-R2 still has 3 counted links and 1 direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
RP-078 done → T001 → T002 → T003..T007 [P] → T008 → T009 → T010 → T011..T014 → T015 → T016 → T017 → T018 → T019 → T020.
RP-080 (T-tasks touching C11-R3's note) runs after T013.

## Parallel opportunities
- T003-T006 (registry) and T007 (hashes) touch different resources.

## Implementation strategy
MVP = US1 (merge decisions). Then US2 note, US3 logs, polish. Writes limited to lit/C11.json,
lit/search-log-C11.jsonl, lit/screening-C11.csv; no git writes; `.specify/feature.json` untouched.
