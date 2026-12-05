# Trace: node C18 (RP-135)

Node: `docs/lab/paper/argument-nodes/C18.md`. Fields: 6 of 6 (plus the Check line). Length: 256 words in the six
fields (heading and Check line excluded). Sources: counted rows of `claim-evidence-matrix.csv` (`counted = True`, rows
242-254), `counterarguments.md` § C18, `experiments.md` (§1 blocked arms; X6 table), `preregistration.json`, and the
revised claims in `lit/C01.json`, `lit/C13.json`, `lit/C14.json`, `lit/C15.json`, `lit/C19.json`. Links merged in
RP-106..RP-109 await re-review and are not cited as support.

## Sentence trace

| Field | Statement | Source |
|---|---|---|
| Claim | Plan can encode and check palette, motif reuse, user-chosen order profiles, duplication thresholds | `lit/C18.json` revised_claim (distilled, no new content) |
| Claim | Counterparts are measurable in real collections; perceived coherence not claimed | `lit/C18.json` revised_claim ("measurable properties of real collections, not that satisfying them yields perceived album coherence") |
| Warrant R1 | Within-album timbral consistency measurable in real audio | Matrix 244 Mandel2005songlevel, 245 Nasrullah2019music (direct); 243 Flexer2007a, 242 Kell2013empirical (indirect) |
| Warrant R2 | Transformed motif recurrence across pieces detectable with error | Matrix 248 Janssen2015a (direct); 246 Meredith2023understanding, 247 Krause2021towards (indirect) |
| Warrant R3 | Position and transition regularities checkable against random order | Matrix 249 Neto2023the (direct); 251 Neto2025an, 250 Bittner2017automatic (indirect) |
| Warrant R4 | Similarity screening detects copying with measured floors | Matrix 252 Yin2022measuring, 253 Ji2025ssimuse, 254 BatlleRoca2024towards (direct) |
| Warrant | Each constraint type has a measured counterpart a plan can name and a checker can test | Inference from R1-R4 (the "because" step); C18-R1..R4 argument notes |
| Qualifiers | Palette evidence audio, partly production imprint; MIDI analogue untested | C18-R1 argument_note; counterarguments.md C18 reviewer note; contrary Kim et al. 2006 |
| Qualifiers | Motif evidence folk song and opera | C18-R2 argument_note; `lit/C18.json` gaps |
| Qualifiers | Order evidence audio and playlists, arcs disagree, arcs are user settings | C18-R3 argument_note; contrary Neto et al. 2025 Sec 4.3 |
| Qualifiers | Duplication evidence corpus-to-output | C18-R4 argument_note; round-2 review reasons C18-R4 comment |
| Counterargument | Coherence may come from production and performer identity MIDI cannot capture; order effects small | counterarguments.md § C18 "Strongest counterargument" (= `lit/C18.json` counterargument) |
| Counterargument | Kim et al. | counterarguments.md C18-R1 contrary (production and mastering hypothesis) |
| Counterargument | Neto et al. 2025: consecutive contrast like random | counterarguments.md C18-R3 contrary (Sec 3.2, Fig. 6) |
| Counterargument | Kell and Tzanetakis: no key-order effect | counterarguments.md C18-R3 contrary (Sec 5.1-5.2, Table 4) |
| Counterargument | Pending re-review: Vall et al. | `lit/C18.json` C18-R3 contrary, merged in RP-108 (`merged_from: scout-contra`); named once because it strengthens the concession; not cited as support |
| Response | Conceded; claim is encoding and checking, not perceived coherence | `lit/C18.json` revised_claim; lead decision 2026-12-03 ("encode and check") |
| Experiments | No X1-X7 run has an album plan; RQ18 blocked | experiments.md §1 "Blocked arms"; preregistration.json ("no album layer in product") |
| Experiments | RQ19 blocked | experiments.md §1 "Blocked arms" (deferred RQ19); preregistration.json (originality screening error rates) |
| Experiments | X6 melody.motif_recurrence invariant to tempo, velocity, transposition; lower after shuffle in 24/24 | experiments.md X6 table row `melody.motif_recurrence` (yes/yes/yes; 24/24; r -1.00; Holm p < 0.001) |
| Experiments | Within pieces only | experiments.md X6 material: 24 prose-arm pieces, within-track shuffle |
| Edges | depends on C01 | `lit/C01.json` revised claim (a): typed plan gives checkable attribute targets; argument-map.md P1 → P2 (C01 enables C18) |
| Edges | depends on C15 | `lit/C15.json`: motif/theme plans make theme recurrence controllable and checkable (supplies R2's check) |
| Edges | depends on C19 | `lit/C19.json`: similarity screening supports auditable overlap-risk assessment, not proof (supplies R4's check, with its limit) |
| Edges | qualified by C13 | `lit/C13.json`: symbolic metrics are diagnostics against a matched reference, not quality measures |

## Edges dropped

| Candidate edge | Decision | Reason |
|---|---|---|
| C14 (consistency vs diversity as a trade-off) | Dropped | `lit/C14.json` concerns Pareto retention among candidate scores for one brief, and its X7 found the objectives nearly uncorrelated; it says nothing about cross-track consistency against diversity, so the edge would not hold against its text |

## Checks

- Circular support: none (C18 depends on C01, C15 and C19 and is qualified by C13; none of those depends on C18).
- Untraced statements: 0.
- Music-quality or perceived-coherence claims: none.
- Reviewer checklist `checklists/argumentation.md`: left open for the independent reviewer (noted, proceeded).

## Round-3 re-review revision (2026-12-03, review-round3-C18.json, lead decision e)

Node rewritten to 274 words including the heading and the Check line (whitespace tokens). Supersedes the edge table above:

| Edge | Relation | Reciprocation in the other node (read, not edited) |
|---|---|---|
| C01 | depends on (proposed) | C01.md: "enables ... C18 (proposed: plan layer)" |
| C03 | supported by | C03.md: "supports C15, C16, C18" |
| C17 | supported by | C17.md: "supports C18" |
| C15 | related to (proposed) | C15.md lists no C18 edge; C16.md calls C15 and C18 siblings; motif-recurrence checks (X6) bear on R2 |
| C19 | related to (proposed) | C19.md: "related to C18 (proposed: C18-R4 screens within albums)" |
| C16 | sibling | C16.md: "C15, C18 siblings" |
| C13 | qualified by (proposed) | not reciprocated in C13.md; cross-track metrics are diagnostics |

"depends on C15" and "depends on C19" were dropped (not reciprocated; C19 calls the relation "related"). Circular support: none (C18 supports no claim; C17 is supported by C15, which C18 only relates to).

Sentence changes: warrant R3 no longer cites Neto 2025 for transitions (positions only; transitions from Bittner and Schweiger); Flexer 2007 and Flexer and Schnitzer 2009 named separately; Savage, Choi and Sturm added as counted; Baker and Mullensiefen not cited (partial). Qualifiers: album plan an unimplemented design (preregistration.json RQ18); duplication "corpus-to-output or within one dataset"; R3 0 direct; no album-level motif study. Counterargument: stale "pending re-review: Vall" removed; second strongest added (joint satisfiability untested). Experiments: RQ18 blocked, RQ19 deferred. Claim: "similarity-based duplication thresholds"; diversity dropped and why. Red team RP-155 marked pending.

## Red team RP-155 revision (2026-12-03, redteam-C18.json; T022-T026)

Node rewritten to 275 words including the heading and the Check line (whitespace tokens). The edges, experiments and Check line did not change.

| Node sentence | Source |
|---|---|
| Claim: an unimplemented MidiGenesis design could state and check the constraints with reported error | lit/C18.json revised_claim (red team proposed wording adapted, CL-03); preregistration.json RQ18 (no album layer) |
| Claim: only counterparts are measurable; perceived coherence, heard links and diversity are not claimed | revised_claim; CL-01, CL-02 |
| Warrant R1: spectral similarity in audio, largely production | C18-R1 revised_text (conceded) and counted links Mandel, Nasrullah, Flexer and Schnitzer 2009, Flexer 2007 |
| Warrant R2: detected near annotator level only inside known tune families | C18-R2 revised_text (Janssen F1 0.73 vs 0.75-0.78; kappa 0.51); counted links Janssen, Savage (re-review pending), Meredith, Krause |
| Warrant R3: small regularities against shuffles; effect about .02 | C18-R3 revised_text (Neto 2025 .018); counted links Neto 2024, Neto 2025, Bittner, Schweiger |
| Warrant R4: near-verbatim copies, method-dependent recall | C18-R4 revised_text (Choi recall 0.34-0.41); counted links Yin, Choi, Sturm, Batlle-Roca |
| Qualifier: R1 conceded, 0 direct for a MIDI plan | C18-R1 status and redteam_response (red team R1 verdict concede) |
| Qualifier: R3 0 direct; no study tests motif reuse across album tracks | gaps (round 3) |
| Qualifier: screens agree poorly with listeners (pending re-review) | C18-R4 contrary Flexer 2014 (r 0.37-0.43) and Daikoku 2020 (r < 0.2), merged_from redteam-RP-155 |
| Counterargument and response | counterargument field (red team strongest_counterargument); CL-02 conceded |

Untraced statements: 0. Perceived-coherence or quality claims: none. The red team's "RQ19 blocked" is kept as "RQ19 deferred" per preregistration.json (CL-03). Write scope: this task also edited lit/C18.json (claim-level redteam_response, revised_claim, counterargument, wording_log) under the lead's reconcile brief, which overrides FR-008 for these fields. The checklist `checklists/argumentation.md` is still open for the reviewer.

Counting-field check (T026): C18.json parses; 19 links, all `access == "full_text"` with a sha256. Three revision-3 links had only `cache_source_url` (Mandel 2005, Nasrullah IJCNN 2019, Batlle-Roca arxiv:2407.14364), so `source_url` was set to that same URL. Ten links below revision 3 have no `source_url`; integrate.py accepts them, and they are reported to the lead: ismir:2013-210, ismir:2007-341, doi:10.1007/978-3-031-34732-0_24, doi:10.5334/tismir.116, ismir:2015-janssen, doi:10.1080/09298215.2024.2423610, ismir:2017-bittner, doi:10.1371/journal.pone.0316963, doi:10.1007/s42979-022-01220-y, arxiv:2509.13658. All nine redteam-RP-155 merges have `source_url` and `cache_sha256`.

## Round 4 revision (review-round4-C18, 2026-12-03)

| Node sentence (changed) | Source |
|---|---|
| Warrant R1: within-album spectral similarity exceeds a same-artist baseline in audio | C18-R1 revised_text (round 4); links Mandel, Nasrullah, Flexer and Schnitzer 2009, Flexer 2007 (counted) |
| Warrant R2: "(Janssen; Savage; weaker: Meredith; Krause on opera audio)" | review-round4 node_review; C18-R2 links (Janssen, Savage direct; Meredith, Krause indirect) |
| Warrant R3: Neto 2024/2025 and Schweiger against shuffles; Bittner a checkable transition objective | review-round4 node_review; C18-R3 links |
| Warrant R4: Yin, Choi, Batlle-Roca catch near-verbatim copies (Sturm moved to Qualifiers) | C18-R4 links; review-round4 links Sturm note |
| Qualifier: R1 motivates, does not support, a palette constraint; no symbolic counterpart found | C18-R1 argument_note and no_direct_search (round 4 search, 11 queries) |
| Qualifier: transformed copies largely evaded expert screening (Sturm) | C18-R4 Sturm entailment (3745 by no judge, Sec 4.1; 98 only after rating, Table 2 caption) |
| Qualifier: Daikoku 2020, cross-cultural traditional songs | C18-R4 contrary doi:10.31234/osf.io/76fmq (reviewed round 4) |
| Edges: C15 and C13 dropped | review-round4 node_review: not reciprocated in C15.md or C13.md (other nodes not edited) |

Word count after revision: 274 (wc -w, heading included). Counted links (integrate.py logic run on a scratch copy): R1 5/3, R2 4/2, R3 4/0, R4 5/4.
Counting-field check: all 9 revision-3 links have source_url, access full_text and cache_sha256. 10 older links (revision < 3) have `url`, access full_text and cache_sha256 but no `source_url`; integrate.py counts them (provenance rule applies to revision >= 3 only). Reported to the lead, not changed.

## Round 5 revision (review-round5-C18, 2026-12-03)

| Node sentence (changed) | Source |
|---|---|
| Warrant R1 without Flexer 2007 | review-round5 links ismir:2007-341 partial (artist effect only, no album analysis) |
| Warrant R4 names SSIMuse | counted direct link arxiv:2509.13658 |
| Qualifier: R1 shows checkability against a baseline, not a palette effect | C18-R1 revised_text and argument_note (per-song album precision 13.86% vs artist 8.14%, Flexer and Schnitzer) |
| Qualifier: transformed copies caught only inconsistently, even by experts (Sturm) | Sturm Table 2 (pdftotext -raw, re-read): 3745 flagged by judge A; 4589 A, D; 6951 A, B, C; 98 only in stage 3; Sec 4.1 prose conflicts (recorded as source_inconsistency) |
| Counterargument cites "(RP-155)" | shortened from "(red team RP-155)" for the word limit |

Word count: 275 (wc -w, heading included). Counted links (integrate.py on a scratch copy): R1 4/3, R2 4/2, R3 4/0, R4 5/4. Counting-field check unchanged: all revision-3 links complete; the same 10 older links (revision < 3) lack source_url but carry url, full_text and sha256 and are counted.

## Code alignment (2026-12-03, paper-code-mismatches)

| Field | Statement | Source |
|---|---|---|
| Claim | 'an unimplemented MidiGenesis design' removed | lit/C18.json revised_claim (code alignment 2026-12-03) |
| Qualifiers | album layer merged, not gated; measures motif recurrence, checks one fixed arc only | lit/C18.json revised_claim and gaps (src/composer/album.cpp:254, :266-284; src/composer/album_metrics.cpp; src/cli_ws/ws_cli.cpp:994-1001) |
| Response | C18 untested, not a supported capability | lit/C18.json counterargument |
| Experiments | RQ18 runnable offline, not run | lit/C18.json revised_claim and gaps; manuscript.md Table 7 |

## Round 6 revision (review-round6-C18, 2026-12-03)

Node replaced by review-round6-C18 node_review.proposed_node_275_words. Code facts re-read at origin/main ef73eb90.

| Field | Statement | Source |
|---|---|---|
| Qualifiers | album-layer sentence '(merged, not gated) ... one fixed arc only' removed; 'found' and 'traditional songs' dropped for length | review-round6-C18 issues 1-3 |
| Response | C18 untested; the unevaluated album layer checks motif recurrence, one arc, tempo and keys, not palette or near-duplicates | lit/C18.json revised_claim and gaps; album.cpp:167, 597-697 (six order rules), 666-675 tempo_in_band, 677-690 key_in_set, 266-284 palette/signature form-only; diversity.h:70-88 (MG-270 not wired to albums); .autonomy/ledger.json MG-629/630 pass |
| Experiments | RQ18 offline arms runnable, not run; '(within pieces)' dropped | handoff.md:57-58; experiments.md:110 (X6 24/24) |

Word count: 275 (wc -w, heading included). Counted links (integrate.py load_reviews/countable in memory, this round's review included): R1 4/3, R2 4/2, R3 4/0, R4 5/4. Counting-field check unchanged: all revision-3 links complete; the same 10 older links (revision < 3) lack source_url but carry access full_text and sha256. quality_gate scan: 0 wording hits.

## Design-file refresh (2026-12-03)

data-model.md refreshed to match delivery: 250 target / 275 hard limit by `wc -w` of the whole node block, and
the current edge list (depends on C01 proposed; supported by C03, C17; related to C19 proposed; C16 sibling).

## Joining clause (RP-002 FR-002, checklist review 2026-12-03)

| Field | Statement | Source |
|---|---|---|
| Warrant | Jointly, R1-R3 give measurable counterparts for palette, motifs and order, and R4 a near-duplicate bound, so each could be checked | `lit/C18.json` revised_claim ("could state ... and check each"; "Only counterparts are measurable in real collections"); C18-R1..R3 revised_text (album spectral similarity, tune-family recurrence, order regularities against shuffles), C18-R4 revised_text ("bounds near-verbatim duplication only") |

Six fields 254 -> 274 words (whitespace tokens of the six bulleted fields with bold labels; heading and Check excluded).

## Edge row refresh (convergence T050, 2026-12-03)

Supersedes the C19 rows above (row "C19 | related to (proposed)" in the edge table and the data-model refresh note).

| Edge | Relation (node Edges) | Source |
|---|---|---|
| C19 | relates to (reciprocated; non-inferential, RP-002 edge clarification) | C18.md Edges "relates to C19"; C19.md Edges "related to C13, C18 and C20 (C18, C20 reciprocated)" |
| C16 | sibling (node wording, unchanged) | C16.md Edges now "relates to ... C18 (tempo)" (RP-133 T052); "sibling" is not an RP-002 label, so relabelling C18 to "relates to C16" is open for the C18 owner |

## Edge relabel C16 (T052, convergence T055, 2026-12-03)

Supersedes the C16 row above ("sibling (node wording, unchanged)").

| Edge | Relation (node Edges) | Source |
|---|---|---|
| C16 | relates to (tempo; reciprocated; non-inferential, RP-002 edge clarification) | C18.md Edges "relates to C19, C16 (tempo)"; C16.md Edges "relates to C17 (energy), C18 (tempo)"; argument-map.md non-inferential row "C16 - C18" in the relates-to form |

Word-neutral: six fields 273 by the RP-002 rule before and after.
