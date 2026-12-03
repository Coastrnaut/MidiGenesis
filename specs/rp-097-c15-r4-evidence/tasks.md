# Tasks: Evidence C15-R4 (RP-097)

**Input**: specs/rp-097-c15-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C15.json; RP-094..096 write the same files).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c15/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C15.json after "proceed" and save C15-R4's links, contrary list, argument_note and the C15 `gaps` field as a pre-merge snapshot in the scratch dir; confirm 3 counted / 1 direct against claim-evidence-matrix.csv

## Phase 3: User Story 1 - The scout candidates are verified and merged or dropped (P1)
Goal: Sci Rep 2025 merged into C15-R4.links (proposed direct); Ragert merged as indirect only if its own results bear, else dropped.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Resolve identity of doi:10.1038/s41598-025-16404-8 and doi:10.1371/journal.pone.0084085 via Crossref (plain User-Agent `MidiGenesis-research/0.1`) and OpenAlex by DOI (bearer header from openalex_key, never printed); compare with lit/candidates/scout-theory/C15-R4.json; registry values win; log each call to lit/search-log-C15.jsonl with notes starting "RP-097"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/scirep2025-harmonicity-voices.pdf (expect d64ea5042228a98f10a65485d3645e4249ac18129b91030915ae5c87357b56f1) and docs/pdf/ragert2014-plosone-streams.pdf (expect 9abea114b4a54f5b33737399b81b6fe1df7bdb38f15e762d93b17effd0126586)
- [X] T005 [P] [US1] Extract text to the scratch dir and read Sci Rep Abstract, Methods (N = 52), Results Exp. 2 and Discussion (pp. 8-10), noting where the edge-voice analysis is called exploratory; read Ragert Results (behavioural data, p. 5) and Discussion and decide whether its own findings bear on part relations as C15-R4 states (pitch separation, crossing, segregation)
- [X] T006 [US1] Duplicate check: work_key and DOI of each candidate against all C15-R4 links in lit/C15.json
- [X] T007 [US1] If the Sci Rep study passes T003-T006, append to C15-R4.links in lit/C15.json keeping every candidate field, setting "revision": 3, "merged_from": "scout-theory", "music_domain": true, "directness": "direct" (proposed, Fischer precedent; re-reviewer decides), limitations stating the exploratory edge-voice analysis and that pitch separation was not manipulated, and "verified" {identity, hash_match, locator_read, own_finding, date}
- [X] T008 [US1] Ragert: merge as indirect with an own-results locator only if T005 finds a bearing result; otherwise do not merge and record the reason "support rests on the introduction's literature summary; own results manipulate timing asynchrony, not pitch separation" for the T010 screening row (decision=exclude)

## Phase 4: User Story 2 - The argument note keeps the concession (P1)
Goal: C15-R4.argument_note, at most 4 sentences, entailment from DeepBach, Fischer, McAdams; collision concession kept.
Independent test: quickstart.md step 3.
- [X] T009 [US2] Re-check C15-R4.argument_note in lit/C15.json: keep entailment on the counted links and the concessions (no cited work shows range bounds reduce collisions in generated music; perceptual support orchestral and one lab until re-review); name the Sci Rep study only as "(pending re-review)" if within 4 sentences; leave `gaps` unchanged

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T010 [US3] Append one screening row per candidate to lit/screening-C15.csv (stage=full_text, decision include|exclude, reason, claim_reason=C15-R4)
- [X] T011 [US3] Confirm every T003 registry call has a search-log line tagged RP-097 in lit/search-log-C15.jsonl

## Phase 6: Polish
- [X] T012 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T013 Validate lit/C15.json parses and C15-R4 still has 3 counted links and 1 direct (unchanged); status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T005 (parallel) → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013.
US2 depends on US1's merge decisions; US3 records US1's calls.

## Parallel opportunities
- T003 [registry], T004 [hash], T005 [read] can run together.
- Across features: RP-094..RP-097 serialize their writes to the three lit files.

## Implementation strategy
MVP = US1 (merge decisions). Then US2 note, US3 logs, polish. Writes limited to lit/C15.json,
lit/search-log-C15.jsonl, lit/screening-C15.csv; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T014 Mark Bogaard et al. 2025 (doi:10.1038/s41598-025-16404-8) in C15-R4.links of lit/C15.json partial, not counted (directness kept direct): exploratory post hoc register-position (edge vs inner) effect; separation and crossing not manipulated; identical-note overlaps excluded and crossings in about 10% of passages; does not lift the one-lab concession, per FR-009/FR-011 and review-round3-C15 (partial)
- [X] T015 Rewrite C15-R4.argument_note replacing "pending re-review" with Bogaard partial (second lab, exploratory register-position effect only; separation and crossing not manipulated; not counted) per FR-006/FR-012 (partial)
- [X] T016 Add C15-R4.no_direct_search naming the collision-gap queries already in lit/search-log-C15.jsonl (Huron 2001 paywalled; voice-crossing/overlap metric search; "voice crossing frequency corpus Bach chorales register overlap"; Bach or Mock and voice-separation PDFs checked), add a wording_log entry and validate JSON per spec acceptance and review no_direct_search_review (missing)

## Phase 8: Convergence
- [X] T017 Narrow C15-R4.revised_text to the red team's wording ("partly predict perceived segregation alongside timbre and attention"; no evidence ranges reduce collisions or secure segregation under single-timbre playback) with a wording_log entry per RP-152 verdict narrow and overstated_links (contradicts)
- [X] T018 Verify and merge as C15-R4 contrary (merged_from "redteam-RP-152", revision 3, awaiting re-review): Disbergen et al. 2018 (doi:10.3389/fnins.2018.00121) and Jhang et al. 2025 (doi:10.1371/journal.pone.0323964) per RP-152 missed_contrary (missing)
- [X] T019 Add Fischer et al.'s headline (instrument timbre enhances segregation; pitch separation a small covariate) to its finding, and relabel DeepBach direct under the round-3 C15 rule (symbolic generation) with a directness_note awaiting re-review, per RP-152 cherry_picking and directness_disputes (partial)
- [X] T020 Add redteam_response for every R4 audit item (Huron 1989 unread lead, base rate mixed share, must_answer single-timbre MIDI), rewrite argument_note, add screening rows (missing)

## Phase 9: Convergence
- [X] T021 Replace C15-R4.revised_text with the reviewer's proposed_r4_revised_text (drops "and attention": no counted or contrary source supports it) and remove "attention" from the argument_note, with a wording_log entry, per review-round4-C15 claim_wording and argument_notes R4 (contradicts)
- [X] T022 Restate the Disbergen et al. 2018 contrary entry: Exp. 1 equated difficulty across attention conditions by design, so its null is uninformative about attention in either direction; Exp. 2 (N = 19) a main effect of timbre distance on triplet-detection d', driven by the smallest distance only, absent within each attention condition, scores correlated with task difficulty; bearing "a main effect of timbre distance on a detection task, driven by the smallest distance and absent within attention conditions"; review_status per review-round4 contrary_reviews (contradicts)
- [X] T023 Add to Jhang et al. limitations that the 2- and 4-band stripe tones are extreme spectral contrasts far from similar General MIDI timbres (shows timbre can override pitch proximity, not how much it does for GM parts); review_status per review-round4 (partial)
- [X] T024 Record DeepBach (arxiv:1612.01010) relabel to direct as accepted (review-round4-C15) with the caveat that range restriction is enforcement by construction, not a measurement, and no collision, crossing or overlap outcome is reported; enforceability rests on DeepBach alone (partial)
- [X] T025 Add Huron 1989 (doi:10.2307/40285438, Music Perception 6(4)) to C15-R4.no_direct_search as sought (Crossref: publisher PDF only, HTTP 403, no licence), no OA, unread, and log the lookup in search-log-C15.jsonl per review-round4 no_direct_search_review (missing)
- [X] T026 Update the C15-R4 redteam_response items that mention attention, add a round-4 item, update C15-R4.note, validate JSON and report 3 counted / 2 direct per FR-009 (missing)

## Phase 10: Convergence
- [X] T027 Give every C15-R4 redteam_response item an answer_type and refresh stale "awaiting re-review" actions, per review-round5-C15 answer_type_coverage (missing)
- [X] T028 Drop the stale "Awaiting re-review." from the DeepBach (arxiv:1612.01010) directness_note; add a round-5 redteam_response item, note and wording_log entry; validate JSON, per review-round5 redteam_response_review.other_items (partial)
