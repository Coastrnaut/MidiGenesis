# Tasks: Evidence C12-R3 (RP-084)

**Input**: Design documents from `specs/rp-084-c12-r3-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-083 has finished its edit of
`docs/lab/paper/evidence/literature/C12.json` (serial order R1 → R2 → R3 → R4).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-084-c12-r3-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch (backups only) in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c12/`;
audit trace in `specs/rp-084-c12-r3-evidence/verification.md`.

## Phase 1: Setup

- [X] T001 Back up the three C12 lit files to `sk-c12/backup-rp084/` and record their sha256
- [X] T002 Re-read the C12-R3 object in `docs/lab/paper/evidence/literature/C12.json` and list existing `work_key`s in `sk-c12/rp084-existing.txt`
- [X] T003 Create `specs/rp-084-c12-r3-evidence/verification.md` with the audit-trace table header

## Phase 2: Foundational

- [X] T004 Load the 6 candidates from `docs/lab/paper/evidence/literature/candidates/scout-sys/C12-R3.json`; skip duplicates and log skips in `lit/screening-C12.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: 6 of 6 candidates merged or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T005 [P] [US1] Verify identity of arxiv:2609.29095, arxiv:2610.15884, arxiv:2608.02645 and arxiv:2504.08865 via OpenAlex (bearer header, never printed); record in `verification.md`; log queries with notes `RP-084 verify`
- [X] T006 [P] [US1] Verify doi:10.1145/3676151.3719372 via Crossref and OpenAlex (twin arXiv 2501.12469) and the OSDI 2022 paper via an OpenAlex title search plus the USENIX open-access proceedings page; record in `verification.md`
- [X] T007 [US1] Recompute sha256 of each file in `docs/pdf/` against `cache_sha256` (planning pre-check: 6/6 match); re-fetch once if needed; record in `verification.md`
- [X] T008 [US1] Read each locator yourself; confirm or correct each finding; for Exactly-Once and Verified Tool Calls also extract the idempotency-key / verify-before-retry result for the contrary entry; record corrections in `verification.md`
- [X] T009 [US1] Decide per candidate per research D2-D4: direct only for duplicate/resend behaviour with an LLM in the loop; ICPE outage study `indirect` (scout label in `scout_directness`) or screened out if it fails the why test; incident study's back-off finding to `contrary` only; record in `verification.md`
- [X] T010 [US1] Merge supporting candidates into C12-R3 `links` in `docs/lab/paper/evidence/literature/C12.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-sys"`, `"music_domain": false`, verified `directness`, `verification`, `"review_status": "awaiting re-review"`
- [X] T011 [US1] Add contrary entries (idempotency keys, verify-before-retry, back-off retry) to C12-R3 `contrary` in `docs/lab/paper/evidence/literature/C12.json` with `bearing`, `revision` 3, `merged_from`, `music_domain`, `review_status`
- [X] T012 [US1] Append one row per decision to `docs/lab/paper/evidence/literature/screening-C12.csv` with `claim_reason` C12-R3

## Phase 4: User Story 2 - Argument note answers idempotent retry (P1)

**Goal**: note entails record-before-dispatch and no automatic resend, and answers the idempotent-retry alternative.
**Independent test**: quickstart step 4.

- [X] T013 [US2] Rewrite C12-R3 `argument_note` in `docs/lab/paper/evidence/literature/C12.json` in at most 4 sentences per research D6; increment `argument_note_revision`

## Phase 5: User Story 3 - Directness stated (P2)

**Goal**: a verified direct link (pending re-review) or a `no_direct_search` string.
**Independent test**: quickstart steps 1 and 5.

- [X] T014 [US3] If no candidate verified as direct, run >= 6 queries over OpenAlex and Crossref per research D5, log with notes `RP-084 no-direct`, and add a one-line `no_direct_search` to C12-R3 in `docs/lab/paper/evidence/literature/C12.json`; otherwise record "direct pending re-review" and counted 4 (0 direct) + merged N in `verification.md`

## Phase 6: Polish

- [X] T015 Validate `docs/lab/paper/evidence/literature/C12.json` parses and run all quickstart checks in `specs/rp-084-c12-r3-evidence/quickstart.md`; hand the file to RP-085
- [X] T016 Record status "implemented, awaiting re-review" in `verification.md`; leave `checklists/evidence.md` open for the reviewer

## Dependencies

- RP-083 done → Phase 1 → Phase 2 → US1 → US2 → US3 → Polish. T005 and T006 in parallel; T010, T011, T013, T014 edit the same file: sequential.

## Parallel example

- T005 (OpenAlex) and T006 (Crossref, USENIX page) together.

## Implementation strategy

MVP = US1. Then the note, then the directness statement. Stop and report on any identity or locator failure.

## Phase 7: Convergence

- [X] T017 Lead aligns the `directness` of counted link arxiv:2611.23307 in `docs/lab/paper/evidence/literature/C12.json` with the round-2 review label (`indirect`) per FR-007 (contradicts)
- [X] T018 Independent re-review of the 4 merged links and 3 merged contrary entries of C12-R3; count those that pass per FR-001 / FR-010 (partial)
- [X] T019 Reviewer confirms the ICPE exclusion (scout label direct) and weighs Exactly-Once as non-independent of Li 2026 (same single author) per FR-007 (partial)

## Phase 8: Convergence

- [X] T020 Set counted link arxiv:2611.23307 (Li 2026) `directness` to `indirect` with a `lead_fix` (no LLM in the loop; review-round3-C12) per FR-007 / T017 (contradicts)
- [X] T021 Rewrite C12-R3 `argument_note` per review-round3-C12: 56% in flight and 74% redelivery stated separately; Verified Tool Calls baseline instructed to retry (one model, two templates); Huang dropped; LLM-agent evidence from two independent groups (never "several studies"); concession = Exactly-Once keys at the callee (28% to 4%, 99%) and no client policy is exactly-once without a key; tool side effects vs double billing; no "pending re-review" per FR-006 (contradicts)
- [X] T022 Correct the Verified Tool Calls contrary bearing: verify-only (no resend) matched or beat verify-before-retry (about 80% vs 72% success, 20% vs 28% duplicates), which favours no automatic resend per FR-006 (contradicts)
- [X] T023 Set `review_status`: Exactly-Once and Verified Tool Calls counted; RetryBench and Metastable Failures partial, not counted; contrary entries reviewed; record that Exactly-Once and Li 2026 weigh as one source per FR-010 / T018 / T019 (partial)
- [X] T024 Field fixes: RetryBench finding limited to one model (GPT-5.6 Luna) for the 10/40 vs 39/40 swing; Verified Tool Calls limitation names Gemini Flash-Lite and the retry instruction; Exactly-Once contrary adds "waiting works only with a short known in-flight bound"; arxiv:2504.08865 `openalex` W6910750859 per FR-002 (partial)
- [X] T025 Append screening rows for unread leads Sun (2026) and IdempotencyBench (Gopnal Swamy 2026), cited in Exactly-Once Sec 2, with claim_reason C12-R3 per FR-005 (missing)
- [X] T026 Append a round-3 section to `specs/rp-084-c12-r3-evidence/verification.md` (counted 6, 2 direct from 2 groups) and correct the 2504.08865 OpenAlex row per plan: audit trace (partial)

## Phase 9: Convergence

- [X] T027 Reconsider the RP-084 exclusion of Chu et al. ICPE 2025 (doi:10.1145/3676151.3719372): the exclusion was on the why test for the premise; admit it as a C12-R3 `contrary` entry for the cost side of no-resend (Obs. #5-#6: Anthropic API median MTTR 0.77 h, MTBF 2.09 days), `merged_from` "redteam-RP-149", `revision` 3, "awaiting re-review", with a new screening decision row per FR-002 / FR-003 / redteam-C12 R3 missed_contrary (contradicts)
- [X] T028 Merge Resilient Microservices (arxiv:2512.16959, "High duplication risk" row: idempotency keys, outbox, DLQ rather than suppressing retries) as a C12-R3 `contrary` entry after own identity, sha256 and locator check per FR-002 / FR-003 / redteam-C12 R3 evidence (missing)
- [X] T029 Mark "for LLM API calls a duplicate double-bills" in the `argument_note` as design rationale (the claim), not evidence, and state that the LLM-agent evidence is duplicated tool side effects, not duplicated billing, with Exactly-Once and Li 2026 by the same sole author per FR-006 / redteam-C12 R3 cherry_picking (contradicts)
- [X] T030 Narrow C12-R3 `revised_text` to the red team's proposed wording (true by construction; trades completion for spend safety; post-execution failure rate unmeasured) with a `wording_log` entry per FR-006 / redteam-C12 R3 overstated_links and verdict "narrow" (contradicts)
- [X] T031 Add `directness_note` to Exactly-Once and Verified Tool Calls (link and contrary): direct for LLM agents, indirect for LLM API billing (tool write, not model call) per FR-007 / redteam-C12 R3 directness_disputes (partial)
- [X] T032 Answer must_answer from code facts: uncertain tasks are shown "uncertain (a request may have been sent)" and never resent automatically (`ai_activity.cpp`); a user retry needs an explicit acknowledgement that it may charge again (`queue_controls_panel.cpp`); automatic retry exists only for rate-limit refusals, bounded 0-5 (`resilience.cpp`, `budget.cpp`); the incomplete fraction is unmeasured; record in `argument_note` and `gaps` per FR-006 / redteam-C12 R3 must_answer (missing)
- [X] T033 Accept the base-rate comment (17 opposes vs 9 supports; idempotent retry dominant at home) in `redteam_response`; log RP-149 identity/full-text checks in `search-log-C12.jsonl` per FR-005 / redteam-C12 R3 base_rate_comment (partial)
- [X] T034 Add a `redteam_response` list to C12-R3 covering every audit item, verdict and must_answer; rewrite `argument_note` (<= 4 sentences, revision 6) per FR-006 / reconcile brief (missing)
- [X] T035 Append a red-team RP-149 section to `specs/rp-084-c12-r3-evidence/verification.md` per plan: audit trace (missing)

## Phase 10: Convergence

- [X] T036 Chu et al. ICPE (doi:10.1145/3676151.3719372): remove the "inconsistent" remark (the 4-40 day range is the per-service mean MTBF, Table 6: 4.01-39.93 days; Anthropic API mean 5.22 days, MTTR mean 2.81 h); label "a delayed resend would usually succeed" as our inference; say "median" for the two-day interval; note data window to 2024-08 per review-round4-C12 contrary_reviews (contradicts)
- [X] T037 Resilient Microservices (arxiv:2512.16959): locator Sec V "Constraint-Aware Pattern Selection (Condensed)"; finding quotes the paper's own lines (high duplication risk: idempotency keys, outbox, DLQ, avoid non-idempotent retries; unreliable external provider: jittered retries, caching, DLQ); drop the red team's "rather than suppressing retries"; bearing mixed ("avoid non-idempotent retries" partly supports R3) per review-round4-C12 (contradicts)
- [X] T038 Scope the code statement in the C12-R3 `argument_note` and `redteam_response`: automatic retry only for rate-limit refusals holds for billed remote calls; the local "Plan with local LLM and compose" path (mainwindow.cpp:1412 planWithFallback -> ai.cpp requestPlan) resends after any provider error on loopback (no spend); cite the "uncertain (a request may have been sent)" text at queue_controls_panel.cpp:26 per review-round4-C12 argument_notes (contradicts)
- [X] T039 Update the C12-R3 `argument_note` (revision 7): Chu "median", inference label, Resilient Microservices mixed, no "awaiting re-review" markers per FR-006 (partial)
- [X] T040 Set round-4 `review_status` on the two R3 red-team contrary entries; add `answer_type` to every C12-R3 `redteam_response` item and correct the Chu and Resilient Microservices answers per reconcile brief answer codes (missing)
- [X] T041 Add a one-line `no_direct_search` field to C12-R3 (direct for agent tool writes; none for LLM API billing) per review-round4-C12 no_direct_search_review / FR-008 (missing)
- [X] T042 Append a round-4 section to `specs/rp-084-c12-r3-evidence/verification.md` (counted 6, 2 direct) per plan: audit trace (missing)

## Phase 11: Convergence

- [X] T043 Rewrite the C12-R3 `argument_note` code sentence (revision 8) with the reviewer's r3_argument_note_fix: billed remote calls resend after a provider failure only for rate-limit refusals (at most 5), and a received but invalid structured reply may be re-asked with a repair hint (bounded); the local path resends once after any provider error or invalid plan, loopback only; verify src/ai/structured.cpp:334-396 and src/ai/ai.cpp requestPlan read-only per review-round5-C12 argument_notes (contradicts)
- [X] T044 Apply the same scope to redteam_response item 7 (structured repair re-ask after a received invalid reply is a known outcome, not an uncertain one) per review-round5-C12 redteam_response_review C12-R3 (contradicts)
- [X] T045 Set `verdict_proposed` to "partial" on links arxiv:2610.15884 (RetryBench) and the Metastable Failures OSDI'22 link; relabel contrary cross-listings arxiv:2609.29095 and arxiv:2608.02645 `verdict_proposed` "contrary (concession)" per review-round5-C12 verdict_proposed_audit (contradicts)
- [X] T046 Update the stale "awaiting re-review" action string on C12-R3 item 0 and name search-log-redteam-C12.jsonl in `no_direct_search` per review-round5-C12 (partial)
- [X] T047 Append a round-5 section to `specs/rp-084-c12-r3-evidence/verification.md` (counted 6, direct 2) and a search-log line for the code read per plan: audit trace (missing)

## Phase 12: Convergence

- [X] T048 C12-R3 `argument_note` (revision 9): shipped automatic resend after a provider failure "follows only known refusals": rate-limit refusals (at most 5) and, with a key file, a rejected key (401/403) resent once to each remaining account with a notice (src/ai/keyfile.cpp:373-392); "retryable" 500/502/503; include/midigenesis/workspace/retry_policy.h:45; never resends after timeout, 504 or network error; verbatim per review-round6-C12 W2 / code_alignment (contradicts)
- [X] T049 C12-R3 redteam_response[7] response: key-file failover clause and mainwindow.cpp:1410 (not :1412) verbatim per review-round6-C12 W2b (contradicts)
- [X] T050 C12 `gaps` code-alignment sentence: "retryable HTTP 500/502/503" and the include/ path verbatim per review-round6-C12 W2c (partial)
- [X] T051 Add `openalex` W4410049399 to contrary doi:10.1145/3676151.3719372 (Chu et al.) after own OpenAlex check (bearer header) per review-round6-C12 W5 (partial)
- [X] T052 Verify each code fact read-only at origin/main ef73eb90, log wording_log entries with previous wording, append search-log lines and a round-6 section to `specs/rp-084-c12-r3-evidence/verification.md` (counts 6/2 unchanged) per plan: audit trace (missing)
