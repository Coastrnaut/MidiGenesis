# RP-035 citation review and RP-036 final audit

Research lead, 2026-12-03. Scope: `manuscript.md` after the adversarial-review revision (commit aee01525) and the
second closest-work reading (`novelty-matrix.md`, 16 works). Offline only: no network, no provider calls, no product
binary runs. All run numbers were re-read from `out/paper-exp/run1/*.json(l)` and `out/paper-exp/run1/posthoc/*`
with `python -I`. Files edited in this pass: `manuscript.md`, `baseline.md` (one sentence), `novelty-matrix.md` (one
inconsistency), and this file.

> Update 2026-12-03 (later; this audit is kept as written): it describes the manuscript at commit aee01525. The
> manuscript was afterwards aligned to the 20 argument nodes (`manuscript-node-audit.md`: 52 locations, 16 ok, 20
> narrowed, 16 concessions added), and the combined thesis in `argument-map.md` is a scoped draft until C13 closes.
> The counts in §3 (88 entries, 72 literature entries, the per-reason citation list) were not re-run after that
> alignment or after the evidence grew to 366 of 460 counted links (80/80 reasons with at least 2, 76/80 with at
> least 3, 8 reasons without a counted direct link); re-run the citation check before submission. §7 item 9 is
> resolved: experiments.md X4 now says the harness was committed only after the run (deviation 8).

## 0. Summary

| Item | Result |
|---|---|
| `RELATED-WORK-UPDATE` markers | 3 of 3 resolved and removed (l.114 contributions/§2/Table 1; l.217 §2.6; l.1036 future work 10) |
| Numbers checked against run outputs | 155 (abstract, Tables 3-6, §4.6, §5.1-5.7 text, conclusion); 0 numeric mismatches |
| In-text citations | 88 reference entries; every entry cited at least once; every author-year citation resolves to an entry |
| Citation-rule problems fixed | 2 (Hadjeres 2017 not marked as contrary; Yang and Lerch 2020 / Lerch et al. 2025 attached to a statement outside their counted reason C13-R1) |
| Documented exceptions | 1 (Allmendinger et al. 2022, contrary evidence to C14-R2 cited for the point it supports; disclosed in its reference entry and the reference-list preamble) |
| Honesty-scan edits | 2 ("quality metrics" wording in contributions and §2.4) |
| Must-fix M1-M8 | 8 of 8 done (M5 by narrowing the claim; the adversarial X4 cases remain future work) |
| Should-fix S1-S14 | 11 done, 3 partly done with the remainder disclosed (S3, S6, S14) |

## 1. Related-work update (RP-035)

### 1.1 Markers

| Marker | Resolution |
|---|---|
| l.114 (contributions, §2, Table 1) | Contribution 4 rewritten from `novelty-matrix.md` §4.2: comparison set N = 16; prior work named first (M6(GPT)3 for plan plus non-neural engines; StruSpec and Decomposer for LLM-written music-language code; SeraEdit for stale-source refusal and protected scopes). The remaining items are worded "not found among the sixteen systems examined": (a) a typed plan language between the LLM and seeded generative engines, marked as a design difference with LLM authorship untested and only seeded replay of the offline path tested (X1); (b) persistent workspace locks plus stale refusal in one shared store, marked **design only** because X4 tested one CLI principal with a lock flag in the submitted score and no AI actor; (c) invariance, known-groups and gaming tests of the system's own metrics, marked "not a new method"; (d) the integration, marked design. Added: "On edit safety, SeraEdit's evidence is stronger than ours: it measures false refusals, and we do not." |
| l.217 (§2.6 M6(GPT)3 / MusicAgent) | §2 rewritten: all 16 works described; M6(GPT)3 is now the closest work on the plan side (§2.1), MusicAgent is a tool-call row; §2.6 now lists only works not compared (trained end-to-end generators; abstract-only, closed, title-only or no-LLM works from the music-language search) and the null result for music21/LilyPond/Csound/ChucK/Faust/SuperCollider |
| l.1036 (future work 10) | Replaced by: check SeraEdit numbers against the SoftwareX version of record and M6(GPT)3 against its IEEE version once reachable; measure false refusals as SeraEdit does |

### 1.2 Section 2 and Table 1

- §2 intro: N = 16 and how each group was found; 15 read in full text; SeraEdit read from the author's Zenodo deposit
  doi:10.5281/zenodo.23117392 (R1 manuscript and code), stated as **not the published version of record**.
- §2.1: new paragraphs "Code in a music language" (StruSpec, Decomposer, Okuda and Jo; StruSpec's 81.03% compiled vs
  15.98% met every hard constraint, and 23.17% vs 18.67% first-attempt success with the contract shown) and "Edits"
  (SeraEdit; its code-only plan path). M6(GPT)3 added to the plan paragraph; MusicAgent to tool calls. A closing
  paragraph states the difference from M6(GPT)3 (typed language, seeded replayable engines) and from the Strudel and
  TidalCycles works (engines write notes the LLM did not write).
- §2.3: SeraEdit stale-fingerprint refusal (E05), per-patch protected scopes, 180/180 constructed invalid patches
  rejected after one detector fix (stale 20/20, protected 20/20), 3/20 valid controls rejected, 34/110 erroneous
  refusals with one live model; no persistent lock state found in its code; no stale-but-non-conflicting case. States
  that we have no false-refusal measure. StruSpec preservation set added.
- §2.4: M6(GPT)3 listening and MusPy, StruSpec checker validation, Decomposer metrics, Okuda and Jo qualitative,
  MusicAgent none; SeraEdit constructed errors and false refusals.
- §2.5: Decomposer open Qwen3; SeraEdit offline local processing with no local LLM; hosted models for the others.
- Table 1: columns redefined as in `novelty-matrix.md` §3a ("Level of the LLM output", "Who writes the notes",
  "Seeded; replay tested"); 17 rows (MidiGenesis plus 16). The MidiGenesis X4 cell now reads "Revisions, persistent
  locks, stale refusal (design). Tested: CLI refusal of stale-token, lock-flag and invalid whole-score edits, one
  principal, no AI actor, no false-refusal measure (X4)". The definitions are given in §2.7 above the table.
- Introduction l.66-70: the design space now lists song plans expanded by non-neural engines and live-coding programs.

### 1.3 §8, §9, references

- §8.6: SeraEdit's measured false refusals (34/110; 3/20) replace "SeraEdit's abstract".
- §9: no matched comparison with M6(GPT)3, SeraEdit, StruSpec or any Table 1 system; M6(GPT)3's listening test noted;
  StruSpec contract-before-generation result added to "plan language beats notes"; new bullet "Not that 'compiles' or
  'validates' means correct" (StruSpec 81.03% vs 15.98%); "first" bullet extended with "LLM plans with non-neural
  generators" (M6(GPT)3) and "LLM-written music-language code" (StruSpec, Decomposer, Okuda and Jo), worded "not found
  among the sixteen systems examined"; X4 bullet adds the lock-flag limit and "persistent locks across actors are
  design only".
- References added: Ding 2026 (StruSpec, engrXiv doi:10.31224/7995, preprint), Kim et al. 2026 (Decomposer,
  arXiv:2607.01849v1), Okuda and Jo 2023 (AIMC 2023, doi:10.5281/zenodo.8329764), Poćwiardowski et al. 2025 (M6(GPT)3,
  IEEE ICMEW 2025 doi:10.1109/ICMEW68306.2025.11152218; arXiv v3 read). Updated: MusicAgent (full title, EMNLP 2023
  demos, full text read), SeraEdit (read via Zenodo R1 deposit; not the version of record), ComposerX (ISMIR 2024
  pp. 669-679). Identities are those recorded in `novelty-matrix.md` §1 (checked there against arXiv, Crossref,
  OpenAlex and Zenodo); no new identity lookups were made in this pass.
- Reference preamble: states that the 16 compared systems are cited as objects of comparison and names the
  Allmendinger exception.

### 1.4 Other files

- `baseline.md` §4.1 (P1a row): "Claude arm (C1, C2) **not run**" replaced by "ran 2026-12-03 after the EP-25 fix
  (08892d1e): 1.211896 USD of the approved 1.50 (main commits b5474266 and 4fd52255)". Both commits exist locally;
  the amount matches `docs/lab/p1/RESULTS.md` on main (0.682152 + 0.529744).
- `novelty-matrix.md` §4.1 (role-specialization row, formerly l.112 in the reviewed version) now reads: single GPT-4o
  above ComposerX on all four AudioBox-Aesthetics axes and close to CoComposer on all except PC, where CoComposer is
  ahead; this matches `counterarguments.md` C04 and manuscript §2.2. The matching "still open" item in §4.4 moved to
  "closed in this pass".

## 2. Numbers (task a)

Sources: `x12_results.json`, `x2_runs.jsonl`, `x3_results.json`, `x4_results.json`, `attempts*.jsonl`,
`x567_results.json`, `posthoc/posthoc_genre.json`, `posthoc/posthoc_x3_levels.json`, `posthoc/posthoc_x5_losses.json`,
`posthoc/posthoc_x7_null.json`, `posthoc/decompile/*`. Recomputations (effect sizes, warning sums, file compares) were
done from those files.

| Location | Items checked | Status |
|---|---|---|
| Abstract | 11 min (prereg commit 8e671c2c at 04:36:45 UTC; first attempt 04:47:16 UTC; 10 min 31 s, rounds to 11); X1 72/72, 60/60; X2 6/24, 24/24; X3 levels 1,2,2,3, 6/6, energy 1-19%; X4 240/240, 56/80, 80/80, 8 workspaces, 0.68; X5 19/20, 2/24, 2,521; X6 5/5, 11/24; X7 0.68, 0.70, 0.66-0.74, τ 0.42, 0.56 | 24 checked, all match |
| Abstract, baseline-sourced | 110 metrics, 39 via CLI, MG-287 11 failures | match `baseline.md`/deviation 5 (not in run1) |
| §4.6 / §8.13 | 1,096 logged commands (336 + 144 + 616), all exit 0; 26.8 s (11.13 + 3.28 + 12.40); about 25 ms each; 360 unlogged analyze runs; X4 2,387 requests, 132.0 s; X4 exit codes 0 × 2,147, 4 × 56, 5 × 24, 7 × 160 | 8 checked, all match |
| §5.1 | 72/72 (Wilson 0.949-1.00), 60/60 (0.940-1.00), events identical, 24/24 briefs with 3 distinct outputs | 4, match |
| Table 3 and §5.2 | 24/24 tempo/key/metre per arm (Wilson 0.862-1.00); 72/72 metre; 72/72 duration; Wilcoxon 0 non-zero, p = 1; Newcombe ±0.138; genre 6/24 (0.120-0.449) vs 24/24; 18/72 over seeds; McNemar b = 18, c = 0, p = 7.63e-6; difference 0.75 (0.508-0.880); 19 of 24 progressive_trance; structured B01 77.838 s at 180 s | 14, match |
| §5.3 | density levels 1.6/2.2/2.8/3.4; ρ 0.879-0.893; Wilson 0.61-1.00; means 3.33/6.29/9.35; change 12.5-51.5 × pooled SD; integer levels 3.21-3.50, 6.08-6.58, 9.17-9.50, 12.04-12.96; ρ 0.972-0.975; energy ρ ≥ 0.8 in 1/6, ρ 0.26-0.89; ambient 0.125 (2.2%); four_on_floor 2.21 (18.9%); range 0.8-18.9%; 0.5-9.2 × SD; rock 13.625 → 14.625; velocity 0/6; 0-0.5 identical in all 6; 2-4 distinct outputs | 18, match |
| Table 4 and §5.4 | per class n = 80, 80 refused/accepted, Wilson 0.954-1.00, codes (stale 7 × 80, locked 7 × 80, invalid 4 × 56 + 5 × 24); 41 lock setups (6+4+5+4+6+5+4+7) all rc 0; validate 0 × 8; cluster Wilson 8/8 lower 0.676 | 10, match |
| Table 5 and §5.5 | MGL 19/20, median 1.0, min 0.993; generated 2/24, median 0.954, min 0.938; all 21/44 (0.338-0.621); 23 non-identical; 2,521 lost, 0 added, all same-pitch overlap; 02_long_watch 16; B01 302, B17 245, B23 245, B04 210, B07 171 (the five largest generated losses); `mgl.decompile.overlap` counts in 23 message files sum to 2,521; re-run `.mgl` files byte-identical to `x5/` in 44/44 | 16, match |
| Table 6 and §5.6 | 7 metric rows × 6 cells (invariance triples, lower/n, mean change, r, Holm p, pass), zeros 5 for phrase development, 13/24 velocity moves, 79% lower | 44, match |
| §5.7 | median ND 8 (5-10); 0.680 (0.645-0.714); τ 0.422; 62% below 0.5 (0.624; posthoc 0.617); median ρ max abs 0.220, chord-tone vs groove -0.220; 190/240 progressive_trance; 0.70; null mean 0.700, 95% 0.663-0.737; P(null ≤ 0.680) = 0.145 (reported 0.15); floor 0.591; τ random-random 0.556, 40%; composite vs equal weights 0.467; CI -0.288 to -0.126; other intervals within -0.353 to 0.293 | 14, match |
| Conclusion | Qualitative restatements of X1, X2 (post hoc), X3, X4, X5, X6, X7, MG-286 | match the body; no new numbers |

Notes:
- The review's reproduction note gave P(null ≤ 0.68) = 0.14; the output file has 0.1454, so the manuscript's 0.15 is
  correct.
- §5.9 exploratory numbers (P1a, MG-286 real arms, MG-375, MG-607, 62.24 USD) were checked against `baseline.md`
  §4.3 and `docs/lab/p1/RESULTS.md` (not run1 outputs): match.
- No numeric mismatch was found, so no number in the manuscript was changed.

## 3. Citations (task b)

Method: a script listed every reference entry and searched the flattened body (Abstract to Artifact availability) for
"surname ... year"; a second pass listed every author-year token in the body. Each literature citation was then read
in context against its counted links (`claim-evidence-matrix.csv`, verdict `supports`, counted `True`) and the reason
wording in `evidence/literature/C*.json`.

- **Resolution:** 88 entries; 88 cited; 0 in-text author-year citations without an entry.
- **Compared systems (16):** ComposerX (Deng et al. 2024), ByteComposer (Liang et al. 2024), CoComposer (Xing, Plaat
  and van Stein 2025), Libretto (Xu 2026), SeraEdit (Gao 2026), MuseCoco (Lu et al. 2023), ChatMusician (Yuan et al.
  2024), IteraSong (Lu et al. 2026), Text2Score (Bhandari et al. 2026), WeaveMuse (Karystinaios 2025), DAWZY (Elkins
  et al. 2025), M6(GPT)3 (Poćwiardowski et al. 2025), MusicAgent (Yu et al. 2023), StruSpec (Ding 2026), Decomposer
  (Kim et al. 2026), Okuda and Jo (2023). Deng, Lu 2023 and Yuan are also counted links (C04-R1, C01-R1, C01-R2) and
  are cited for those reasons where used as literature.
- **Literature citations (72 entries):** every use backs a reason for which the work is a counted supporting link:
  C01-R1 (Lu 2023, von Rütte, Dai 2021), C01-R2 (Yuan, Poesia, Scholak), C01-R3 (Atil, Ouyang), C02-R1 (Wang, Zou),
  C02-R2 (Shih, Herremans and Chew 2019), C02-R3 (Dai 2020, Dai 2022, Naruse), C03-R1 (Fernández and Vico, Herremans
  2017), C03-R2 (Herremans and Chew, Wallis, Agres), C04-R1 (Deng, Qian, Dong), C04-R3 (Olausson, Du, Stechly), C05-R1
  (Yao, Gou, Schick), C05-R4 (Cemri, Zhang), C07-R1 (Kung, Berenson), C07-R2 (Pillai), C07-R3 (Gray), C07-R4 (Kung,
  Bernstein), C08-R4 (Foscarin, Hajic 2016, Mayer), C09-R1 (Haerder), C09-R2 (Maddox), C10-R1 (Kleppmann), C10-R2
  (Staab), C10-R3 (Greshake), C11-R1 (Liang 2023, Biderman; used only in Table 7 RQ11), C12-R1 (Kapoor), C12-R3
  (Birrell), C13-R1 (Yang and Lerch, Lerch), C13-R3 (Gao 2023, Jaques), C13-R4 (Agarwal, Sterne), C14-R1 (Freitas,
  Jaques), C14-R2 (Akhter, Freitas), C15-R1 (Yeh, Choi), C16-R3 (Gillick, Cancino-Chacón, Oore), C19-R2 (Yin,
  Malandrino, Velardo), C20-R1 (Trisovic, Pimentel, Samuel), C20-R3 (Dacrema, Melis, Musgrave), C20-R4 (Pineau, Raji).
- **Contrary ("but see"):** Tam et al. 2024 (C01-R2 contrary in `counterarguments.md`), Huang et al. 2024 (C04
  strongest counterargument), Hadjeres et al. 2017 (C03-R1 contrary).
- **Problems fixed:**
  1. §2.6: Hadjeres et al. (2017) was cited as second-hand evidence without a contrary marker (its counted links are
     C01-R4 and C15-R4, not C03-R1). Now "but see Hadjeres et al. (2017) ... this contrary evidence is second-hand".
  2. §2.4 (new text in this pass, taken from `novelty-matrix.md` §4.2): "perturbation testing of evaluation metrics
     is itself established ... (Yang and Lerch 2020; Lerch et al. 2025)" attached the two works to a statement outside
     their counted reason (C13-R1, "metrics capture selected constructs"). Rewritten so the citation backs only that
     reason; "not a new method" is now our own hedge without a citation.
- **Documented exception (unchanged, disclosed):** Allmendinger et al. 2022 is contrary evidence to C14-R2 in
  `counterarguments.md`, not a counted link, cited in §5.7 for the point it supports (review fix C7). Its entry and the
  reference preamble say so. Author decision whether to keep it.
- **Cosmetic, not changed:** the bibliography key for Hajic et al. 2016 is `jr2016further`.

## 4. Consistency (task c)

- **Abstract vs body vs conclusion:** every abstract bullet matches §5 (X1-X7) and the conclusion; the abstract's
  framing (no experiment includes an LLM; LLM behaviour only exploratory) matches §1, §4.3, §7.3 and §10. The
  abstract makes no novelty claim, so the narrowed contributions do not conflict with it.
- **Contributions vs §2, Table 1, §8, §9:** N = 16 used throughout; no remaining "eleven". The persistent-lock item is
  "design only" in contributions, Table 1 and §9.
- **experiments.md vs manuscript:** all numbers agree. One wording difference, not changed (experiments.md was out of
  scope): experiments.md X4 says the invalid types were "fixed from the validator code before the run", while
  manuscript §4.1 and deviation 8 say the harness that fixes them was committed after the run. Both can be true, but
  only the commit time is evidenced. Suggest aligning experiments.md to the manuscript wording.
- **Deviations count:** manuscript §4.5 says sixteen entries (1-7 during the runs, 8-16 after the review);
  `deviations.md` has entries 1-16. Match.
- **Ledger-free:** the manuscript contains no reference to `.autonomy/ledger.json`, the research `ledger.json` or task
  ledgers. Remaining internal identifiers are study names (MG-286, MG-287, MG-375, MG-607, P1a, EP-25) used as
  evidence labels, and the status line names RP-036 (to be removed with the other status text before submission).

## 5. Honesty scan (task d)

Terms searched: first, better, quality, improv, novel, listen, state of the art, outperform (body; reference titles
excluded).

| Term | Uses | Verdict |
|---|---|---|
| first | "first run", "first draft", "first analysis", "first lead track", "first attempt", "first-attempt success", "not claims to be first", §9 "Not 'first' anything" | All literal or negated; no priority claim |
| better | l.85 negated; §3.2 literature reason wording (C02-R1) and "not test whether LLM-written MGL is better"; §5.7 "no better and no worse than a random ranking", "does not show ... better music"; §9 negated | OK |
| quality | abstract and §1 "no claim about musical quality"; §3.7, §5.6, §5.8, §9 "not quality measures"; contributions and §2.4 "symbolic quality metrics" | **Changed** to "symbolic metrics ... used as quality diagnostics (not quality measures)" in contributions and §2.4 |
| improv | §9 "Not that tools improve outcomes" | OK |
| novel | contributions "Any novelty lies in the combination" | OK, hedged |
| listen | all state that no listening was done, or describe other systems' listening tests | OK |
| state of the art, outperform | none in the body | OK |

## 6. Adversarial review status (task e)

### Must-fix

| ID | Status | Where |
|---|---|---|
| M1 genre failure, "fully reads", 24 presets | Done | Abstract X2; §4.3 (19 of 24 progressive_trance); §5.2 post hoc genre; §5.6 MG-287 paragraph; §7.2; §8.2; deviations 6 and 12 |
| M2 X5 losses | Done, with a correction to the review: the losses are not silent. The decompiler emits `mgl.decompile.overlap` with exact counts (sum 2,521); the run log truncated it. All lost events are same-pitch overlaps; the engine-track explanation is withdrawn; MIDI re-import and tempo/metre maps disclosed as not run | Abstract X5; §5.5; §8.12; §10; deviation 14; future work 6 |
| M3 X7 interpretations | Done | Abstract X7; §5.7 post hoc references; §9; §10; deviation 16 |
| M4 X3 truncation | Done (post hoc integer levels, effect sizes, energy thresholds) | Abstract X3; §5.3; §7.4; §10; deviation 13; future work 5 |
| M5 X4 claim | Done by narrowing the claim (no AI actor, one principal, lock flag, 56/80 schema refusals, cluster bound 0.68); the adversarial cases were not run and are disclosed | Abstract X4; contributions; §5.4; §7.2; §8.5; §9; Table 1; deviations 7, 15; future work 4 |
| M6 title, framing, Table 1 | Done (title; contribution split design/tested; Table 1 columns redefined in this pass) | Title; abstract; contributions; §2.7 Table 1 |
| M7 novelty gaps | Done in this pass (SeraEdit via R1 manuscript and code; M6(GPT)3 and MusicAgent in full; music-language category searched, 3 works added) | §2; contributions; §9; references. Residual: version-of-record checks (future work 10) |
| M8 causal attribution | Done ("No ablation tested whether the plan/engine separation causes any of these results") | §10; §9 |

### Should-fix

| ID | Status | Where |
|---|---|---|
| S1 internal preregistration, X4 harness timing | Done | §4.1; deviation 8 |
| S2 deviations D1-D4, D7 | Done | §4.5 entries 8-16; §4.6 wording on logging |
| S3 accent alignment misassignment; null control; graded degradation | Partly: misassignment and "5 of 5; 2 misassigned; 1 unmeasurable" done; null-perturbation control and graded degradation not run, disclosed | Abstract X6; §5.6; §7.1; future work 7 |
| S4 correlation intervals | Done | §5.7 post hoc; §7.4 |
| S5 response magnitudes | Done | §5.3; §7.4 |
| S6 environment perturbation; fixture authorship | Partly: no perturbation run, stated explicitly; fixture authorship stated | §5.1; §4.3; future work 7 |
| S7 citation fixes C1-C9, C11 | Done (C1 moved to Table 7 RQ11; C2 hosted APIs; C3 PopMNet caveat; C4 Naruse alone; C5 split; C6 removed; C7 "consistent with"; C8 citation after the first clause; C9 now explicit "but see"; C11 "strong") | §2.2, §2.6, §3.2, §5.1, §5.6, §5.7, §5.8, §7.1, Table 7 |
| S8 metric count provenance in abstract | Done | Abstract l.19-20; §3.7; §8.9 |
| S9 "CoComposer's Table 2"; reconcile files | Done; `novelty-matrix.md` aligned in this pass | §2.2; §9; novelty-matrix §4.1 |
| S10 citation padding | Done (one citation per mechanism) | §3.4; §3.6 |
| S11 builds of exploratory runs; baseline note | Done; `baseline.md` §4.1 fixed in this pass | §5.9; baseline.md P1a row |
| S12 X2 design flaw | Done | §7.2 |
| S13 zero differences in Table 6 | Done | Table 6; §5.6 |
| S14 systems numbers | Partly: wall times reported; project sizes, memory and build time not measured, disclosed | §4.6; §8.13 |

## 7. Remaining author decisions (task f; not filled)

1. **Statement on AI assistance** (`## Statement on AI assistance`, placeholder). The review notes that fixtures,
   analysis and much of the text were produced by an AI research session (§4.3 already says the EP pilot plans were
   written by Claude Code). The wording must follow the target venue's policy.
2. **Repository URL** (header l.10 and Artifact availability: "[URL withheld for review]").
3. **Authors and affiliations** (header placeholder).
4. **Target venue** and its anonymisation rules (the status line, internal study IDs and file names may need removal).
5. **Release tag** is on hold (Artifact availability); whether to tag a release for the artifact is an owner decision.
6. **Allmendinger et al. 2022**: keep as a disclosed exception or drop the sentence.
7. **M6(GPT)3 citation year**: cited as 2025 (IEEE ICMEW) although the read version is arXiv v3 (first posted 2024);
   confirm against the IEEE version before submission.
8. **SeraEdit**: cited from the R1 manuscript; check the cited numbers against the SoftwareX version of record when
   it is reachable (future work 10).
9. **experiments.md X4 wording** ("fixed ... before the run") vs manuscript §4.1; align if experiments.md is shipped.
10. **Open experiments the review asked for** (not author decisions but open before a stronger claim): adversarial X4
    cases (stale-but-non-conflicting, lock clear plus edit, non-person `lock_change`, unlocked edits under locks,
    randomised order, AI actor); X6 null-perturbation control; X1 environment perturbations; X5 MIDI re-import.
11. **C13 and the combined thesis** (added 2026-12-03): C13 is open (RP-130, RP-150 wait on an OpenAlex search
    rerun), so the abstract and §1 thesis wording stay a draft until it closes.

## §3 recount 2026-12-03

Research lead, 2026-12-03 (later). The §3 citation check re-run on the current `manuscript.md` (after the
argument-node alignment, RP-002 T026/T060); §3 above is kept as history for commit aee01525. Offline, `python -I`.
Same method as §3: every reference entry was parsed (first-author surname, year, DOI/arXiv/URL); the flattened body
(Abstract up to References) was searched for "surname ... year"; a second pass listed every author-year token in the
body (HTML comments stripped) and checked it against the entries. Each entry was resolved to `bibliography.bib`
(DOI, arXiv eprint or URL, else bibkey surname+year checked by hand) and to `evidence/literature/*.json` work keys, and its counted
links were read from `claim-evidence-matrix.csv` (verdict `supports`, counted `True`; work key or bibkey). Uses were
mapped to reasons by the nearest `<!-- node: Cxx -->` markers and, where no marker was adjacent, by reading the
sentence against the reason wording.

- **Resolution:** 88 entries (84 at aee01525 plus M6(GPT)3, StruSpec, Okuda and Jo, Decomposer; MusicAgent entry
  reworded); 88 cited. **1 in-text author-year citation without an entry: Khatua et al. 2026** (§2.2, C04-R4; the
  work is in `bibliography.bib` as `Khatua2026cooperbench` and is a counted link, but the reference list has no
  entry). Add the entry.
- **Against bibliography.bib / lit:** 72 entries resolve to `bibliography.bib`; 11 resolve only to a `evidence/literature/*.json`
  work (Atil 2024, Du 2024, Ouyang 2025, Pillai 2014, Tam 2024, Velardo 2016, and the compared systems Liang 2024,
  Poćwiardowski 2025, Xing 2025, Xu 2026, Yu 2023); 5 resolve to neither and carry their disclosed identity note
  (Allmendinger 2022 from `counterarguments.md`; Elkins 2025, Karystinaios 2025, Kim 2026 (Decomposer), Okuda and
  Jo 2023 from `novelty-matrix.md`). Note: `Kim2026the` in the bib is a different work (HPCA 2026), not Decomposer.
- **Compared systems (16):** unchanged set (Deng, Liang 2024, Xing, Xu, Gao 2026, Lu 2023, Yuan, Lu 2026, Bhandari,
  Karystinaios, Elkins, Poćwiardowski, Yu, Ding, Kim 2026, Okuda and Jo). Deng, Lu 2023, Yuan, Bhandari, Ding, Gao
  2026 and Lu 2026 are also counted links.
- **Literature entries (72):** 63 used for a reason where the work is a counted supporting link; 3 contrary ("but
  see": Tam 2024, Huang 2024, Hadjeres 2017); 1 disclosed exception (Allmendinger 2022); **5 new problems** (below).
- **Per reason (counted uses):** C01-R1 (Lu 2023, von Rütte, Dai 2021), C01-R2 (Yuan, Poesia, Scholak), C01-R3
  (Lu 2023, Bhandari), C02-R1 (Wang, Zou), C02-R2 (Shih, Herremans and Chew 2019), C02-R3 (Dai 2020, Dai 2022,
  Naruse), C03-R1 (Fernández and Vico, Herremans 2017, Herremans and Chew), C03-R2 (Herremans and Chew, Wallis,
  Agres), C04-R1 (Deng, Qian, Dong), C04-R3 (Olausson, Stechly), C05-R1 (Yao, Gou, Schick), C05-R4 (Cemri, Zhang),
  C07-R1 (Kung, Berenson), C07-R2 (Haerder, Kung, Bernstein), C07-R3 (Gray), C08-R4 (Foscarin, Hajic 2016, Mayer),
  C09-R1 (Haerder), C09-R2 and C09-R3 (Maddox), C10-R1 (Kleppmann), C10-R2 (Staab), C10-R3 (Greshake), C11-R1
  (Liang 2023, Biderman), C12-R1 (Kapoor), C12-R3 (Birrell), C13-R1 (Yang and Lerch, Lerch), C13-R2 (Yang and Lerch),
  C13-R3 (Gao 2023, Jaques), C13-R4 (Agarwal, Sterne), C14-R1 (Freitas, Jaques), C14-R2 (Akhter, Freitas), C15-R1
  (Yeh, Choi), C16-R3 (Gillick, Cancino-Chacón, Oore), C19-R2 (Yin, Malandrino), C20-R1 (Trisovic, Pimentel,
  Samuel), C20-R3 (Dacrema, Melis, Musgrave), C20-R4 (Pineau, Raji). Not cited in the body although counted:
  C04-R4 (Khatua, see above).
- **Changes against §3:** C01-R3 lost Atil and Ouyang (moved to §5.1, see problems); C04-R3 lost Du; C19-R2 lost
  Velardo; Pillai (C07-R2 in §3) is no longer a counted link; Bernstein 1987 now backs C07-R2 (deferred update)
  instead of C07-R4; C12-R1 (Kapoor) and C13-R2 (Yang and Lerch) are now listed explicitly.
- **New problems (not fixed here; this pass edits only final-audit.md):**
  1. Atil et al. 2024 and Ouyang et al. 2025 (§5.1, C20 note on LLM run-to-run variation) are recorded only as
     contrary entries (Atil: C03-R4, C11-R4, C20-R1; Ouyang: C20-R1), not counted links, and are cited without a
     contrary marker.
  2. Du et al. 2024 (§2.2, critic sentence with Olausson and Stechly) is a contrary entry to C06-R3, not a counted
     link.
  3. Pillai et al. 2014 (§3.6, atomic commit "when correctly implemented") is a contrary entry to C07-R2, C09-R1 and
     C09-R2; the sentence uses it as a caveat, so mark it "but see" or as the disclosed contrary use.
  4. Velardo et al. 2016 (§9, similarity screening) is `partial` (not counted) for C19-R2.
  5. Khatua et al. 2026 has no reference entry (see Resolution).
- **Cosmetic, unchanged:** the bibliography key for Hajic et al. 2016 is still `jr2016further`.

### §3 recount follow-up 2026-12-03
All five citation-rule findings above are fixed in manuscript.md: Khatua 2026 reference entry added (89 entries); Atil/Ouyang, Du, Pillai and Velardo now cited with explicit contrary markers matching their lit entries.
