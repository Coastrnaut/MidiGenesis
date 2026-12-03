# Tasks: Evidence C18-R3 (RP-108)

**Input**: specs/rp-108-c18-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C18.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c18/r3/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C18.json and save a snapshot of reason C18-R3 (links: Neto et al. 2024, Bittner et al. 2017, Neto et al. 2025; contrary: Neto et al. 2025 x2, Kell and Tzanetakis 2013; argument_note) to sk-c18/r3/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: Schweiger et al. 2025 into C18-R3.links and Vall et al. 2019 once into C18-R3.contrary, or dropped with logged reasons.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via Crossref (User-Agent `MidiGenesis-research/0.1`) for 10.1140/epjds/s13688-025-00531-3 (Schweiger; Parada-Cabaleiro; Schedl; 2025; EPJ Data Science 14:24) and 10.1007/s13735-019-00169-8 (Vall; Quadrana; Schedl; Widmer; 2019; IJMIR 8(2):101-113); one line per call in lit/search-log-C18.jsonl with notes starting "RP-108"
- [X] T004 [P] [US1] Recompute sha256 and compare: docs/pdf/epjds2025-playlist-coherence.pdf = 2da0237a2bf4cb5bb8a19ff2dd2660ced598bdfb1524223127bc0fcc81723934; docs/pdf/ijmir-s13735-019-00169-8.pdf and docs/pdf/vall2019-ijmir-order.pdf = 5e8407ee27fb69c2156e77e72e270fe7946c93679e4f825ceee3d2a34f664325
- [X] T005 [US1] Extract text with pdftotext into sk-c18/r3/ and read the locators: Schweiger Abstract, Sec 4.3-4.5 (coherence definition, Eq. 9, shuffle baseline near zero; pp. 15-17) and Sec 5 results (length, popularity, edit effects); Vall Sec 6.3 and Figure 6 (pp. 108-111): shuffled vs original order at training and test time on AotM-2011 and 8tracks. Correct findings or bearings if needed (<= 2 sentences, quotes < 15 words)
- [X] T006 [US1] Duplicate check of both work_keys, DOIs and titles against all C18-R3 links and contrary items
- [X] T007 [US1] Merge verified Schweiger et al. into C18-R3.links keeping every scout-theory field, with "revision": 3, "merged_from": "scout-theory", "music_domain": true, "directness": "indirect", "verified" {identity, hash_match, locator_read, date}; no review verdict
- [X] T008 [US1] Merge verified Vall et al. once into C18-R3.contrary from lit/candidates/scout-contra/C18.json, keeping every field, with "revision": 3, "merged_from": "scout-contra", "also_offered_by": "scout-theory", "music_domain": true, "directness": "indirect", the page-level locator (Sec 6.3, Figure 6, pp. 108-111) if T005 confirms it, cache_file of the matching hash, and "verified"; never in links
- [X] T009 [US1] For any work failing T003-T006, do not merge; record the reason for T012

## Phase 4: User Story 2 - Argument note follows from counted and merged evidence (P2)
Goal: minimal edit to C18-R3.argument_note, at most 4 sentences, Vall et al. conceded.
Independent test: quickstart.md step 4.
- [X] T010 [US2] Revise C18-R3.argument_note in lit/C18.json per research.md D5: keep Neto 2024, Bittner and Neto 2025 as the basis; add Schweiger et al. (order statistic with shuffle baseline, user playlists); concede Vall et al. (order carried little next-song information), the arc-shape disagreement and the missing consecutive-track contrast effect; keep "user-chosen settings, not a validated template"
- [X] T011 [US2] Check the note names only C18-R3 links or contrary items and has <= 4 sentences

## Phase 5: Logging (P1, part of FR-005)
- [X] T012 [US1] Append one screening row per distinct work (2) to lit/screening-C18.csv: stage=full_text, decision include|exclude, reason (Vall: "include as contrary; offered by scout-theory and scout-contra"), claim_reason=C18-R3
- [X] T013 [US1] Confirm every T003 registry call has a line in lit/search-log-C18.jsonl tagged "RP-108"

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T015 Validate lit/C18.json parses; C18-R3 still has its 3 counted links and 1 direct; report "counted 3 + merged pending M", status "implemented, awaiting re-review", the Bittner directness mismatch (direct in lit/C18.json, indirect in the matrix) and the duplicate Neto et al. 2025 contrary entries for the lead (no relabel, no ledger edit)

## Dependencies
T001 → T002 → T003, T004 (parallel) → T005 → T006 → T007/T008/T009 → T010 → T011 → T012 → T013 → T014 → T015.
US2 depends on US1's merge decisions. Siblings RP-106, RP-107, RP-109 edit other reasons of lit/C18.json: write
sequentially, re-reading the file before each write.

## Parallel example
T003 (Crossref) and T004 (hashes) touch different resources and can run together.

## Implementation strategy
MVP = US1 (verified merges, contrary placed); then the note (US2); logging and polish close the feature.

## Phase 7: Lead decisions of 2026-12-03 (supersede the "report only" parts of T015)
- [X] T016 [US1] Set Bittner et al. 2017 (`ismir:2017-bittner`) in C18-R3.links to "directness": "indirect" with "lead_fix": "directness per round-2 review" and record a row in specs/rp-108-c18-r3-evidence/audit.md
- [X] T017 [US1] Collapse the two Neto et al. 2025 entries in C18-R3.contrary into one keeping all distinct locators, findings and bearings; keep the links entry only if it supports a different clause than the contrary entry (say so in both), otherwise move it to contrary; record in audit.md

## Phase 8: Convergence
- [X] T018 Apply lead decision (c) directness rule to C18-R3 in lit/C18.json: relabel Neto et al. 2024 indirect (audio features; R3 not an audio reason), add a no_direct_search string (6 logged queries over 2+ sources; OpenAlex 429 fallback to Crossref/DataCite) and state R3 = 0 direct in gaps; record the decision in audit.md per FR-002 and review relabel_reviews (missing in audit.md)
- [X] T019 Verify in docs/pdf/epjds2025-playlist-coherence.pdf and record that the Schweiger et al. finding has the Sec 6.1 main result (playlists above the shuffled level) and the empirical-shuffle-distribution caveat (median not zero for skewed features; supplement unread) per FR-004 and review links C18-R3 (missing in audit.md)
- [X] T020 Verify in docs/pdf/vall2019-ijmir-order.pdf and record that the Vall et al. contrary finding/bearing states the two readings, the Fig. 7d noisy-order limit, item identity vs position profiles, with the duplicate entailment field removed, per FR-004 and review contrary_reviews (missing in audit.md)
- [X] T021 Confirm C18-R3.revised_text equals the reviewer's proposed wording and the argument_note (<= 4 sentences) states Neto 2025's small effect (eta2 about .02), Schweiger's main result and caveat, and Vall's limit, with a wording_log entry, per FR-006/SC-004 and review argument_notes/reason_texts (missing in audit.md)

## Phase 9: Convergence
- [X] T022 Merge Zamani et al. 2019 (doi:10.48550/arxiv.1810.01520) and Kamehkhosh et al. 2019 (doi:10.1007/s11257-019-09237-4) into C18-R3.contrary after own verification (DataCite/Crossref identity, sha256, Sec 7 / Table 4 read), merged_from "redteam-RP-155", revision 3, awaiting re-review, source_url, cache_sha256; remove Kamehkhosh from the gaps "not used" list; screening and log rows, per RP-155 R3 missed_contrary (missing)
- [X] T023 Reword overstated entailments of Neto 2025 (effect .018), Neto 2024 (17% vs 9%) and Schweiger (defines a statistic), and reconcile the Vall reading (red team: RNN detected synthetic order; review: degraded on several noisy orders, Fig. 7d), per RP-155 R3 cherry_picking/overstated_links (contradicts)
- [X] T024 Narrow R3 per RP-155 verdict: revised_text from the red team's wording adapted, argument_note (state 0 direct and Zamani/Kamehkhosh), Tang and Chiu 2026 unread, wording_log (missing)
- [X] T025 Record C18-R3.redteam_response items for every RP-155 R3 audit item, verdict, must_answer (no evidence a listener notices: concede) and base_rate_comment (missing)

## Phase 10: Convergence
- [X] T026 Correct the Zamani et al. 2019 contrary (doi:10.48550/arxiv.1810.01520): add the published DOI 10.1145/3344257 (ACM TIST 10(5), keep work_key); bearing: R-precision is order-invariant, so the benchmark does not test order, and the authors explain the random-seed advantage by neighbouring tracks sharing genre, artist and album (local similarity), so it is at most a weak contrary; mark the Tintarev intro point second-hand; record the round-4 review; also remove the 'at scale' Zamani reading from C18-R3.revised_text and the redteam_response, per FR-004 and review-round4-C18 contrary_reviews C18-R3 Zamani (contradicts)
- [X] T027 Revise C18-R3.argument_note: replace the Zamani sentence with 'the largest playlist benchmark used an order-invariant metric, so its order-agnostic winners do not test order (Zamani et al.)', remove the seed point, drop 'pending re-review'; <= 4 sentences; wording_log, per FR-006 and review-round4-C18 argument_notes C18-R3 (contradicts)
- [X] T028 Fix the Kamehkhosh et al. 2019 contrary locator (no Sec 7: reordering remark in Sec 5 RQ4 p. 310 and Sec 6) and record its round-4 review (valid, mixed), per FR-004 and review-round4-C18 contrary_reviews C18-R3 Kamehkhosh (partial)
- [X] T029 Reword the Neto et al. 2024 link entailment from 'can be encoded as constraints' to 'can be measured against random orders' (keep every counting field), and correct no_direct_search 'about 95 records' to 99, per review-round4-C18 links C18-R3 and no_direct_search_review (partial)

## Phase 11: Convergence
- [X] T030 Reword the Zamani et al. contrary bearing, C18-R3.argument_note and the Zamani redteam_response item to 'none of its metrics scores the sequence order of the continued playlist' (R-precision is order-invariant; NDCG rewards the rank of relevant tracks, not their sequence); record the round-5 review, per FR-004/FR-006 and review-round5-C18 contrary_reviews Zamani (partial)
