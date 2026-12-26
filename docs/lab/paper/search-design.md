# RP-004 Search design (registered 2026-12-03, before screening)

## Sources and access
Access was probed in [access-probes.jsonl](access-probes.jsonl):
- **Discovery:** OpenAlex Works (owner key, bearer header), Crossref (DOI identity), arXiv API, ACL Anthology,
  ISMIR proceedings pages, publisher OA pages, web search.
- **Semantic Scholar:** unavailable (429, no key).
- **Citation chaining:** OpenAlex `cites:` and `referenced_works` instead.

## Cutoff and coverage
- Search date 2026-12-03, no lower year bound.
- Foundational work is deliberately included, as is recent work from 2023-2026.
- Coverage is **not** claimed to be exhaustive. It is bounded by the sources above, query budgets (at most 60 OpenAlex
  searches per worker) and lawful full-text access.

## Unit of search
- One query family per reason (C##-R#): the reason's key terms, plus synonyms, plus a domain term (music / symbolic /
  MIDI / LLM / software).
- Each query family is followed by a contrary query ("fails", "does not improve", "limitations", "negative result").
- Backward and forward chaining from each included work, at most one hop per reason unless coverage is thin.

## Inclusion
- Scholarly, peer-reviewed articles, conference papers and book chapters, or clearly marked preprints.
- The work reports a finding that supports or contradicts the specific reason.
- The text that was read is accessible, and the locator is recorded.

## Exclusion
- Duplicate versions (preprint and published count once; the published version is preferred).
- Irrelevant topic, opinion-only pieces, marketing, documentation pages, generated citations.
- This repository's own documents or experiments; these go to experiments.md only.
- Retracted works, checked via the Crossref `updated-by` / relation fields of the work (`update-to` stands on the notice) when the work is a candidate.

## Screening schema
Per worker: `evidence/literature/screening-C##.csv`, with columns
`work_key, title, year, stage (title|abstract|full_text), decision (include|exclude), reason, claim_reason, supersedes`.
Queries go to `evidence/literature/search-log-C##.jsonl` as `{date, source, query, filters, returned, examined, notes}`. The lead
merges both into `screening.csv` and `search-log.jsonl`.

## Deduplication
- Key order: DOI, then arXiv ID, then ACL ID, then a normalized title plus first author plus year.
- Preprint and published versions are linked under one `work_key`; the published DOI wins.

## Counting rules
- A link counts only if `access = full_text`, the locator and finding are recorded, and an independent reviewer
  verdict is `supports`.
- Abstract-only and indirect links are reported separately.
- Standards (MIDI 1.0, MusicXML, W3C PROV) are recorded as `standard` and never fill a scholarly slot.
- The same study counts once per reason.
- Unique works are reported separately from link counts.

## Was contrary work searched for C02, C08 and C15? (RP-383, 2026-12-12)

The topic search for contrary work left empty candidate files for C02, C08 and C15
(`evidence/literature/candidates/scout-contra/`). That does not mean no contrary work exists. Its log names no claim for
any query, so the empty files cannot say more than "no candidate was saved here". Other searches did cover the three claims:

| Claim | Topic-search queries that fit the claim (matched by subject, not by a recorded claim id) | Opposing-review search log | Contrary entries now |
|---|---|---|---|
| C02 | "structure conditioning symbolic music generation ablation no improvement human listening long-term" | `search-log-redteam-C02.jsonl`, 50 queries; also `search-log.jsonl` line 154 (a contrary query) | 22 |
| C08 | "MIDI MusicXML conversion lossy notation quantization evaluation"; "MIDI file inconsistencies across software interoperability errors"; "MusicXML interoperability notation software export import errors evaluation" | `search-log-redteam-C08.jsonl`, 253 queries | 24 |
| C15 | "melody generation without chord conditioning human evaluation comparable"; "pitch class histogram chord tone metric does not reflect human preference melody evaluation" | `search-log-redteam-C15.jsonl`, 135 queries | 20 |

The old log is kept as written. New search rows name their claim.

## Relevant works that were not read, per claim (RP-390, 2026-12-12)

A work that was found but not read is unread evidence. It is not evidence for the claim, and leaving it out may narrow
the opposing case. The table names the works that matter most. Reasons: A = no lawful open copy was found, B = the
publisher's page blocked automated access, C = not read for lack of time. The last column is a judgement made from
titles and screening notes only. "Could narrow" means the claim might need narrower wording; "unlikely" means the point is
already conceded or is covered by works that were read. The third column counts works marked "opposes" in the opposing
review's screening files whose exclusion note says that no full text was obtained or checked; a keyword count, so
approximate. It leaves out the C04 works noted as "weaker or duplicative".

| Claim | Main unread works | Opposing, no full text | Could reading move the verdict? |
|---|---|---|---|
| C01 | Integrating Machine Learning and Rule-Based Approaches in Symbolic Music Generation (A) | 0 | unlikely |
| C02 | What constitutes a musical pattern? (A); Tomasevic 2023, musical pattern annotations (A); Kimura 2026, random search vs. refinement (A); skeleton-to-texture framework (C) | 3 | could narrow R2 and R4 |
| C03 | Changing Musical Emotion (A); annotator subjectivity in harmony annotations (B); HARMONET (A) | 4 | could narrow R3 |
| C04 | Palantir, early conflict detection (A); Informed but Still Colliding (A: only its data package is public) | 1 | could narrow R4 |
| C05 | the creative version-control and co-design papers named in finding i21601 were read on 2026-12-23/24 (Sterman et al. 2022; Krol, Llano and McCormack 2025) except Yang and Weinberg 2026, whose publisher refuses automated reading and which has no other copy (abstract only; named as unread evidence in manuscript Section 7) | 1 | closed, one stated unread |
| C06 | Autoregressive Self-Evaluation: music generation with language models (A) | 0 | could narrow R1 |
| C07 | Ad Hoc Transactions through the Looking Glass (A, B); Rollback Is Not Undo (A); Making snapshot isolation serializable (A) | 3 | could narrow R4 |
| C08 | A Comparison of MIDI and ZIPI (A); Assessing Optical Music Recognition Tools (A) | 4 | unlikely |
| C09 | crash-recovery bugs in distributed systems (A); Variolite (B); Verdant (A); ReproZip (B) | 1 | could narrow R1; R1 and R4 have no direct work |
| C10 | Misplaced Confidences: the control paradox (A) | 137 | unlikely; mostly app-store and web-tracking studies |
| C11 | Nominal Budgets and Realized Resources (B); Reproducible LLM-based measurement depends on the serving stack (B) | 12 | could narrow R1 and R3 |
| C12 | exactly-once and idempotent messaging studies (A); static partitioning vs. dynamic sharing (A) | 36 | could narrow R2 and R3, which have no direct work |
| C13 | A Simple Method to Determine if a MIR System is a Horse (A) | 1 | unlikely; the point is conceded |
| C14 | Das and Dennis, drawbacks of weighted sums (A); two surveys of many-objective optimisation (A, B); two multi-objective composition papers (A) | 27 | could move R1, which rests on two works |
| C15 | The melodic-harmonic divorce in rock (A); Parncutt 2021 and Koops 2018, chord ambiguity (A); Huron 1989, voice counting (A) | 3 | could narrow R1 and R4 |
| C16 | Davies et al. 2013 and Fruehauf et al. 2013, microtiming and groove (A; abstracts read) | 8 | could narrow R3 |
| C17 | a review of the inverted-U for music preference (A); tension models (A) | 8 | could narrow R2 and R4 |
| C18 | Melodic similarity among folk songs (B); limited inter-rater agreement in music similarity (A); track order in playlists (A) | 6 | unlikely; C18 is already a design proposal |
| C19 | Uncertainty and Surprise Jointly Predict Musical Pleasure (A); Predictability and Uncertainty in the Pleasure of Music (B) | 9 | could narrow R4 |
| C20 | Repeatability in computer systems research (B); Problems and opportunities in training deep learning software systems (A) | 50 | unlikely; covered by works that were read |

Lawful copies were not sought again for this table, and none of these works was read for it.
