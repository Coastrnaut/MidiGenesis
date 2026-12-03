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
