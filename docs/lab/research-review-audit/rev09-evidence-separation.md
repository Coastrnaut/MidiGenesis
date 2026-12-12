# REV-09: evidence separation per claim and reason

Research audit, 2026-12-09. Register item REV-09 of [../research-review.md](../research-review.md) (section 8): "Separate source counts, directness, version, transfer, study design, uncertainty and disconfirming evidence; explain protocol deviations/count targets."

This is an audit. It changes no claim, reason, link or verdict. It builds on REV-02 ([rev02-source-audit.md](rev02-source-audit.md), the audited directness of all 392 counted links), REV-07 (rev07-matrix-check.csv (research/paper:docs/lab/research-review-audit/rev07-matrix-check.csv), source editions of the closest work), REV-08 ([rev08-toulmin.json](rev08-toulmin.json), warrant, disposition and counterexample per reason) and REV-17 ([rev17-findings.csv](rev17-findings.csv)). It does not redo them.

Files:
- this report;
- rev09-evidence-separation.csv (research/paper:docs/lab/research-review-audit/rev09-evidence-separation.csv): one row per reason (80 rows), with every count below and REV-08's counterexample.

## Summary

- The outline shows 392 counted links. They come from **317 distinct works**. 54 works are counted under more than one reason (129 links), and 31 under more than one claim.
- **196 links are direct** (REV-02 rating), from 159 distinct works. The other 196 split into **118 analogous** and **78 background**.
- **Only 100 links are direct evidence from symbolic music** (19 with an LLM, 81 without). Just 23 of the 392 links study symbolic music with an LLM, the paper's own setting. 207 links come from outside music (122 LLM, 85 other domains).
- **Version:** 216 links were read as the version of record. 52 cite a published paper but were read as a preprint or author copy, 117 are preprint-only, and 7 record no version.
- **Design:** 282 links are empirical (143 experiments or benchmarks, 70 measurements, 69 human rating or annotation studies). 110 are not empirical (12 reviews, 20 theory, position or standard texts, 78 design or system descriptions).
- **Uncertainty:** of the 282 empirical links, 163 record no uncertainty and 49 give only a sample size. 70 record an interval, a test or an agreement statistic.
- **Disconfirming evidence:** the records hold 527 contrary entries (479 distinct works when each claim counts a work once). 170 entries are rated direct. The strongest per reason is REV-08's counterexample. 2 reasons (C13-R2, C13-R4) have no contrary entry.
- **Count targets:** the 4-reasons rule was met by rule, not by evidence (section 5). The 2-3 works-per-reason target was exceeded: 66 of 80 reasons count more than 3 works. 59 reasons meet the two-work minimum with real direct sources. 13 have one direct work, and 8 have none. In 6 reasons, background items fill the minimum.
- **Weakest claims by direct evidence:** C07, C09, C08, C19 and C03 (section 3).
- **Counting rule, bounds and unreviewed links (sections 8-10, added 2026-12-09):** directness was never a counting condition, from the first integration on; indirect links are reported as a separate count, not excluded. The 120-300 bounds were planning figures; only the two-work minimum per reason was enforced. Capped at 3 works per reason, the 392 would be 239. The two unreviewed links of the review are RoCo (C04-R3) and AGDebugger (C05-R4). Both are uncounted. The register now holds 10 unreviewed links; none is counted.

## 1. Method and definitions

All counts are of the 392 links that `tools/integrate.py` counts (`claim-evidence-matrix.csv`, `counted = True`). The other 101 proposed links are not counted and are left out. Field values come from `evidence/literature/C01..C20.json`. They are joined to the matrix on reason and work key, ignoring case. All 392 joined.

- **Distinct sources.** A source is a work, not a link. Within a reason, links were also deduplicated on normalised title. No reason had the same study twice (REV-02 found the same). Per claim, a work used under several reasons counts once.
- **Directness, three levels.** *Direct* is REV-02's audited rating: the study tests the reason's mechanism on symbolic music or LLM-driven music, or on the exact property named (round 2 addendum rule). A link REV-02 rated indirect is *analogous* if it is an empirical study of a similar mechanism elsewhere. It is *background* if it is a review, theory, position, standard or design description. That split uses the design label below, so it shares its error.
- **Version.** *VoR* = the record names a published version and the copy read was that version. *Other copy* = the record names a published paper, but the copy read was an arXiv, author or repository copy. *Preprint* = no published version is named. *Unrecorded* = the `version` field is empty.
- **Transfer distance to MIDI and symbolic composition.** T0 = symbolic music with an LLM. T1 = symbolic music, no LLM. T2 = music, not symbolic (audio, listening, MIR, corpus statistics). T3 = LLMs outside music. T4 = another domain (databases, systems, security, statistics, HCI). Music uses the record's own `music_domain` flag. Symbolic and LLM use keywords in the title, context and finding.
- **Study design.** The records have no design field, so design was classified by keywords in the title, venue, context and finding. The classes are: experiment or benchmark (a comparison with numbers), measurement (numbers, no comparison), human rating or annotation study, review or survey, theory/book/principles, position, standard or guidance, and design or system description.
- **Reported uncertainty.** This covers what the register records in the finding, limitations and entailment text. It is not what the source reports. *Interval or test* = a p-value, confidence or credible interval, SD or SE, a significance statement, a bootstrap, kappa or alpha. *n only* = a sample size and no interval. *None* = an empirical link with neither. Non-empirical links are *n.a.*
- **Disconfirming sources.** The count is the distinct works in each reason's `contrary` list, deduplicated on title. Per claim, a work is counted once across reasons. "Direct-rated" counts contrary entries whose own record says direct; 158 entries carry no rating. The strongest one per reason is REV-08's counterexample. Per claim, it is the source behind the strongest counterargument in the claim record.

**Accuracy of the keyword labels.** Two 40-link random samples were checked by hand against the records. The second sample (seed 71) was drawn after the rules were final. The empirical/non-empirical split was right for about 35 of 40 links, and the finer design label for about 31 of 40. The common error is an empirical study whose finding has no number in it, labelled as a design description. The transfer label was right for about 37 of 40. So treat design, analogous/background and uncertainty counts as estimates (about ±15%). Direct counts, version counts and source counts are exact.


## 2. Per-claim summary

Counts are of the 392 counted links. "Works" deduplicates a work used under several reasons of the claim. D/A/B = direct / analogous / background. Direct-music = direct links in symbolic music (T0 or T1). Reasons: how many of the 4 reasons have at least two direct works, and how many have none.

| Claim | Links | Works | Direct works | D / A / B links | Direct-music | Reasons >=2 direct / 0 direct | VoR / other copy / preprint / unrecorded | T0 / T1 / T2 / T3 / T4 | Contrary works (direct-rated entries) | Strongest disconfirming source |
|---|---|---|---|---|---|---|---|---|---|---|
| C01 | 19 | 15 | 7 | 9 / 10 / 0 | 9 | 3 / 0 | 5 / 4 / 10 / 0 | 9 / 4 / 0 / 6 / 0 | 26 (14) | ComposerX (LLM-only, same GPT-5.1) matched key and time signature on its valid outputs, key above the plan route (p<0.05) |
| C02 | 20 | 20 | 17 | 17 / 2 / 1 | 11 | 4 / 0 | 14 / 1 / 5 / 0 | 1 / 10 / 3 / 6 / 0 | 20 (7) | Yin et al. 2023: learned and imposed structure rated equal for repetition; Schon and Tompits 2026: hierarchy tokens did not help |
| C03 | 21 | 20 | 8 | 9 / 5 / 7 | 6 | 2 / 1 | 10 / 4 / 7 / 0 | 3 / 8 / 5 / 2 / 3 | 26 (9) | Text2midi and ChatMusician: end-to-end trained models match or beat hand-built systems |
| C04 | 22 | 21 | 9 | 9 / 13 / 0 | 1 | 4 / 0 | 12 / 4 / 4 / 2 | 1 / 3 / 0 / 14 / 4 | 30 (14) | CooperBench (Khatua et al. 2026, preprint): two agents splitting work succeeded about 30% less often than one |
| C05 | 16 | 15 | 9 | 10 / 4 / 2 | 1 | 3 / 0 | 9 / 3 / 2 / 2 | 1 / 0 / 0 / 15 / 0 | 28 (11) | ABC-Eval: LLM error detection in scores reaches macro-F1 27.2 at most |
| C06 | 22 | 18 | 11 | 15 / 5 / 2 | 2 | 4 / 0 | 15 / 0 / 4 / 3 | 2 / 0 / 0 / 16 / 4 | 26 (10) | Exact Feedback 2026: with exact checker feedback, success after 8 rounds ranged 17.4-99.8% across 19 models |
| C07 | 16 | 12 | 2 | 4 / 1 / 11 | 4 | 1 / 1 | 12 / 0 / 4 / 0 | 4 / 2 / 0 / 0 / 10 | 25 (1) | Pinckard 2026: a whole-file check refused 30 of 144 valid disjoint edits; semantic staleness passes the check |
| C08 | 15 | 11 | 6 | 7 / 1 / 7 | 7 | 1 / 0 | 10 / 3 / 2 / 0 | 0 / 15 / 0 / 0 / 0 | 17 (16) | Wang et al. 2026: converters render the same MIDI as different notation; Long et al. 2026: MusPy drops MusicXML expression text |
| C09 | 15 | 11 | 2 | 3 / 5 / 7 | 3 | 1 / 2 | 13 / 1 / 1 / 0 | 1 / 4 / 0 / 0 / 10 | 22 (0) | Pillai et al.: crash vulnerabilities in 11 applications incl. Git and Mercurial; Zheng et al.: data loss in 13 of 15 SSDs |
| C10 | 24 | 22 | 9 | 9 / 8 / 7 | 0 | 3 / 0 | 12 / 2 / 10 / 0 | 0 / 0 / 0 / 19 / 5 | 25 (8) | red-team argument (no single source): disclosure is set by what reaches the accepted provider, not by architecture |
| C11 | 19 | 17 | 12 | 14 / 4 / 1 | 0 | 4 / 0 | 11 / 3 / 5 / 0 | 0 / 0 / 0 / 16 / 3 | 21 (5) | Sclar et al. 2024 and Tam et al. 2024: prompt and format choices alone shift model results |
| C12 | 29 | 29 | 10 | 10 / 11 / 8 | 0 | 2 / 2 | 12 / 0 / 17 / 0 | 0 / 0 / 0 / 21 / 8 | 33 (16) | Budget Internalization: hard caps truncate 95-100% of a 4B reasoner's AIME runs |
| C13 | 29 | 25 | 9 | 9 / 11 / 9 | 8 | 3 / 0 | 9 / 6 / 14 / 0 | 1 / 15 / 5 / 1 / 7 | 21 (10) | Lehmkuhl et al. 2025: FMD ordered four symbolic piano models as five listeners did (supports metrics as quality proxies) |
| C14 | 15 | 14 | 10 | 11 / 0 / 4 | 3 | 4 / 0 | 7 / 2 / 6 / 0 | 0 / 3 / 0 / 2 / 10 | 16 (2) | Jakob and Blume 2014: a five-objective front needs hundreds of points; ten candidates cannot fill it |
| C15 | 17 | 15 | 10 | 11 / 4 / 2 | 11 | 4 / 0 | 8 / 2 / 7 / 0 | 0 / 14 / 3 / 0 / 0 | 19 (5) | DeepChoir: the control moved chord-tone measures (r = 0.9) while listener ratings fell |
| C16 | 18 | 17 | 10 | 11 / 6 / 1 | 11 | 4 / 0 | 11 / 6 / 1 / 0 | 0 / 14 / 4 / 0 / 0 | 25 (9) | meter-aware tokens add no beat-STD gain over a time-shift baseline (red team RP-153 sources) |
| C17 | 18 | 17 | 10 | 11 / 6 / 1 | 10 | 3 / 0 | 12 / 1 / 5 / 0 | 0 / 16 / 2 / 0 / 0 | 26 (12) | TOMI: plan versus no plan never compared; plan-shaped metrics make adherence circular |
| C18 | 17 | 17 | 9 | 9 / 7 / 1 | 5 | 3 / 1 | 11 / 4 / 2 / 0 | 0 / 8 / 9 / 0 / 0 | 20 (3) | similarity screens agree poorly with listeners (r = 0.37-0.43 between raters, r < 0.2 human vs automated) |
| C19 | 17 | 17 | 6 | 6 / 8 / 3 | 6 | 2 / 1 | 9 / 2 / 6 / 0 | 0 / 6 / 2 / 2 / 7 | 27 (6) | Cooper et al. 2025 and Li et al. 2025: provenance does not record training origins, attribution does not recover them |
| C20 | 23 | 21 | 11 | 12 / 7 / 4 | 2 | 4 / 0 | 14 / 4 / 5 / 0 | 0 / 2 / 5 / 2 / 14 | 26 (12) | Ouyang et al. 2025: temperature 0 gave no equal test output across five requests |
| **All** | **392** | **317** | **159** | **196 / 118 / 78** | **100** | **59 / 8** | **216 / 52 / 117 / 7** | **23 / 124 / 38 / 122 / 85** | **527 entries (170)** | |

Study design and reported uncertainty per claim (keyword classification, see section 1):

| Claim | Experiment / measurement / human rating | Review / theory+position+standard / design or system | Uncertainty: interval or test / n only / none / n.a. |
|---|---|---|---|
| C01 | 7 / 8 / 4 | 0 / 0 / 0 | 3 / 7 / 9 / 0 |
| C02 | 10 / 1 / 7 | 1 / 0 / 1 | 9 / 2 / 7 / 2 |
| C03 | 4 / 3 / 5 | 2 / 1 / 6 | 1 / 5 / 6 / 9 |
| C04 | 16 / 1 / 5 | 0 / 0 / 0 | 5 / 6 / 11 / 0 |
| C05 | 9 / 1 / 4 | 1 / 0 / 1 | 7 / 1 / 6 / 2 |
| C06 | 16 / 3 / 0 | 1 / 0 / 2 | 2 / 6 / 12 / 2 |
| C07 | 3 / 1 / 1 | 0 / 4 / 7 | 1 / 0 / 4 / 11 |
| C08 | 2 / 2 / 1 | 0 / 1 / 9 | 0 / 2 / 4 / 9 |
| C09 | 0 / 2 / 3 | 0 / 3 / 7 | 0 / 1 / 4 / 10 |
| C10 | 10 / 4 / 3 | 0 / 3 / 4 | 0 / 3 / 14 / 7 |
| C11 | 11 / 6 / 0 | 0 / 0 / 2 | 2 / 4 / 11 / 2 |
| C12 | 9 / 9 / 0 | 2 / 1 / 8 | 2 / 0 / 17 / 10 |
| C13 | 9 / 4 / 6 | 2 / 1 / 7 | 8 / 4 / 9 / 8 |
| C14 | 3 / 0 / 1 | 0 / 1 / 10 | 3 / 1 / 1 / 10 |
| C15 | 4 / 2 / 8 | 0 / 1 / 2 | 6 / 3 / 5 / 3 |
| C16 | 8 / 3 / 5 | 1 / 0 / 1 | 6 / 0 / 10 / 2 |
| C17 | 5 / 3 / 9 | 0 / 0 / 1 | 9 / 2 / 6 / 1 |
| C18 | 9 / 5 / 2 | 0 / 0 / 1 | 6 / 2 / 8 / 1 |
| C19 | 4 / 5 / 3 | 0 / 0 / 5 | 2 / 1 / 10 / 4 |
| C20 | 4 / 7 / 2 | 2 / 4 / 4 | 3 / 2 / 9 / 9 |
| **All** | **143 / 70 / 69** | **12 / 20 / 78** | **75 / 52 / 163 / 102** |

## 3. The five weakest claims by direct evidence

The ranking puts the number of reasons with at least two direct works first, then the number of distinct direct works.

1. **C07 (stale-proposal refusal, locks, atomic commits).** It has 2 direct works across 4 reasons, and only C07-R4 has two. C07-R3 has none. In C07-R1, R2 and R3, background items fill the two-work minimum: database textbooks, groupware papers, crash-consistency studies. All four reasons are REV-08 design facts. Only one contrary entry is rated direct.
2. **C09 (recovery, version history, drafts, portable snapshots).** It has 2 direct works. C09-R1 and C09-R4 have no direct work, and C09-R1 rests on background items. It is all design facts, mostly from T4 storage and database literature. No contrary entry is rated direct, but the contrary side is measured (crash and data-loss studies).
3. **C08 (MIDI and MusicXML roundtrip and loss counts).** It has 6 direct works, all in symbolic music. But only C08-R4 has two direct works. C08-R1, R2 and R3 each have one, and in R1 and R3 background items fill the minimum. The topic transfers well. The evidence is thin per reason.
4. **C19 (provenance record, not proof of originality).** It has 6 direct works, and two reasons have two each. C19-R1 has none and rests on analogous provenance work. C19-R4 has 7 works, but 4 are analogous and 1 background.
5. **C03 (hand-built realisers hold constraints).** It has 8 direct works, and two reasons have two or more. C03-R4 has no direct work, and REV-08 labels it background. C03-R3 has one direct work, and its strongest contrary (MusicRLVR) is direct and measured.

Close behind: **C12**, with 10 direct works, all T3 or T4. C12-R2 and C12-R3 have none. **C10** and **C11** have no direct evidence from music at all. For these three claims, "direct" means direct to a cost or privacy mechanism in general LLM systems, not to music.

The strongest claims by this measure are C02, C04, C06, C11, C14, C15, C16 and C20. Each has two or more direct works in all four reasons. For C04, C06, C11 and C20, those direct works are mostly outside music (T3 or T4).


## 4. Per-reason table

Works = distinct counted works. Flags: `0D` no direct work; `pad` fewer than two non-background works, so the two-work minimum rests on background items; `>3` above the protocol's 2-3 works. REV-08 = disposition and class from rev08-toulmin.json (`bg` = label as background, `df` = design fact). The strongest contrary is REV-08's counterexample, shortened; the CSV has the longer text.

| Reason | Works | D / A / B | VoR / copy / pre | T0-T4 | Unc. I / n / none | Contrary works (direct) | Flags | REV-08 | Strongest contrary |
|---|---|---|---|---|---|---|---|---|---|
| C01-R1 | 5 | 3 / 2 / 0 | 2 / 0 / 3 | 3/2/0/0/0 | 2 / 2 / 1 | 5 (3) | >3 | keep, emp | MusicRLVR (contrary #2): best-of-8 verifier reranking raises a 4B general LLM from 0.160 to 0.393 and verifier ... |
| C01-R2 | 5 | 2 / 3 / 0 | 3 / 1 / 1 | 2/0/0/3/0 | 0 / 1 / 4 | 10 (2) | >3 | narrow, df | LilyBench (contrary #6): hand-written demonstrations raise LilyPond compile rates to 97-100% by prompting alone; ... |
| C01-R3 | 5 | 1 / 4 / 0 | 0 / 3 / 2 | 2/0/0/3/0 | 1 / 3 / 1 | 12 (3) | >3 | bg, emp | Text2Score's own LLM-only baseline ComposerX (contrary #3), same GPT-5.1, matched explicit key and time signature ... |
| C01-R4 | 4 | 3 / 1 / 0 | 0 / 0 / 4 | 2/2/0/0/0 | 0 / 1 / 3 | 8 (6) | >3 | narrow, emp | Text2Score (contrary #3): a learned realiser given a fine-grained bar-wise plan reaches key 97.41%, time signature ... |
| C02-R1 | 5 | 5 / 0 / 0 | 3 / 1 / 1 | 0/4/1/0/0 | 4 / 1 / 0 | 8 (0) | >3 | keep, emp | Jazz Transformer: adding form-part and repetition events left long-term SI15 at 0.12 against 0.14 without them ... |
| C02-R2 | 3 | 3 / 0 / 0 | 3 / 0 / 0 | 0/2/1/0/0 | 2 / 0 / 0 | 7 (4) | - | narrow, emp | Theme Transformer repeated its theme but by the authors' account did not develop it (structureness 3.16 vs 3.39) ... |
| C02-R3 | 5 | 4 / 1 / 0 | 4 / 0 / 1 | 0/4/1/0/0 | 2 / 0 / 3 | 1 (0) | >3 | keep, emp | Dai, Yu and Dannenberg: generating phrases and pasting them into a repetition template cannot reproduce real-song ... |
| C02-R4 | 7 | 5 / 1 / 1 | 4 / 0 / 3 | 1/0/0/6/0 | 1 / 1 / 4 | 6 (3) | >3 | narrow, emp | Stechly et al.: at matched calls, resampling with the sound verifier matched or beat feedback in Graph Coloring ... |
| C03-R1 | 7 | 4 / 0 / 3 | 4 / 2 / 1 | 0/4/3/0/0 | 0 / 0 / 3 | 9 (3) | >3 | keep, df | Learned generators also enforce hard constraints (Anticipation-RNN: all 10,000 sampled sequences met every ... |
| C03-R2 | 4 | 4 / 0 / 0 | 4 / 0 / 0 | 0/2/2/0/0 | 0 / 2 / 1 | 3 (1) | >3 | keep, emp | Parameters interact: perceived valence depended on intended arousal in Wallis et al. (Dash et al. review), and a ... |
| C03-R3 | 4 | 1 / 2 / 1 | 0 / 2 / 2 | 2/1/0/1/0 | 0 / 2 / 1 | 10 (4) | >3 | narrow, emp | MusicRLVR raised a 4B model from 0.160 to 0.797 with the verifiers as rewards and reranking reached 0.637 at 64 ... |
| C03-R4 | 6 | 0 / 3 / 3 | 2 / 0 / 4 | 1/1/0/1/3 | 1 / 1 / 1 | 4 (1) | 0D >3 | bg, df | Even with every seed fixed a training pipeline was not perfectly reproducible (Bouthillier et al., App. A), and ... |
| C04-R1 | 7 | 2 / 5 / 0 | 5 / 1 / 1 | 1/2/0/4/0 | 3 / 2 / 2 | 10 (7) | >3 | narrow, emp | At a matched call budget with a ground-truth evaluator, removing Planner/Executor/Reviewer role instructions did ... |
| C04-R2 | 8 | 3 / 5 / 0 | 4 / 3 / 1 | 0/1/0/6/1 | 1 / 2 / 5 | 7 (3) | >3 | narrow, emp | An injected error at the hub (planner/supervisor) agent caused 100% system failure in CrewAI and LangGraph against ... |
| C04-R3 | 4 | 2 / 2 / 0 | 2 / 0 / 2 | 0/0/0/3/1 | 0 / 1 / 3 | 10 (3) | >3 | keep, emp | Verifier roles inside multi-agent systems fail often (task verification 23.5% of failures, MAST); strong LLM ... |
| C04-R4 | 3 | 2 / 1 / 0 | 1 / 0 / 2 | 0/0/0/1/2 | 1 / 1 / 1 | 6 (1) | - | narrow, emp | On sequential dependency scenarios reactive detection and the planner tie (NP-Bench Sec 6.1, its own contrary); ... |
| C05-R1 | 4 | 1 / 2 / 1 | 2 / 2 / 0 | 0/0/0/4/0 | 1 / 0 / 2 | 9 (3) | >3 | narrow, emp | Llama-3.1-8B calling search and Python itself fell from 83.47% to 60.23% on GSM8K (arXiv 2410.19385, Table 4), and ... |
| C05-R2 | 3 | 2 / 1 / 0 | 2 / 0 / 1 | 0/0/0/3/0 | 1 / 0 / 2 | 8 (2) | - | narrow, emp | Fine-tuned Qwen2.5-Coder-7B writing line-number unified diffs averaged 14-37 pass@1 against 57 for full-code ... |
| C05-R3 | 5 | 4 / 0 / 1 | 2 / 1 / 2 | 1/0/0/4/0 | 3 / 0 / 1 | 8 (3) | >3 | keep, emp | At matched budget test-validated self-repair gained little (GPT-4 APPS 0.97x-1.05x, Olausson et al.), and 100% ... |
| C05-R4 | 4 | 3 / 1 / 0 | 3 / 0 / 1 | 0/0/0/4/0 | 2 / 1 / 1 | 6 (3) | >3 | narrow, emp | The adjudicated SymFail label was supported by none of the three initial annotations in 100 of 536 cases (App. ... |
| C06-R1 | 3 | 3 / 0 / 0 | 2 / 0 / 1 | 1/0/0/2/0 | 1 / 1 / 1 | 8 (2) | - | narrow, emp | Stechly et al. (Table 1): with a sound verifier, binary feedback matched first-error and all-error feedback in ... |
| C06-R2 | 6 | 3 / 3 / 0 | 5 / 0 / 1 | 0/0/0/5/1 | 1 / 2 / 3 | 5 (1) | >3 | keep, emp | Fernandes et al. 2026: a prompted 8B model reached the operation checker on only 29.37% of scoped symbolic-score ... |
| C06-R3 | 8 | 5 / 2 / 1 | 5 / 0 / 3 | 0/0/0/5/3 | 0 / 3 / 4 | 7 (2) | >3 | narrow, emp | Exact Feedback (Fig. 3): exact-length constraints kept improving into rounds 5-8 for several models; Snell et al. ... |
| C06-R4 | 5 | 4 / 0 / 1 | 3 / 0 / 2 | 1/0/0/4/0 | 0 / 0 / 4 | 9 (5) | >3 | narrow, emp | Self-Debug Table 3: without execution, self-debugging still gained in most cells (GPT-4 MBPP +3.6), so intrinsic ... |
| C07-R1 | 4 | 1 / 0 / 3 | 3 / 0 / 1 | 1/0/0/0/3 | 0 / 0 / 1 | 14 (0) | pad >3 | keep, df | A coarse write-write check both admits write skew and aborts serializable histories (Berenson et al. Sec 4.2; ... |
| C07-R2 | 5 | 1 / 0 / 4 | 4 / 0 / 1 | 1/0/0/0/4 | 0 / 0 / 1 | 7 (0) | pad >3 | keep, df | Pillai et al. find 60 crash vulnerabilities in 11 applications including SQLite; Rebello et al. find no ... |
| C07-R3 | 3 | 0 / 0 / 3 | 3 / 0 / 0 | 0/0/0/0/3 | 0 / 0 / 0 | 4 (0) | 0D pad | narrow, df | Ellis and Gibbs reject locking for real-time groupware; Greenberg-Marwood argue conflicts are often mediated ... |
| C07-R4 | 4 | 2 / 1 / 1 | 2 / 0 / 2 | 2/2/0/0/0 | 1 / 0 / 2 | 4 (1) | >3 | narrow, df | Melody infilling without structural context scored lower on structureness than real music (Tan et al., 2.75-3.12 ... |
| C08-R1 | 3 | 1 / 0 / 2 | 2 / 0 / 1 | 0/3/0/0/0 | 0 / 0 / 0 | 6 (5) | pad | narrow, emp | PianoCoRe (Sec 3.3.1, arXiv p.5): MuseScore-exported ASAP score MIDI with 65/4 time signatures and zero-duration ... |
| C08-R2 | 4 | 1 / 1 / 2 | 3 / 1 / 0 | 0/4/0/0/0 | 0 / 1 / 2 | 4 (2) | >3 | narrow, emp | Beyer and Dai Table 5 (p.5): the Suzuki MusicXML tokenization row has 12.53% missing notes but 0.53% duration ... |
| C08-R3 | 4 | 1 / 0 / 3 | 2 / 1 / 1 | 0/4/0/0/0 | 0 / 0 / 1 | 7 (6) | pad >3 | narrow, emp | Gere et al. 2025 (Sec 4.2, Table 2): 65 of 235 ASAP MusicXML scores had type/duration inconsistencies and one ... |
| C08-R4 | 4 | 4 / 0 / 0 | 3 / 1 / 0 | 0/4/0/0/0 | 0 / 1 / 1 | 7 (3) | >3 | keep, emp | TSM Diff (Table 1, p.2): two diff tools differ 2.1-4.4x on six of seven pairs; Sheet Music Benchmark (Table 2): ... |
| C09-R1 | 3 | 0 / 1 / 2 | 3 / 0 / 0 | 0/0/0/0/3 | 0 / 0 / 1 | 6 (0) | 0D pad | narrow, df | Zheng et al. 2014 (contrary): under injected power faults SQLite in its default rollback-journal mode lost a ... |
| C09-R2 | 5 | 2 / 1 / 2 | 4 / 0 / 1 | 1/2/0/0/2 | 0 / 0 / 1 | 6 (0) | >3 | narrow, df | MOODS's own Flush command merges commands irreversibly into the base so earlier versions can become irrecoverable ... |
| C09-R3 | 4 | 1 / 1 / 2 | 4 / 0 / 0 | 0/2/0/0/2 | 0 / 0 / 1 | 4 (0) | >3 | keep, df | Xu et al. (contrary): parallel AI-agent pull requests conflicted in 19.8% of intra-agent and 41.7% of cross-agent ... |
| C09-R4 | 3 | 0 / 2 / 1 | 2 / 1 / 0 | 0/0/0/0/3 | 0 / 1 / 1 | 8 (0) | 0D | narrow, df | Polfreman et al. (contrary): saved settings became unusable once the reading device or program was obsolete unless ... |
| C10-R1 | 6 | 2 / 1 / 3 | 4 / 0 / 2 | 0/0/0/4/2 | 0 / 1 / 2 | 8 (3) | >3 | narrow, df | Kollnig et al. 2022a: after Apple's ATT opt-in gate apps still contacted on average 4.7 tracking domains before ... |
| C10-R2 | 6 | 2 / 3 / 1 | 3 / 0 / 3 | 0/0/0/5/1 | 0 / 0 / 5 | 8 (2) | >3 | narrow, emp | LLM-Redactor: redaction plus rephrasing still left a 94.1% combined leak on implicit-identity prompts; Ganesh et ... |
| C10-R3 | 8 | 4 / 2 / 2 | 3 / 2 / 3 | 0/0/0/6/2 | 0 / 1 / 5 | 5 (1) | >3 | narrow, emp | EchoLeak: Microsoft 365 Copilot's CSP allowlist was bypassed through an allowlisted Teams URL-preview service that ... |
| C10-R4 | 4 | 1 / 2 / 1 | 2 / 0 / 2 | 0/0/0/4/0 | 0 / 1 / 2 | 5 (2) | >3 | narrow, emp | Brandimarte et al. Study 3: with the publication box unchecked by default, every participant in the explicit ... |
| C11-R1 | 6 | 4 / 2 / 0 | 3 / 2 / 1 | 0/0/0/5/1 | 2 / 1 / 3 | 6 (1) | >3 | keep, emp | Sclar et al. and Mizrahi et al. (contrary) show that whichever single format or paraphrase is fixed reverses or ... |
| C11-R2 | 5 | 4 / 1 / 0 | 2 / 1 / 2 | 0/0/0/5/0 | 0 / 1 / 3 | 6 (2) | >3 | narrow, emp | Cai et al. (contrary) found output classifiers near 50% at telling a quantized substitute from the specified ... |
| C11-R3 | 4 | 2 / 1 / 1 | 3 / 0 / 1 | 0/0/0/4/0 | 0 / 1 / 2 | 6 (1) | >3 | keep, emp | Petrov et al. (contrary) show token lengths differ by tokenizer, so per-token cost records are not comparable ... |
| C11-R4 | 4 | 4 / 0 / 0 | 3 / 0 / 1 | 0/0/0/2/2 | 0 / 1 / 3 | 5 (1) | >3 | keep, emp | MAST (contrary) notes similar surface failures can stem from different root causes, and Zhang et al. (contrary) ... |
| C12-R1 | 10 | 5 / 4 / 1 | 4 / 0 / 6 | 0/0/0/9/1 | 1 / 0 / 7 | 8 (4) | >3 | narrow, emp | Budget Internalization (contrary): plain caps at 2k-8k truncate 95-100% of a 4B reasoner's AIME runs and forcing ... |
| C12-R2 | 6 | 0 / 4 / 2 | 2 / 0 / 4 | 0/0/0/5/1 | 0 / 0 / 4 | 6 (4) | 0D >3 | narrow, df | FairServe (contrary): fixed per-user limits throttled low-rate users and cut multi-call interactions midway, ... |
| C12-R3 | 6 | 0 / 2 / 4 | 3 / 0 / 3 | 0/0/0/2/4 | 0 / 0 / 2 | 10 (2) | 0D >3 | keep, df | Exactly-Once (contrary): idempotency keys cut duplicates from 28% to 4% and reached 99% exactly-once with a guard, ... |
| C12-R4 | 7 | 5 / 1 / 1 | 3 / 0 / 4 | 0/0/0/5/2 | 1 / 0 / 4 | 9 (6) | >3 | keep, df | Overclaiming Propensity (contrary): 67.9% of file-review runs were incomplete and 80.4% of those misled, all ... |
| C13-R1 | 8 | 1 / 2 / 5 | 2 / 1 / 5 | 0/4/3/0/1 | 2 / 0 / 1 | 11 (4) | >3 | narrow, emp | Grotschla et al. 2025 (contrary): every FAD variant correlated with preference over 12 audio systems, strongly for ... |
| C13-R2 | 7 | 4 / 3 / 0 | 3 / 1 / 3 | 1/6/0/0/0 | 2 / 2 / 3 | 0 (0) | >3 | narrow, emp | No contrary entry. The strongest internal counterpoint is the reviewer's: absolute mathematical constraints (pitch ... |
| C13-R3 | 5 | 2 / 2 / 1 | 1 / 2 / 2 | 0/2/0/0/3 | 0 / 0 / 4 | 10 (6) | >3 | keep, emp | NotaGen (contrary): three DPO rounds on a learned proxy raised listener-preferred musicality for all three models; ... |
| C13-R4 | 9 | 2 / 4 / 3 | 3 / 2 / 4 | 0/3/2/1/3 | 4 / 2 / 1 | 0 (0) | >3 | bg, emp | No contrary entry. Urbano et al. 2011 (321) found significant differences never reversed sign, so uncertainty ... |
| C14-R1 | 2 | 2 / 0 / 0 | 1 / 0 / 1 | 0/2/0/0/0 | 0 / 0 / 0 | 6 (2) | - | narrow, emp | Akhter et al. Sec 4.2: if objectives share a joint minimizer the front is a single point and MOO adds nothing; X7 ... |
| C14-R2 | 5 | 4 / 0 / 1 | 3 / 1 / 1 | 0/1/0/1/3 | 0 / 1 / 0 | 7 (0) | >3 | narrow, df | Xin et al. 2022 and Kurin et al. 2022: a tuned or unitary scalarization matched Pareto-seeking optimizers; Golovin ... |
| C14-R3 | 4 | 2 / 0 / 2 | 2 / 0 / 2 | 0/0/0/1/3 | 2 / 0 / 0 | 3 (0) | >3 | narrow, emp | Pugh et al. Sec 1 and Sec 7-8: unaligned characterizations make finding the best solutions harder and break down ... |
| C14-R4 | 4 | 3 / 0 / 1 | 1 / 1 / 2 | 0/0/0/0/4 | 1 / 0 / 1 | 2 (0) | >3 | bg, emp | Shadbahr et al. 2023: imputation method had minimal effect on downstream classifier performance; Stavseth et al. ... |
| C15-R1 | 5 | 3 / 2 / 0 | 3 / 0 / 2 | 0/5/0/0/0 | 3 / 0 / 2 | 9 (1) | >3 | narrow, emp | DeepChoir (contrary): the harmonicity control moved CTnCTR with r = 0.9 while ratings fell past h = 0.6; Yeh: ... |
| C15-R2 | 4 | 3 / 0 / 1 | 1 / 1 / 2 | 0/3/1/0/0 | 1 / 2 / 0 | 4 (2) | >3 | narrow, emp | Theme Transformer Sec VIII-C (contrary): the theme recurs but is varied randomly and not developed; the plain ... |
| C15-R3 | 5 | 3 / 2 / 0 | 2 / 0 / 3 | 0/3/2/0/0 | 1 / 1 / 3 | 4 (2) | >3 | narrow, emp | Yin et al. (contrary): Music Transformer matched MAIA Markov's imposed template on rated repetition over 30 s ... |
| C15-R4 | 3 | 2 / 0 / 1 | 2 / 1 / 0 | 0/3/0/0/0 | 1 / 0 / 0 | 3 (0) | - | keep, df | DeepBach's own voice ranges overlap (link 371 counterevidence); Jhang et al. (contrary): sufficiently different ... |
| C16-R1 | 4 | 4 / 0 / 0 | 2 / 2 / 0 | 0/4/0/0/0 | 3 / 0 / 1 | 7 (3) | >3 | keep, emp | Huang and Yang's same-grid Baseline 3 equals REMI on beat/downbeat STD (0.0396/0.1383 vs 0.0386/0.1376), so ... |
| C16-R2 | 4 | 3 / 1 / 0 | 0 / 3 / 1 | 0/3/1/0/0 | 2 / 0 / 2 | 10 (3) | >3 | narrow, emp | MuseGAN's inter-track tonal distance separates real from shuffled pairings by only 0.01-0.10, and COCOLA's FAD ... |
| C16-R3 | 4 | 2 / 1 / 1 | 3 / 1 / 0 | 0/4/0/0/0 | 1 / 0 / 2 | 5 (2) | >3 | keep, emp | Datseris et al. and Senn et al.: quantized timing was rated as high as (or slightly higher than) performed ... |
| C16-R4 | 6 | 2 / 4 / 0 | 6 / 0 / 0 | 0/3/3/0/0 | 0 / 0 / 5 | 5 (1) | >3 | keep, emp | Gouyon and Dixon: 54 of 698 excerpts lie outside their prescribed class tempo range and the ranges come from ... |
| C17-R1 | 5 | 3 / 2 / 0 | 4 / 0 / 1 | 0/5/0/0/0 | 4 / 0 / 1 | 12 (5) | >3 | keep, emp | Museformer (contrary 2) reached the best listener long-term structure at full-song length with an engineered ... |
| C17-R2 | 3 | 1 / 2 / 0 | 2 / 0 / 1 | 0/3/0/0/0 | 0 / 2 / 1 | 6 (2) | - | narrow, emp | Collins et al. 2016 (contrary 3): mazurkas generated with inherited repeated-pattern structure were not rated ... |
| C17-R3 | 7 | 5 / 2 / 0 | 5 / 1 / 1 | 0/6/1/0/0 | 4 / 0 / 3 | 2 (0) | >3 | keep, emp | de Clercq 2017 (contrary 0): section labels matched another analyst's 67% of the time and median boundary ... |
| C17-R4 | 3 | 2 / 0 / 1 | 1 / 0 / 2 | 0/2/1/0/0 | 1 / 0 / 1 | 7 (5) | - | narrow, df | Ebrahimzadeh et al. (contrary 2): adding a tension token cut note-density accuracy from 0.88 to 0.62, and Guo and ... |
| C18-R1 | 4 | 3 / 1 / 0 | 3 / 1 / 0 | 0/0/4/0/0 | 1 / 2 / 1 | 3 (1) | >3 | keep, emp | Kim et al. 2006 attribute the album effect mainly to production (equalisation, dynamics, mastering), illustrated ... |
| C18-R2 | 4 | 2 / 2 / 0 | 3 / 1 / 0 | 0/4/0/0/0 | 3 / 0 / 1 | 5 (2) | >3 | keep, emp | Krause et al.: leitmotif detectors used pitch-distribution confounds and failed under pitch shift, and on an opera ... |
| C18-R3 | 4 | 0 / 3 / 1 | 3 / 0 / 1 | 0/1/3/0/0 | 1 / 0 / 2 | 5 (0) | 0D >3 | keep, emp | Neto et al. 2025: consecutive-track dissimilarity did not differ from random (key only for P4/P5), and its ... |
| C18-R4 | 5 | 4 / 1 / 0 | 2 / 2 / 1 | 0/3/2/0/0 | 1 / 0 / 4 | 7 (0) | >3 | narrow, emp | SSIMuse contrary: a baseline detector beat SSIMuse on one real-case set (24/29 vs 23/29); Batlle-Roca et al.: FAD ... |
| C19-R1 | 3 | 0 / 2 / 1 | 1 / 1 / 1 | 0/0/0/0/3 | 0 / 0 / 2 | 7 (0) | 0D | narrow, df | Foscarin et al. (contrary #0): after-the-fact score comparison failed for many OMR scores because of encoding ... |
| C19-R2 | 3 | 3 / 0 / 0 | 2 / 0 / 1 | 0/3/0/0/0 | 0 / 0 / 2 | 11 (5) | - | narrow, emp | Yuan et al. (contrary #3): the best symbolic measure matched 30/40 court outcomes only at an in-sample optimal ... |
| C19-R3 | 4 | 1 / 2 / 1 | 1 / 0 / 3 | 0/1/0/1/2 | 0 / 0 / 3 | 7 (0) | >3 | keep, df | Longpre et al. (contrary #0) also show that a manual tracing protocol cut 'unspecified' licences from about 70% to ... |
| C19-R4 | 7 | 2 / 4 / 1 | 5 / 1 / 1 | 0/2/2/1/2 | 2 / 1 / 3 | 2 (1) | >3 | keep, emp | Miles et al. (contrary #0): top-quartile chart songs had higher harmonic surprise than bottom-quartile songs ... |
| C20-R1 | 8 | 3 / 3 / 2 | 4 / 2 / 2 | 0/0/0/0/8 | 0 / 1 / 5 | 11 (3) | >3 | narrow, emp | Pinned code and seeds still diverge through numerical and hardware nondeterminism (Chen et al. 2022 running ... |
| C20-R2 | 4 | 3 / 0 / 1 | 4 / 0 / 0 | 0/2/1/0/1 | 1 / 0 / 1 | 6 (4) | >3 | keep, emp | Biderman et al.: inside one harness, prompting style changed scores by more than 20% and changed rankings; ... |
| C20-R3 | 4 | 4 / 0 / 0 | 3 / 0 / 1 | 0/0/1/1/2 | 1 / 0 / 0 | 5 (2) | >3 | bg, df | Henderson et al.: two 5-seed groups with identical settings differed significantly (t = -9.09), so few-run ... |
| C20-R4 | 7 | 2 / 4 / 1 | 3 / 2 / 2 | 0/0/3/1/3 | 1 / 1 / 3 | 7 (3) | >3 | narrow, df | Raff: code release had no significant relation to independent reproduction; Kapoor and Narayanan: leakage errors ... |

## 5. Count targets: real sources or padding

The literature protocol ([../paper/protocol.md](../paper/protocol.md)) sets 20 claims, 3-5 reasons each and "2-3 distinct verified supporting works" per reason. `integrate.py` turns this into a target of 80 reasons (bounds 60-100) and 240 counted links (bounds 120-300). It only blocks a reason with fewer than two counted works. The outline shows exactly 4 reasons per claim, with evidence lists E1..En per reason.

**Reasons (4 per claim): met by rule.** Every claim has exactly 4 reasons because of an owner rule: keep four reasons, and replace or rewrite a failed reason, never drop it. The records cite this rule in C01-R3's status and in C18's no-direct-search note. No reason was rejected. Failed reasons were handled in these ways:
- 3 were replaced: C03-R3, C04-R4 and C16-R2.
- 1 is new: C07-R4, adapted from a reason C01 displaced.
- 10 were conceded, then narrowed or reframed: C01-R3, C05-R1, C05-R4, C07-R2, C08-R4, C13-R1, C17-R2, C19-R3, C20-R3 and C20-R4.
- 4 earlier reasons were moved out (`displaced_reasons`): the old C01-R3 and C01-R4 (as proposals for C20 and C07), the old C03-R3 (algorithm families, displaced by checkability) and the old C07-R4 (into C07-R2). A new reason took each slot.

REV-08 then found that 5 reasons, as now written, are background to their claim: C01-R3, C03-R4, C13-R4, C14-R4 and C20-R3. Another 22 state a design fact. For those, the literature is an analogue for a property MidiGenesis has by construction. So the number four is a format. It does not show that each claim has four independent, evidence-bearing reasons.

**Works per reason (2-3): exceeded, mostly with real sources.** 1 reason counts 2 works, 13 count 3 and 66 count more than 3 (up to 10). The extra links came from review and red-team rounds: links merged at revision 3 to answer findings. Nothing trimmed them back. Taking the reason as the unit:
- **59 of 80 reasons meet the two-work minimum with at least two direct works.** These are real sources.
- **13 reasons have exactly one direct work**, plus analogous or background items.
- **8 reasons have no direct work:** C03-R4, C07-R3, C09-R1, C09-R4, C12-R2, C12-R3, C18-R3 and C19-R1. All 8 record a no-direct-search trail, as the round 2 addendum allows. The two-work minimum is met by analogous or background sources.
- **6 reasons meet the minimum only because background items are counted:** C07-R1, C07-R2, C07-R3, C08-R1, C08-R3 and C09-R1. They have fewer than two direct or analogous works. This is padding in the strict sense: the count is met, but not with evidence that tests the mechanism.

**Links are not sources.** The outline numbers links (E1..En) per reason. One work can appear under several reasons. For example, Dai et al. 2020 appears under 5 reasons in 3 claims, and MuseCoco under C01-R1, R3 and R4. Per claim, the distinct works are fewer than the links (C01: 19 links, 15 works; C07: 16, 12; C08: 15, 11; C09: 15, 11; C13: 29, 25). Reuse is not padding by itself. But reasons that share a source are not independent support. REV-08's dependence field records this per reason.

## 6. Protocol deviations

Each deviation is from [../paper/protocol.md](../paper/protocol.md) or the worker brief ([../paper/evidence/literature/WORKER-BRIEF.md](../paper/evidence/literature/WORKER-BRIEF.md)), with the reason it happened.

| # | Protocol says | What happened | Why |
|---|---|---|---|
| 1 | 2-3 distinct works per reason; link target 240, bounds 120-300 | 392 counted links, 92 over the upper bound. 66 of 80 reasons count more than 3 works | Review and red-team rounds added verified links to answer findings. `integrate.py` checks only the lower bound, and the report shows the overrun but does not fail on it |
| 2 | 3-5 reasons; "record reasons revised or rejected" | Exactly 4 everywhere. None rejected. 3 replaced, 1 new, 10 conceded, 4 displaced and refilled | Owner rule: keep four reasons, replace or rewrite a failed one. Revisions are recorded, but rejection was not an option |
| 3 | Directness recorded as direct or indirect | 50 ratings changed in the REV-02 audit, nearly all direct to indirect. Indirect lumps analogous studies and background | The round 2 addendum defined "direct" narrowly, but workers applied it loosely. REV-02 corrected it. This report adds the analogous/background split |
| 4 | Exclude duplicate versions; identity by DOI and index | 52 links cite a published paper but were read in another copy. 117 are preprint-only. 7 record no version (C04-R2, C04-R4, C05-R2, C05-R3, C06-R3 twice, C06-R4) | Lawful open copies were read when the version of record was paywalled. Locators refer to the copy read. REV-01 found no case with two local editions to choose between |
| 5 | Record "effect and uncertainty where reported"; record methodology | The schema has no uncertainty or design field. 163 of the 282 empirical links record no uncertainty in their text | The worker schema asked for finding, context and limitations only. Uncertainty went into free text when a worker noted it. This report cannot tell whether the source reported it. That needs a source read, which REV-02 did not score |
| 6 | Search Semantic Scholar and OpenAlex, among others | Semantic Scholar was blocked (HTTP 429, no key). OpenAlex returned 429 on some queries, and the fallback was Crossref, DataCite, arXiv or Europe PMC | Access limits. Both are logged in the search logs. Coverage is not exhaustive and is not claimed to be |
| 7 | Independent reviewer checks entailment, identity and limitations | All review rounds, red teams and REV-02 are AI-assisted passes, with one lead spot-check per claim in REV-02 | The research lead works without human reviewers. The README states this. It is not an independent human review |
| 8 | Prefer primary studies over reviews for empirical findings | About 12 counted links are reviews or surveys, and about 20 are theory, position or standard texts | Used mainly for design facts and definitions, where no primary test exists. Most are in C03, C07, C09 and C20 |
| 9 | Look for disconfirming studies; record dissent | 527 contrary entries. 2 reasons have none (C13-R2, C13-R4). 195 entries carry a review status on the entry itself | The FR-014 rule requires a contrary query, not a contrary entry. Contrary entries are reviewed partly in the review files (`contrary_reviews`), which this audit did not recount |
| 10 | Same study counts once | Applied within a reason only. 54 works are counted under 2-5 reasons, 31 across claims | `integrate.py` deduplicates per reason. The validation report lists the reused works. The claim-level count of distinct works is in section 2 |
| 11 | A reason closes without a direct link only after a logged no-direct trail | 27 reasons carry a no-direct-search trail. 8 of them end with no direct work counted | This follows the round 2 addendum, and is listed here because it is how the minimum was met without direct sources |

## 7. Limits of this audit

- Design, analogous/background and uncertainty labels come from keyword rules, checked on 40 random links. They are estimates (section 1).
- Uncertainty is what the register text records, not what the source reports.
- "Strongest disconfirming source" takes REV-08's choice per reason, and the claim record's strongest counterargument per claim. It is not a new ranking.
- Not counted links (101 at the audit; 109 now, see section 10) and displaced reasons are left out.
- No source was re-read. Directness, finding and entailment verdicts are REV-02's.

## 8. The operative rule for counting indirect links (2.1-b)

Added 2026-12-09. Closes review request 2.1-b ([rev18-reconciliation.md](rev18-reconciliation.md):86). The review read the search design as excluding indirect links from the count ([../research-review.md](../research-review.md):69).

**The rule as applied.** A link counts when all four hold:
1. `access = full_text`;
2. a link review of that link under that reason (by the review process, an independent reviewer) records identity ok, locator checked, finding accurate and verdict `supports` (`countable()`, [../paper/tools/integrate.py](../paper/tools/integrate.py):278-284). The tool does not check independence: it takes the latest link review by `review_order` from any `evidence/literature/review-*.json` ([../paper/tools/integrate.py](../paper/tools/integrate.py):31-39). Independence is procedural ([../paper/search-design.md](../paper/search-design.md):44-45);
3. the same work is not already counted under the reason;
4. for a link merged at revision 3 or later, a recorded `source_url` (or `cache_source_url`; `l.get("source_url") or l.get("cache_source_url")`, line 346) and `cache_sha256`; a missing `revision` is read as 0 (line 348) ([../paper/tools/integrate.py](../paper/tools/integrate.py):346-349; [../paper/evidence/literature/WORKER-BRIEF.md](../paper/evidence/literature/WORKER-BRIEF.md):97-100).

Directness is not one of the conditions. A reason passes its gate with at least two counted links, direct or not ([../paper/tools/integrate.py](../paper/tools/integrate.py):364). Directness is printed as its own line, "Indirect counted links" ([../paper/tools/integrate.py](../paper/tools/integrate.py):482; [../paper/validation-report.md](../paper/validation-report.md):9), and as the `directness` column of the matrix ([../paper/claim-evidence-matrix.csv](../paper/claim-evidence-matrix.csv):1).

**What the search design says.** Its counting rule names full text, locator, finding and a `supports` verdict, and nothing about directness ([../paper/search-design.md](../paper/search-design.md):44-45). The next line says "Abstract-only and indirect links are reported separately" ([../paper/search-design.md](../paper/search-design.md):46). The two halves of that line work differently. Abstract-only links cannot count, because line 44 requires full text. Indirect links can count, and are reported as a separate figure. The line is ambiguous, and the review's reading was fair. The tool reading is the one that was applied.

**It did not change later.** The first integration (commit 643eb104d, 2026-12-03) already counted 126 indirect links of 201 ([../paper/validation-report.md](../paper/validation-report.md):6,9 at that commit). Later steps of the figure: 140 of 248 (796fd9623), 179 of 392 (53d7ed127), 196 of 392 (a6f090f39). The last rise, 179 to 196, came from the REV-02 re-rating of directness, not from a rule change ([rev18-reconciliation.md](rev18-reconciliation.md):50).

**Why indirect links count.**
- The protocol defines the evidence slot without a directness condition: "Only verified supportive links count" ([../paper/protocol.md](../paper/protocol.md):14). The research brief defines evidence as a "verified scholarly finding that supports that specific reason" ([../engineering/research/research.md](../engineering/research/research.md):21).
- The protocol expects indirect evidence to be used and qualified: "qualify indirect transfer to MIDI/LLMs" ([../paper/protocol.md](../paper/protocol.md):6).
- The round 2 addendum defines "direct" narrowly: the study tests the mechanism on symbolic music or LLM-driven music generation; analogues from other domains are indirect ([../paper/evidence/literature/WORKER-BRIEF.md](../paper/evidence/literature/WORKER-BRIEF.md):88-90). Many reasons are about systems properties (transactions, persistence, provider limits) that no music study tests.
- The same addendum lets a reason close without a counted direct link after a logged no-direct trail ([../paper/evidence/literature/WORKER-BRIEF.md](../paper/evidence/literature/WORKER-BRIEF.md):91-93). That rule only makes sense if indirect links count.

**What it costs.** Because indirect links count, the link count does not measure support. If only direct links counted, 21 of 80 reasons would fail the two-work minimum: 13 with one direct work and 8 with none (section 5, lines 208-210: 59, 13 and 8). The direct total would be 196, inside the 120-300 bounds. That is why sections 2-5 report direct, analogous and background links apart, and why manuscript limitation 15 names the weak claims.

**Standards.** The search design says standards never fill a scholarly slot ([../paper/search-design.md](../paper/search-design.md):47). No counted link is a standard document. No link record in `evidence/literature/C??.json` carries the value `"standard"`. The counted works whose titles name a standard or a specification are research papers (for example OLMES, C11-R1; the OMR testbed paper, C08-R4). The 20 "theory, position or standard texts" of the design label (Summary) are a keyword class, not standards documents.

## 9. The 392 counted links against the 120-300 bounds (2.1-c)

Added 2026-12-09. Closes review request 2.1-c ([rev18-reconciliation.md](rev18-reconciliation.md):87).

**Where the bounds come from.** The research brief sets 20 claims, 3-5 reasons each and 2-3 distinct verified works per reason. It then says: "Target 4 reasons and 3 works each = 80 reasons and 240 evidence links; acceptable bounds 60–100 reasons and 120–300 links" ([../engineering/research/research.md](../engineering/research/research.md):21). The protocol repeats "2–3 distinct verified supporting works each" ([../paper/protocol.md](../paper/protocol.md):14). The validation report prints the bounds as text beside the count ([../paper/tools/integrate.py](../paper/tools/integrate.py):479; [../paper/validation-report.md](../paper/validation-report.md):6).

**Planning target or acceptance constraint.** The same brief sentence names what blocks the gate: "If evidence is insufficient revise or narrow claims; if unresolved keep the gate blocked" ([../engineering/research/research.md](../engineering/research/research.md):21). The tool enforces only that floor: a reason with fewer than two counted links is blocked ([../paper/tools/integrate.py](../paper/tools/integrate.py):364). No tool fails on a total above 300 or on a reason with more than 3 works. The citation check recounts the total and reports pass at 392 ([../engineering/rounds/round6/evidence-release/citation-integrity.md](../engineering/rounds/round6/evidence-release/citation-integrity.md):5,10). So the upper bound was a planning figure, never applied. It was not recorded as a deviation in [../paper/deviations.md](../paper/deviations.md) (entries 19-21, the literature-process entries, start at lines 116, 127 and 138). Section 6 row 1 lists it here instead.

**How the count passed 300.** The validation report at each regeneration:

| Commit (date) | Step | Counted | Indirect |
|---|---|---|---|
| 643eb104d (12-03) | first integration | 201 | 126 |
| 796fd9623 (12-03) | evidence round 2 | 248 | 140 |
| 3b955a8bb (12-03) | revision-3 merges (scouts, red teams) | 351 | 160 |
| 3dc20cd66 (12-03) | review rounds 5-6 | 366 | 158 |
| 58a4529f9 (12-04) | RP-179 panel answers | 385 | 173 |
| 53d7ed127 (12-05) | RP-180 answers | 392 | 179 |
| a6f090f39 (12-07) | REV-02 corrections | 392 | 196 |

Each row is `validation-report.md` lines 6 and 9 at that commit. The count passed 300 with the revision-3 merges. Among the counted links now, 197 carry revision 3 or later (191 at 3, 2 at 4, 4 at 5) and 195 carry revision 2 (82) or no `revision` field (113, read as 0 by integrate.py line 348) (`revision` field of the 392 counted links in `evidence/literature/C??.json`, joined to the matrix on reason and work key). 139 counted links record a `merged_from` source: 92 from scouts, 32 from red teams and 15 from other review or gap searches. The split is by string match on `merged_from`, case-insensitive, in this order: contains `scout` (92), else contains `redteam` (32), else other (15); no value contains both. Three of the 15 come from red-team work without that string: two "C07-R4 (RP-144 merge)" (RP-144 is in the red-team range RP-138..157) and one "C07-R3 measurement reassigned (red team RP-144) ...". By source, red teams therefore account for 32 to 35.

**What the overrun means.** Counted links per reason: 1 reason has 2, 13 have 3, 27 have 4, 16 have 5, 8 have 6, 8 have 7, 5 have 8, 1 has 9 and 1 has 10 (matrix rows with `counted = True`). Capped at 3 works per reason, the total would be 239, one under the 240 target. The other 153 links are works beyond the third in a reason. They were added to answer review and red-team findings, mostly as qualifications, concessions or second sources. They were verified like the rest and nothing removed them. The overrun is not padding by itself. But it means 392 is a count of verified links, not of independent support (section 5, "Links are not sources"). The bounds should not be read as met or failed. The figures that matter are the direct count (196), the distinct works (317) and the per-reason minimum (80 of 80 reasons pass; 59 with two direct works).

## 10. The two unreviewed links (2.1-d)

Added 2026-12-09. Closes review request 2.1-d ([rev18-reconciliation.md](rev18-reconciliation.md):88).

**Where "two" comes from.** The validation report said "Links without any review: 2" from commit 3dc20cd66 (2026-12-03) to commit a6f090f39 (2026-12-07). The citation integrity check names them by verdict `unreviewed` ([../engineering/rounds/round6/evidence-release/citation-integrity.md](../engineering/rounds/round6/evidence-release/citation-integrity.md):12; [../engineering/rounds/round6/evidence-release/citation-integrity.json](../engineering/rounds/round6/evidence-release/citation-integrity.json):4110, 4622). A link is `unreviewed` when no review file holds a link review for that reason and work key ([../../../scripts/experiments/citations.py](../../../scripts/experiments/citations.py):141-162; the same rule as `build_sources.py`). Both links are outside the 392: neither appears in rev01-link-ledger.csv (research/paper:docs/lab/research-review-audit/rev01-link-ledger.csv) or [rev02-link-verdicts.csv](rev02-link-verdicts.csv) (392 rows each).

**Link 1: RoCo, C04-R3.** Mandi, Jain and Song (2024), *RoCo: Dialectic Multi-Robot Collaboration with Large Language Models*, ICRA 2024, doi:10.1109/icra57147.2024.10610855.
- Matrix: indirect, no reviewer, `counted = False` ([../paper/claim-evidence-matrix.csv](../paper/claim-evidence-matrix.csv):96). Outline: "not counted ... (review: none; )" ([../paper/assertionoutline.md](../paper/assertionoutline.md):211).
- Why no review: the round 3 reviewer read it at full text, hash matched, under C04-R4 and found it "partial", not countable there. The reviewer suggested C04-R3 as "an indirect, robotics analogue" ([../paper/evidence/literature/review-round3-C04.json](../paper/evidence/literature/review-round3-C04.json):164-175). RP-052 moved it to C04-R3 ([../paper/evidence/literature/C04.json](../paper/evidence/literature/C04.json):1857-1905; status line 1896, `counted: false` line 1897). No review under C04-R3 followed. Rounds 4, 5 and 6 note "RoCo unreviewed" ([../paper/evidence/literature/review-round4-C04.json](../paper/evidence/literature/review-round4-C04.json):254; [review-round5-C04.json](../paper/evidence/literature/review-round5-C04.json):199; [review-round6-C04.json](../paper/evidence/literature/review-round6-C04.json):165).
- Status: **not counted; context and analogue only.** The C04-R3 argument says "EvalGen and RoCo are context and analogue only" ([../paper/assertionoutline.md](../paper/assertionoutline.md):212). C04-R3 passes on its own counted links. The manuscript and technical report do not cite RoCo.

**Link 2: AGDebugger, C05-R4.** Epperson et al. (2025), *Interactive Debugging and Steering of Multi-Agent AI Systems*, CHI 2025, doi:10.1145/3706598.3713581.
- Matrix: indirect, no reviewer, `counted = False` ([../paper/claim-evidence-matrix.csv](../paper/claim-evidence-matrix.csv):122). Outline: "not counted ... (review: none; )" ([../paper/assertionoutline.md](../paper/assertionoutline.md):272).
- Why no review: the round 3 reviewer read it at full text, hash matched, as a contrary entry (in `contrary_reviews`, which starts at line 73) and found it mixed, not contrary ([../paper/evidence/literature/review-round3-C05.json](../paper/evidence/literature/review-round3-C05.json):111-118). It was then moved from contrary to links ([../paper/evidence/literature/C05.json](../paper/evidence/literature/C05.json):1838-1868; "Moved from contrary to links (stance mixed)", line 1854). A contrary review is not a link review, so the link has none. Round 5: "AGDebugger stays in links, unreviewed and uncounted" ([../paper/evidence/literature/review-round5-C05.json](../paper/evidence/literature/review-round5-C05.json):257). Round 8: "has no link review and is not counted, as before" ([../paper/evidence/literature/review-round8-C05.json](../paper/evidence/literature/review-round8-C05.json):160).
- Status: **not counted; described as mixed.** The C05-R4 argument says "AGDebugger is mixed" ([../paper/assertionoutline.md](../paper/assertionoutline.md):273). C05-R4 passes on its four direct counted links (review-round8-C05.json:160). The manuscript and technical report do not cite it.

**Neither would count under a link review as read.** Both were read in full, but neither verdict was `supports`: RoCo was partial (under C04-R4), and AGDebugger's finding was accurate only in part (`"accurate": "partly"`, review-round3-C05.json:116). No count changes. A link review under the current reason is the only route to counting either one. This audit does not start one (research-review.md:668: no count change until a source-level review supports it).

**The register has grown since.** The validation report now says "Links without any review: 10" ([../paper/validation-report.md](../paper/validation-report.md):8), and 501 links are proposed, so 109 are uncounted ([../paper/validation-report.md](../paper/validation-report.md):6; [../paper/SOURCES.md](../paper/SOURCES.md):8-9). The 8 new ones were added on 2026-12-09 and are uncounted by their own records: "not counted: no independent review and no cached PDF hash".
- Literature sweep, 2 links, both C07-R4: arxiv:2611.29283 and arxiv:2604.15597 ([../paper/evidence/literature/C07.json](../paper/evidence/literature/C07.json):1323, 1354; [lit-sweep-integration.md](lit-sweep-integration.md):29-30, 141).
- R08 full reads, 6 links: C01-R4 doi:10.5281/zenodo.14877367 and doi:10.1609/aaai.v39i2.32138 ([C01.json](../paper/evidence/literature/C01.json):2042, 2082); C05-R3 arxiv:2505.08203 ([C05.json](../paper/evidence/literature/C05.json):1368); C07-R4 doi:10.5281/zenodo.14877367 ([C07.json](../paper/evidence/literature/C07.json):1379); C13-R1 arxiv:2610.36715 and arxiv:2512.14629 ([C13.json](../paper/evidence/literature/C13.json):301, 334). Summary in [r08-register-integration.md](r08-register-integration.md):29-34, 150.

The 10 are matrix rows 26, 27, 96, 118, 122, 177, 178, 179, 315 and 316 of [../paper/claim-evidence-matrix.csv](../paper/claim-evidence-matrix.csv), each with no reviewer and `counted = False`. Counted totals are unchanged (392 links, 317 works, 196 indirect; [../paper/validation-report.md](../paper/validation-report.md):6-9).

**Still open after this section:** none of 2.1-b, 2.1-c or 2.1-d. The manuscript wording is proposed in rev09-manuscript-proposals.md (research/paper:docs/lab/research-review-audit/rev09-manuscript-proposals.md) and is not applied. Nothing here needs RC1 run outputs.

## Correction note (2026-12-09, red team rev-tonight-redteam.md m2-m6)

Sections 8 and 9 were corrected in place. Old text:
- Section 8 rule 2: "an independent review of that link under that reason records identity ok, ..." (m4). The tool
  does not check independence (`integrate.py:31-39` takes the latest link review from any `review-*.json`); the rule
  now says so and names independence as procedural (search-design.md:44-45).
- Section 8 rule 4: "a recorded `source_url` and `cache_sha256`" (m3). `integrate.py:346` also accepts
  `cache_source_url`; now named.
- Section 8, "What it costs": "(section 5, lines 208-209)" (m5). Line 208 is the 59, 209 the 13 and 210 the 8; now
  "lines 208-210".
- Section 9: "195 carry revision 0 or 2" (m2). Recounted: 82 carry revision 2 and 113 have no `revision` field (read
  as 0, `integrate.py:348`); no counted link carries revision 0 or 1. The 191 / 2 / 4 at revisions 3 / 4 / 5 recount
  exactly.
- Section 9: "92 from scouts, 32 from red teams and 15 from other review or gap searches" with no rule (m6). The counts
  recount exactly; the string-matching rule and the 32-35 range are now stated.
Recount method: the 392 matrix rows with `counted = True`, joined on reason and lower-cased work key to the links of
`evidence/literature/C??.json` at research/paper fd0438a9a. No other figure in the file changed.
