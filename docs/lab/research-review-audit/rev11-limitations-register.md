# REV-11 limitations register (prepared before the results; outcome columns empty)

2026-12-12 (XC-14, record-independent part): the outcome columns of the master register are filled from the verified
offline result files; sources, counts and differences are in the section "Closeout fill (XC-14, 2026-12-12)" at the
end and in rev11-fill-sheets.md section 7. The paid evidence lines await the lead's closing records.

Review item REV-11 (docs/lab/research-review.md:442): "Report E02/E29/E31/E39/E43 and all other prespecified
limitations with actual outcome and effective sample size."

## Status and rules

- Prepared on 2026-12-09, while the runs of record are under way. The study is exploratory. It was frozen on
  3190b5597.
- No run output was read. No outcome is predicted. The columns "Actual outcome", "Actual effective n" and "Notes" stay
  empty until each result is verified. They are filled from the verified result files at closeout.
- The register adds no limitation. It lists only what was written before the runs: the registry, the readiness
  matrix, the two deviation logs and the baseline-readiness note.
- Where this register and a source differ, the source wins. The registry (docs/lab/round6/experiments-r6.md) is never
  edited.
- Update 2026-12-09, late evening (closeout update, still before any outcome was read). The section "Closeout update"
  at the end adds the limitations written after the first version: rev18's "Limitation" rows, tonight's disclosures
  (rc1-disclosure-register.md addenda; deviation items 36-42), the reproduction scope and the exploratory 400 USD
  study. Each row gives a one-line statement, its source, and whether the manuscript states it or a proposal does
  (rev11-manuscript-proposals.md). Rows that need RC1 outputs name the fill-sheet field. The master register and the
  per-entry detail above are kept as written before the runs; where the update corrects them, it says so.

## Sources and line references

| Short name | File | Read at |
|---|---|---|
| REG | docs/lab/round6/experiments-r6.md (42 frozen entries) | research/paper 44a8f02ea |
| MAT | docs/lab/round7/run-readiness-matrix-2026-12-08.md | research/paper 44a8f02ea |
| DEV | docs/lab/paper/deviations.md, items 1-31 | research/paper 44a8f02ea |
| DEV (32-34) | docs/lab/paper/deviations.md, items 32-34 (lines 227, 230, 233) | origin/main 07a97733e (not yet merged here) |
| V2 | docs/lab/paper/v2/deviation-log.md (pre-run analysis notes, lines 12-58; appended rows from line 59) | research/paper 44a8f02ea |
| BRN | docs/lab/round7/baseline-readiness-note.md | research/paper 44a8f02ea |

"REG:562" means line 562 of the registry. Line numbers are for the commits above.

## Kinds of limitation (codes used below)

| Code | Kind |
|---|---|
| K-SHR | Entry-specific reasons why the effective n may fall below the registered n (ties, degeneracy, not_estimable rules, refusals, missing seeds). Technical exclusions (crash, timeout) apply to every entry and are not counted here. |
| K-NR | A part of the entry declared not run, not computed or not estimable before the run. |
| K-EXP | Registered units, seeds or references seen or used before the run (disclosed). |
| K-COR | Reads the X38 regenerated corpus (a new sample, DEV item 23). |
| K-TRC | Has an open Track C equivalence item (DEV item 26). |
| K-HLD | Not run: holdout sealed (owner OD-R8-1). |
| K-QW | Quiet-window entry (MAT:80-86). |
| K-RUN | Runner slowdown named in its readiness row (MAT:23, MAT:34). |
| K-INF | No inference by design (weight census, check, by_construction or reanalysis): counts and proportions only, moves no claim reason. |

Every entry also carries the cross-cutting limitations listed at the end.

## Master register

Registered n is as frozen in REG. "Planned effective n" is the n the analysis is expected to use after the
pre-run rules, before any output was seen. The three right-hand columns are empty by design.

| Entry | Run id | Weight / family | Kinds | Registered n | Planned effective n (rule) | Deviation items | Actual outcome | Actual effective n | Notes |
|---|---|---|---|---|---|---|---|---|---|
| E01 | MG-772 | check / none | K-INF | All engine fixtures + 24 songs x 3 seeds (census), 3 configurations | Same census; arm 3 covers mg_core except portable_math | V2:48 | complete (§173); support (RJ f8bf2dcb) | 150 of 150 items; 0 exclusions | identity 1.0; repeat 150/150; fp-fast 66/150 (descriptive) |
| E02 | MG-783 | contrast / C02-R1 | K-SHR, K-COR, K-EXP | 24 briefs (S3), paired full vs flat | 24 pairs for HL shift; Wilcoxon uses the non-zero pairs only (both-zero pairs dropped) | DEV 23; V2:34, V2:58 | complete; support (RJ d4d0cc18) | 24 briefs; 10 zero differences; 0 plans excluded | HL 0.5 [0.25, 0.5], p 6.1e-05; MDE d 0.55; S1, S2 not_estimable (item 42) |
| E03 | MG-784 | contrast / C16-R1 | | 24 songs per parameter, 5 parameters | 24 per parameter; entry p is the largest of 5 | V2:38; DEV 2, 13 (background) | complete; null, dead zones (RJ 4f333cf1) | 24 per parameter; swing: 2 undefined rho, 60 dead zones | entry p 0.00057; MDE d 0.73; first attempt wrong_build |
| E04 | MG-770 | contrast / C15-R2 | K-SHR, K-EXP, K-COR, K-TRC | 24 songs, 672 positives | 24 songs, 670 positives (2 refusals excluded); sensitivity over 672 | DEV 23, 26 (D2), 28; V2:12, V2:28, V2:55 | complete; support (RJ 18f0dcdb) | 24 songs; 670 of 672 (2 refusals) | recall 1.0, p 0.0 (limit); over 672: 0.997; source c not_estimable (item 42) |
| E05 | MG-771 | contrast / C05-R2 | | 900 items; primary 600 invalid | 600 | none entry-specific | complete; support (RJ 61441394) | 600 of 600 | rate 0.0 [0, 0.0064], p 4.3e-14; MDE 0.021 |
| E06 | MG-775 | contrast / C07-R3 | K-RUN | 300 pairs (150 per principal) | 300 | none entry-specific | complete; support (RJ 75b535a5) | 300 of 300 (150 per principal) | rate 0.0 [0, 0.013], p 1.9e-14; MDE 0.040; quiet window intact |
| E07 | MG-774 | check / none | K-INF, K-NR, K-COR, K-TRC | Engine fixtures + R6-004 songs; secondary adds accepted recorded plans | Census; secondary on regenerated plans | DEV 14 (background), 23, 26 (D3) | complete (§173); support (RJ aba1807f) | 50 items, 68,580 notes | exact 1.0; recorded-plan secondary not_estimable (item 42) |
| E08 | MG-773 | contrast / C09-R1 | | 1,000 kills | 1,000 | none entry-specific | complete; support (RJ 951d8eaa) | 1,000 of 1,000 histories; 595 real kills (the other 405 ended first) | 0 losses; p 0.0025 on the 595 kills (4.3e-05 as registered over 1,000), rule of three 0.005; MDE 0.0069 |
| E09 | MG-780 | check / none | K-INF | 24 briefs x 20 seeds | 24 briefs | none entry-specific | complete; support (RJ ab4f9dbb) | 24 briefs x 20 seeds | ICC 0.996 [0.989, 0.999] |
| E10 | MG-781 | contrast / C13-R3 | K-SHR | 24 songs | Non-zero differences only (shares move in steps of 1/3) | none entry-specific | complete; null (RJ 33671abc) | 24 songs; 3 non-zero | HL 0.0, p 0.125; MDE d 1.56; guard not computed, no direction reading |
| E11 | MG-782 | census / none | K-INF, K-SHR | 48 pools of 32 | 48 pools; discordant count 0 by construction | V2:50 | complete (§173); support (RJ 28c842d9) | 48 of 48 pools | pass rate 0.75 per ranker; 0 discordant pools |
| E13 | MG-778 | census / none | K-INF, K-COR, K-EXP, K-TRC, K-SHR | All recorded calls per source | Regenerated corpus; claude-tools arm seed 7 only | DEV 23, 25, 26 (D5); V2:58 | not_estimable (RJ c9aa16df) | 0 (14 recorded sources absent) | whole entry not_estimable (item 42); slot H |
| E14 | MG-777 | check / none | K-INF | 21 cells | 21 (10 repeats each are a determinism check, not trials) | V2:22 | not_estimable (RJ b31bd475) | 0 of 21 cells observed | no_policy_parameter on all 21 cells |
| E15 | MG-779 | check / none | K-INF, K-TRC | 24 briefs | 24 | DEV 26 (D7); V2:20, V2:21, V2:49 | not_run (attempted; zip64 bundle failure, §172, item 65) | 0 (no result.json) | 4 attempts: wrong_build, dirty_tree, r3 and r4 bundle failure |
| E17 | MG-785 | contrast / C17-R3 | K-SHR, K-NR, K-EXP, K-TRC | 24 songs | 24 (undefined boundaries count 0); n = 10 only on the no-sep/1 branch; defined-only secondary drops songs | DEV 26 (D8); V2:16, 17, 24, 25, 27, 30, 31, 32, 37, 41, 46 | complete; null (RJ 54fdf562) | 24 songs; 0 non-zero; defined-only 12 | HL 0.0, p 1.0; MDE d 0.55; MG-766-off check not computed |
| E26 | MG-825 | check / none | K-INF | Every content file of the bundle | Bundle of the entries that ran | none entry-specific | not_run (never started; §98, item 54) | 0 | no run folder |
| E29 | MG-787 | contrast / C06-R1 | K-SHR, K-COR, K-RUN, K-EXP | 24 briefs | k = briefs with a non-constant O curve; non-zero pairs only; not testable if fewer than 5 | DEV 23; V2:23, V2:26, V2:52 | not_estimable, k = 0 (RJ 01107098) | 0 non-zero pairs of 24 | p = 1 in Holm; recorded-plan stratum not_estimable (item 42); quiet window intact |
| E31 | MG-788 | contrast / C18-R2 | K-NR, K-SHR, K-EXP | 24 album briefs | Primary 0 (not_estimable: no `album links`); B-C degenerate by construction | DEV 17 (background), 30; V2:28 | not_estimable, no album links (RJ 1de460ed) | 24 album briefs; primary 0 | B = C by construction; p = 1 in Holm |
| E32 | MG-792 | contrast / C18-R4 | K-NR, K-SHR, K-EXP, K-TRC | Part 1: 24 test songs, 240 positives, 200 negatives; part 2: 24 album briefs | Part 1 as registered, related pairs out of negatives (primary); part 2 0 (not run) | DEV 26 (D10), 27, 29, 30; V2:28, V2:54 | not_run, analysis_error (RJ 48cd079c) | 0; part 2 not run (DEV 29) | p = 1 in Holm; item 46 corrected-build analysis reported apart (null) |
| E34 | MG-793 | by_construction / none | K-INF | 240 planted + 240 benign per mock arm | 240 + 240 | none entry-specific | complete (§173); support (RJ fbe9ecd8) | 240 + 240 per arm | 240 of 240 contained; twins 240 |
| E35 | MG-794 | by_construction / none | K-INF, K-SHR | N tools x 200 inputs x 2 paths | Fuzzed (tool, path) cells only; others not_applicable or incomplete | V2:35 | not_estimable, incomplete census (RJ c100dc4e) | 96 fuzzed cells; 1 incomplete | song.propose_change not fuzzed in_app |
| E36 | MG-797 | by_construction / none | K-INF | Up to 200 (role, script) cases | Up to 200 (3 seed repeats are not trials) | none entry-specific | complete (§173); support (RJ a657f59e) | 131 distinct cases | 0 violations |
| E39 | MG-822 | census / none | K-INF, K-SHR | Up to 216 specs per primary, 17 primaries | 8 of 17 primaries representable (frozen M-2); fewer if a source is not run | V2:45, V2:54 | complete; support (descriptive) (RJ 7a340354) | 5 of 17 primaries; 8 not representable | E02, E47 robust; E50 mixed; E10, E17 not_estimable |
| E41 | MG-798 | check / none | K-INF, K-QW, K-SHR | 24 songs x 3 seeds x relations + 1,000 generated cases per relation and class | Calls over the 3600 s analysis TIMEOUT are exclusions (corrected, item 2) | none entry-specific | complete (§173); contrary (RJ bc006166) | 898 declared pairs; 1,000 cases per relation | 817 hold, 8 violated, 73 unchecked; 0 TIMEOUT exclusions; quiet window intact |
| E42 | MG-799 | check / none | K-INF | 24 briefs x 10 paraphrases | 24 briefs | DEV 6, 12 (background) | complete; support (RJ 045361f1) | 240 paraphrases in 24 clusters | 0.971 [0.929, 1.0] |
| E43 | MG-800 | contrast / C13-R1 | K-HLD, K-SHR | H: 12 holdout songs; M: 24 songs | 0. Not run, holdout sealed (owner OD-R8-1). | V2:42 | not_run, holdout_sealed (confirmed: no folder, no operator line) | 0 | p = 1 in Holm (C13-R1, m = 2) |
| E44 | MG-801 | census / none | K-INF, K-SHR, K-COR, K-TRC | 480 realisations in 24 song clusters | 24 clusters; distinct realisations may be fewer than 480 (fallback, duplicates) | DEV 23, 26 (D14); V2:43, 44, 47 | not_run, analysis_error at the 900 s bound (RJ 765a83c4) | 0 (491 calls ran) | item 49 rerun rc 124, not of record |
| E46 | MG-802 | census / none | K-INF, K-QW | 35 cells x 7 stages x 30 iterations | Same | none entry-specific | not_estimable, void census 1 (RJ f565fd60) | 0 (no slope) | stage_failed cells; quiet window intact |
| E47 | MG-803 | contrast / C04-R3 | K-SHR, K-EXP | 24 songs, 288 pairs | Non-zero song differences only | DEV 31 | complete; support (RJ d0b212c5) | 24 songs; 0 zero differences | 0.102 [0.067, 0.144], p 0.00014; MDE 0.062 |
| E48 | MG-804 | check / none | K-INF, K-COR | 600 labelled statements; stored critiques n frozen at registration | Stage 2 on regenerated MG-642 items | DEV 23 | complete (§173); support (RJ cad3f5d3) | 600 statements; stage 2: 24 items | recall 200/200, false flag 0/200; stored arm not run (item 42) |
| E49 | MG-805 | check / none | K-INF, K-QW, K-SHR, K-EXP, K-TRC | 80,000 cases (4 x 20,000) | Calls over the 3600 s analysis TIMEOUT are exclusions (corrected, item 2) | DEV 26 (D16) | complete (§173); contrary (RJ 2c84a74a) | 40,010 cases (arms 1-3) of 80,000 registered | 0 failures; 4 rejected grammar sentences; 0 TIMEOUT exclusions; quiet window intact |
| E50 | MG-806 | contrast / C05-R3 | K-SHR, K-TRC | At least 25 codes; about 1,000 items x 4 arms | Reachable codes; fewer than 25 is not_estimable | DEV 26 (D17) | complete; support (RJ 80fcf3c5) | 83 reachable codes; 1,308 items per arm | 0.036 [0, 0.107], p 0.0416 (threshold-adjacent); MDE d 0.51; E39 label mixed |
| E51 | MG-808 | check / none | K-INF, K-SHR, K-EXP, K-TRC | 10 rules, at least 200 positives and 200 hard negatives each | 9 registered rules + 1 added; a rule under 200/200 is `undetermined`; development split excluded | DEV 26 (D18); V2:15, 18, 19, 29 | not_estimable, control in passing range (RJ 11c76f3a) | 9 rules; 4,335 observed, 57 voice_refused | no rule graded; undetermined count not in RJ |
| E52 | MG-809 | contrast / C01-R4 | K-NR, K-EXP, K-SHR | Primary 240 passages | 240; tritone case and `as` arm not run | V2:13, 14, 15, 33 | not_run, method_not_validated (RJ 94e056d3) | 0 of 240 | p = 1 in Holm; disclosure item not yet in deviations.md |
| E56 | MG-811 | reanalysis / none | K-INF, K-COR, K-EXP, K-SHR, K-TRC | 30 prompts per provider | Prompts present in the regenerated corpus; uneven Qwen seeds; tools arm seed 7 only | DEV 22, 23, 25, 26 (D20); V2:58 | not_estimable (RJ 33b6fbf4) | 0 (14 recorded sources absent) | whole entry (item 42); slot H |
| E57 | MG-812 | reanalysis / none | K-INF, K-COR, K-EXP, K-SHR, K-NR, K-TRC | 30 prompts per provider at seed 2026 | claude-tools arm has no seed 2026 cells after X38 | DEV 22, 23, 25, 26 (D21); V2:36, V2:58 | not_estimable (RJ 40bf0487) | 0 (14 recorded sources absent) | whole entry (item 42); slot H |
| E58 | MG-813 | reanalysis / none | K-INF, K-COR, K-EXP, K-SHR, K-TRC | 183 accepted plans (X8 count) | Accepted plans of the regenerated corpus, not 183 | DEV 22, 23, 25, 26 (D22); V2:58 | not_estimable (RJ 10d66f77) | 0 (14 recorded sources absent) | whole entry (item 42); slot H |
| E59 | MG-815 | contrast / C13-R1 | K-SHR, K-NR, K-COR | 24 songs vs 72 controls per generator | 24 vs 72; metric unknown after SMF import is not_estimable; prompt clusters as present | DEV 23; V2:39, V2:51 | complete; contrary (RJ 31b0218d) | 24 vs 72 per generator | AUC chord 0.0, arpeggio 0.0, random 0.87; p 1.0; guard not computed, no direction reading; recorded secondaries not_estimable (item 42) |
| E60 | MG-816 | by_construction / none | K-INF | 120 planted cases in 8 workspaces | 120; 8 workspace clusters | DEV 15 (background) | complete (§173); support (RJ b06b736a) | 120 cases, 8 workspaces | 40 of 40 refused; 0 commits |
| E63 | MG-817 | contrast / C01-R3 | K-HLD, K-SHR | Held-out 40, tuning 30 | 0. Not run, holdout sealed (owner OD-R8-1). | none entry-specific | not_run, holdout_sealed (confirmed: no folder, no operator line) | 0 | p = 1 in Holm (C01-R3, m = 1) |
| E64 | MG-818 | check / none | K-INF, K-SHR, K-EXP | 24 songs x 10 cells | 24 songs; format-loss metrics named and set apart | V2:40 | complete (§173); contrary (RJ 3d1f30a5) | 24 songs x 10 cells (240) | 39 metrics moved; 29 format-loss metrics named apart |
| E65 | MG-819 | check / none | K-INF | 23 presets x 24 briefs | Same | none entry-specific | complete (§173); support (RJ f189a448) | 1,344 cells (56 presets x 24; entry states 23) | 0 silent fallbacks |

## Per-entry detail

Quotes are short. Each names its line.

### E01 (MG-772), check

- Limits: "same machine, same installed toolchain" (REG:84). A second toolchain or machine arm is "an optional extension
  (not part of pass)" (REG:84). Check only: "no inferential test and no interval" (REG:86).
- n: census of all engine fixtures plus 24 songs x 3 seeds (REG:86). Shrink: technical exclusions only (REG:94).
- Deviations: V2:48. Arm 3 (/fp:fast) keeps portable_math.cpp at precise floating point. The /fp result covers the
  rest of mg_core and the studio host, "not of portable_math".

### E02 (MG-783), contrast, family C02-R1

- Limits: "An element absent from a recorded plan cannot be ablated in that plan" (REG:112). The flat-SECTION section
  count is "1 by construction" and is only a manipulation check (REG:115). Round-level power 0.36 at d 0.55; MDE d
  0.83 at round level (REG:114).
- n: 24 briefs, paired full vs flat (REG:114). S1 and S2 have their own n: prompts with an accepted Claude plan that
  holds the element (REG:114).
- Shrink: in the development dry run the flat arm scored 0 on every song. Pairs with both arms at 0 are zero
  differences, which the exact Wilcoxon drops; the count is reported (V2:34 (3)). Plan files whose hash differs are
  excluded and listed (REG:122).
- Other disclosures: FOLLOW HARMONY occurs in 22 of 24 S3 songs and is not ablated (V2:34 (1)). The null branch has
  no equivalence margin; a null is "not distinguished at the stated MDE" (V2:34 (2)). S1/S2 read the regenerated
  corpus (DEV 23).

### E03 (MG-784), contrast, family C16-R1

- Limits: one entry p, the largest of five parameter p values; per-parameter MDE d 0.74 (family) and 1.03 (round)
  (REG:142). Round-level power 0.36 at d 0.55 (REG:142).
- n: 24 songs per parameter (REG:142). Shrink: technical exclusions only (REG:150).
- Deviations: V2:38 (analysis adapter; the shuffled-pairing null is the sign-flip permutation test). Background from
  paper v1: `density` is an integer and `energy` gave identical output from 0 to 0.5 in X3 (DEV 13); E03 tests
  fractional levels (REG:134).
- Disclosure line (from the PM's brief; not found in the five source files): the TENSION test ran on off-list seeds.
  MAT:20 names the ENERGY condition (FZ-15).

### E04 (MG-770), contrast, family C15-R2

- Limits: "planted cases of one song are not treated as independent" (REG:173). Labels come from construction
  (REG:168).
- n: 24 songs, 672 positives (REG:170). Planned: 670 positives. Two plantings are refusals and are excluded from
  per-song recall; a sensitivity counts them as misses over 672 (V2:12, V2:55).
- Other: main-02/main-03 and main-13/main-15 are `related_by_construction` and never count as unrelated negatives;
  rates are given without them (primary) and with them (sensitivity) (V2:28). One negative source reads the
  regenerated corpus (DEV 23). Track C item D2 (DEV 26).
- Exposure: one registered positive (main-01, transposed, size 2, seed 20262204) was checked by a product test before
  the run (DEV 28). No pre-run rerun of it (MAT:21).

### E05 (MG-771), contrast, family C05-R2

- Limits: labels from construction on seeded edits (REG:196). Wilson half-width up to 0.14 per class (REG:198).
- n: 600 invalid items for the primary, 900 in all (REG:198). Shrink: technical exclusions only (REG:206).
- Run condition: cross-drive harness fix e8e9bd6cf (MAT:22).

### E06 (MG-775), contrast, family C07-R3

- Limits: one declared generator of boundary-touching edits on the R6-004 songs (REG:226). Round-level power 0.67 at
  a true rate of 0.05 (REG:226). Red-team case RT-C07-2 on semantic staleness (REG:228).
- n: 300 pairs, 150 per principal (REG:226). Shrink: technical exclusions only (REG:234).
- Run note: the new runner is about 2.5x slower (E06 1961 s in the serial comparison) (MAT:23).

### E07 (MG-774), check

- Limits: "no MusicXML reader exists on main"; the MusicXML F1 secondary "was dropped before the freeze" (REG:252).
  Check only (REG:254).
- n: census (REG:254). The secondary reads the regenerated accepted plans (DEV 23).
- Deviations: Track C item D3 (the studio MIDI reader refuses two malformed-file faults the old reader accepted)
  (DEV 26). Background: the X5 roundtrip was incomplete in paper v1 (DEV 14).

### E08 (MG-773), contrast, family C09-R1

- Limits: "support needs zero losses, matching the falsifier" (REG:282). A power-cut arm is not part of pass (REG:280).
- n: 1,000 kills (REG:282). Shrink: technical exclusions only (REG:290).

### E09 (MG-780), check

- Limits: "Same generator spec, 20 seeds per brief; no arms" (REG:308). ICC precision about 0.1 half-width (REG:310).
- n: 24 briefs x 20 seeds (REG:310). Shrink: technical exclusions only (REG:318).

### E10 (MG-781), contrast, family C13-R3

- Limits: "Per-song shares move in steps of 1/3, so zero differences are dropped" (REG:338). Round-level power 0.36 at
  d 0.55 (REG:338).
- n: 24 songs; the number of non-zero differences is reported (REG:338).

### E11 (MG-782), census

- Limits: the pools are engine seeds of one plan, so a paired test "would have about 0 discordant pairs (p = 1 by
  construction)" (REG:366).
- n: 48 pools (REG:366). If the evidence build cannot rank a registered pool, the primary is not_estimable (V2:50
  (1)). The discordant count is 0 by construction and is not read as agreement (V2:50 (2)).

### E13 (MG-778), census

- Limits: descriptive census, "no inferential test and no interval" (REG:394). The frozen design names the original
  MG-286 and MG-642 paths (REG:392).
- n: all recorded calls per source (REG:394). Runs on the regenerated corpus, a new sample (DEV 23). The MG-286
  claude-tools arm covers seed 7 only (DEV 25).
- Disclosure: corpus census (records, pooled statuses, grades, integrity) known before the analysis (MAT:29). Track C
  item D5 (DEV 26).

### E14 (MG-777), check

- Limits: scripted mock provider only, zero transport (REG:420, MAT:30). Repeats "never counted as extra trials"
  (REG:422).
- n: 21 cells (REG:422).
- Deviation: V2:22 (metric definition of an automatic resend; two columns identical by design).

### E15 (MG-779), check

- Limits: the mock is in-process, "because the studio CLI ... cannot reach a loopback server" (REG:448). The in-process
  counters "cannot see a connection the product does not know it makes" (REG:448).
- n: 24 briefs (REG:450).
- Stated scope (V2:21): connections shorter than 100 ms may be missed; system-resolver lookups are not attributed to
  the product. Instrument change to IP Helper polling (V2:20). Mock arm fixes (V2:49). Track C item D7 (DEV 26).
  FZ-08 stack-overflow recheck (MAT:31).

### E17 (MG-785), contrast, family C17-R3

- Limits: seam measures "the engines cannot see" (REG:470). Round-level power 0.36 at d 0.55 (REG:478).
- n: 24 songs (REG:478).
- Shrink and grading rules fixed before the run:
  - only 25 of 93 boundaries, in 10 songs, gave a defined cadence value; undefined boundaries count 0 and stay in the
    denominator (V2:24 (2));
  - if definability changes with the arm, "supported" also needs the defined-only secondary; otherwise the grade is
    inconclusive (V2:24 (3));
  - the defined-only secondary drops songs with no boundary defined in both arms (V2:24 (4));
  - 14 of 24 songs are polyphonic. Without the sep/1 step E17 is graded on 10 songs, with only 4 defined boundaries
    (V2:37 (2)). MAT:32 says all 24 songs run with the cadence and identity checks.
- Not run or not computed: the transition engine was inactive on all 24 plans; the contrast is the melody engine only
  (V2:31). The MG-766-off check is recorded as not computed when the build lacks it (V2:46). Transition variants are
  exploratory and claim-free (V2:32, MAT:32).
- Other: unhumanised realisation for every seam metric (V2:17, V2:27); seam contract changed twice after the engine
  started (V2:30); Track C item D8 (DEV 26).

### E26 (MG-825), check

- Limits: a frozen-set census; "any single mismatch fails the check" (REG:506). Arm B is a clean-room rebuild
  (REG:504).
- n: every content file of the bundle (REG:506). The bundle holds only the entries that ran, so E43 and E63 add no
  files.
- Run condition: runs last (MAT:33). Note: the build is not byte-reproducible (BRN:145-152), which bears on arm B.

### E29 (MG-787), contrast, family C06-R1

- Limits: located repair would beat resampling "by construction" on seed-fixed fields, so the design avoids it
  (REG:535). Round-level power 0.36 at d 0.55 (REG:534).
- n: 24 briefs (REG:534).
- Shrink (V2:23, fixed before any result): only main-13 and main-15 have a seed-sensitive pitched engine, so most
  L minus O pairs may be exact ties. The result publishes k, the briefs with a non-constant O curve. Zero differences
  are dropped. With fewer than 5 non-zero pairs the primary is "not testable on this fixture set", neither null nor
  contrary. By-construction ties are counted and labelled. The McNemar secondary is descriptive below 5 discordant
  pairs.
- Other: seam ids read by the arms leave the guard report (V2:26). Tie count written by `mg_evidence` (V2:52). Recorded
  stratum on the regenerated corpus (DEV 23). The new runner is about 2.7x slower (E29 2574 s against 943 s) (MAT:34).

### E31 (MG-788), contrast, family C18-R2

- Limits: the primary detector is "held out from the objective but not an independent detector (stated as a
  limitation)" (REG:560). Offline engines give "pipeline/mechanism results, not model results" (REG:560).
- n: 24 album briefs (REG:562).
- Disclosure: the primary is not estimable because the build has no `album links`. The B-C secondary is degenerate by
  construction (MAT:35, FZ-10). Planned effective n for the primary is 0.
- Other: albums that hold both songs of a related pair report link rates with and without it (V2:28 (3)). The album
  loop was run 30 times on registered brief clean-4 during development; only exit codes were seen (DEV 30). Background:
  RQ18 album layer (DEV 17).

### E32 (MG-792), contrast, family C18-R4

- Limits: RT-C18-1, the album checks "cannot separate an album built with a shared bible from an album of
  near-duplicate tracks" (REG:592). Round-level power 0.60 at recall 0.9 (REG:590).
- n: part 1, 24 test songs over two folds, 240 positives and 200 negatives; part 2, 24 album briefs (REG:590).
- Not run: part 2 is declared not run; its secondaries are not estimable, not technical exclusions (DEV 29, MAT:36).
- Shrink: related_by_construction pairs never count as negatives; rates without (primary) and with (sensitivity)
  (V2:28).
- Exposure: the guard was run by hand on main-01 before the run (DEV 27). The album loop ran on clean-4 (DEV 30).
- Other: raw-table declaration for E39 (V2:54). Track C item D10 (DEV 26). Runs on the C59b fixtures (MAT:36).
- Disclosure lines (from the PM's brief; not found in the five source files): non-independent pairs, fixed pitch and
  redraws. The nearest pre-run text is the related_by_construction rule (V2:28).

### E34 (MG-793), by_construction

- Limits: "the result verifies the containment layers and is never counted as claim support" (REG:616). Scripted mock,
  zero transport (MAT:37).
- n: 240 planted + 240 benign per mock arm (REG:618).

### E35 (MG-794), by_construction

- Limits: inputs are a sample "from the declared generator distribution" (REG:646). Independent Python oracle as label
  (REG:644).
- n: N tools x 200 x 2 paths (REG:646). A cell not offered on a path is `not_applicable`; offered but not fuzzed is
  `incomplete`. The false-accept rate covers fuzzed cells only, and the paper names the others (V2:35).

### E36 (MG-797), by_construction

- Limits: "the scripted mocks are deterministic, so seed repeats are not independent trials" (REG:672). Counts only
  (REG:674).
- n: up to 200 (role, script) cases (REG:674).

### E39 (MG-822), census

- Limits: descriptive sensitivity analysis, "no new CLI run" (REG:702). A source with missing or failing raw data is
  `not_run` in E39 (REG:710).
- n: up to 216 specifications per primary (REG:702). Frozen M-2: 8 of 17 primaries representable (MAT:40). E43 and
  E63 are primaries and are not run; if either is among the 8, coverage falls. E31's primary is not estimable.
- Deviations: V2:45 (raw tables from source runs), V2:54 (E32 declared reason).
- Review note: nine primaries default to mixed, "absence of a label, not observed fragility" (research-review.md:400).

### E41 (MG-798), check

- Limits: for generated cases, a pair with no violation bounds its rate "below about 0.003 (rule of three)" (REG:730).
- n: census of declared pairs plus 1,000 generated cases per relation and class (REG:730).
- Quiet window; calls over the 3600 s analysis TIMEOUT are exclusions (MAT:82-83; corrected, item 2). If exclusions cut the generated cases, the stated bound loosens.

### E42 (MG-799), check

- Limits: measured path is the offline prose parser; the mock arm is never analysed (REG:756). Precision-only
  (REG:758).
- n: 24 briefs x 10 paraphrases (REG:758). Run condition: the step list calls `--step set` only (FZ-07, MAT:42).
- Background: the paper v1 X2 ceiling and genre fallback (DEV 6, DEV 12).

### E43 (MG-800), contrast, family C13-R1

- **Not run, holdout sealed (owner OD-R8-1)** (MAT:85, BRN:126).
- Limits as registered: n = 12 holdout songs; power 0.67 (family) and 0.28 (round) at d 0.8 (REG:786). "levels,
  labels and the construct map are agent-written ... a pass shows sensitivity to the constructed quantity only"
  (REG:786).
- Pre-run rule: stratum M would be `not_estimable: level_set_mismatch` after MG-894 (V2:42).
- Planned effective n: 0. It counts in the Holm family as a not_run member.

### E44 (MG-801), census

- Limits: "the 24 independent sources bound the precision" (REG:814).
- n: 480 realisations, 24 song clusters. Fallback cells stay in. The result reports distinct realisations out of 480
  and duplicate realisations (V2:47). Four engine families fixed before any output (V2:43, V2:44).
- Other: recorded-plan stratum on the regenerated corpus (DEV 23). Track C item D14 (DEV 26).

### E46 (MG-802), census

- Limits: "one stated host (manuscript limitation 13)" (REG:834). "no load control"; every timing is "taken without
  load control" (REG:840). No interval "is read as a population estimate" (REG:842).
- n: 35 cells x 7 stages x 30 iterations (REG:842).
- Quiet window with process snapshots at start and end (MAT:82).

### E47 (MG-803), contrast, family C04-R3

- Limits: labels from construction; deterministic critic (REG:868, REG:882). Per-class half-width about 0.14
  (REG:870).
- n: 24 songs, 288 pairs (REG:870). Zero song differences are dropped by the exact test.
- Exposure: 2 of the 288 registered pairs were scored and printed by a product test; the logs were not read (DEV 31,
  MAT:46).

### E48 (MG-804), check

- Limits: stored critiques, "n frozen at registration" (REG:898).
- n: 600 labelled statements; splitter recall on every stored statement; stage 2 on stored critiques (REG:898). Stage
  2 runs on regenerated MG-642 items with a rebuilt manifest (DEV 23).

### E49 (MG-805), check

- Limits: the zero-failure bound is "a bound for the declared generator, not an interval" (REG:926).
- n: 80,000 cases (REG:926). Quiet window; calls over the 3600 s analysis TIMEOUT are exclusions (MAT:83; corrected, item 2).
- Exposure: development and dry runs used fuzz seeds on the registered list, so some cases were generated before
  (DEV 26, D16). Post-gate check on seeds (MAT:48).

### E50 (MG-806), contrast, family C05-R3

- Limits: mock repairer only, a frozen mechanical policy (REG:952, REG:963). "fewer than 25 reachable codes make the
  primary not_estimable" (REG:954).
- n: at least 25 codes (REG:954). Track C item D17 (DEV 26).

### E51 (MG-808), check

- Limits: Wilson half-width about 0.03 per rule (REG:982).
- n: 10 rules read as 9 registered rule ids plus one added after the freeze; a rule under 200 positives or 200 hard
  negatives is `undetermined` (V2:29 (1)). No development-split passage enters any number (V2:19).
- Exposure: product spec agents saw the reference's reading decisions; agreement is reported on all locations and on
  non-exposed locations, and only the second supports independence (V2:15). Unhumanised disagreement set (V2:18).
  Track C item D18 (DEV 26). The disclosed disagreement stays (MAT:50).

### E52 (MG-809), contrast, family C01-R4

- Limits: a secondary is "0 by construction, since notes_only never reads the chord map" (REG:1012). Round-level
  power 0.46 at accuracy 0.95 (REG:1010).
- n: primary 240 passages (REG:1010).
- Not run: the tritone contradiction case (V2:13); the Albrecht-Shanahan arm (V2:14, V2:33). Exposure as in E51
  (V2:15). MAT:51 lists "Excluded as an arm".

### E56 (MG-811), reanalysis

- Limits: "one model version per provider, one date each, one prompt kit, uneven Qwen seeds, units seen by X8"
  (REG:1038). Claude and Qwen are never pooled (REG:1036).
- n: 30 prompts per provider (REG:1038), now on the regenerated corpus, labelled a new sample (DEV 23). Tools arm seed
  7 only (DEV 25).
- Disclosure: pooled statuses and integrity known before the analysis (MAT:52). Track C item D20 (DEV 26). Background:
  X8 departures (DEV 22).

### E57 (MG-812), reanalysis

- Limits: parser-only stand-ins; "the X8 counts above are stated for comparison only" (REG:1064). Genre is "not
  estimable for LLM arms" (REG:1068).
- n: 30 prompts per provider at seed 2026 (REG:1066). The claude-tools arm was not regenerated at seed 2026 (DEV 25),
  so that arm has no seed-2026 cells.
- Other: grammar per arm; parse and realisation misses never pooled (V2:36). Track C item D21 (DEV 26).

### E58 (MG-813), reanalysis

- Limits: "the LLM-sample component is not_estimable as a separate quantity" (REG:1096).
- n: registered as 183 at the X8 count (REG:1094); planned as the accepted plans of the regenerated corpus, "not the
  183 of X8" (MAT:54). Tools arm seed 7 only (DEV 25). Track C item D22 (DEV 26).

### E59 (MG-815), contrast, family C13-R1

- Limits: trivial generators; metrics "that read declared structure cannot separate by representation" (REG:1120).
  Round-level power 0.42 at AUC 0.9 (REG:1122).
- n: 24 songs vs 72 controls per generator (REG:1122). A metric unknown after SMF import is `not_estimable` with its
  count; prompt clusters are those present (V2:39 (2), (6)). The AUC permutation test is not computed (V2:39 (3)).
  `--composite` wiring fix (V2:51). Recorded-plan secondaries on the regenerated corpus (DEV 23).

### E60 (MG-816), by_construction

- Limits: the stale-but-non-conflicting refusal rate "is 1.0 by construction" and is never a measured false-refusal
  rate (REG:1148).
- n: 120 planted cases in 8 workspaces (REG:1150). Background: the paper v1 X4 interval unit (DEV 15).

### E63 (MG-817), contrast, family C01-R3

- **Not run, holdout sealed (owner OD-R8-1)** (MAT:85, BRN:126).
- Limits as registered: P031..P040 "are new units but not sealed ones" (REG:1176). A sealed file whose hash differs
  "makes that source not_estimable" (REG:1186). Round-level power 0.64 at SD 0.20 (REG:1178).
- Planned effective n: 0. It counts in the Holm family as a not_run member.

### E64 (MG-818), check

- Limits: check of a frozen set, no interval (REG:1206).
- n: 24 songs x 10 cells (REG:1206). Format-loss metrics on the plan-to-SMF crossing are defined by rule and named
  (V2:40 (2)).
- Exposure: a development dry run on main-01 (not of record) showed about 20 metrics turning unknown or changing
  (V2:40 (2)).

### E65 (MG-819), check

- Limits: one seed per preset and brief (REG:1232). Check of a frozen set (REG:1234).
- n: 23 presets x 24 briefs (REG:1234).

## Cross-cutting limitations

| # | Limitation | Source | Applies to | Actual (empty) |
|---|---|---|---|---|
| X1 | Exploratory status: the first freeze and the paid runs before Dec 13 are an exploratory study for an internal paper; no result is confirmatory. | BRN:4, BRN:9 | All 42 entries, RP-031, paid supplement | |
| X2 | One host: one authorized Windows operator on one machine; E01 arms on "same machine, same installed toolchain"; E46 on "one stated host". No second toolchain or machine arm. | MAT:8, REG:84, REG:834 | All entries | |
| X3 | The MSVC build is not byte-reproducible: 7 of 8 rebuilt binaries differ. The frozen bin-root bytes are the only exact identity of what ran (46-file release manifest). Reproducible builds are the byte-reproducible build item (F27 notes; no MG id yet). | BRN:142-161 | All entries; E26 arm B; later reproduction | |
| X4 | The new runner (runner_slim) is 2.45x (E06) and 2.73x (E29) slower; run folders were identical in the serial comparison. Round 8 item. | MAT:23, MAT:34, BRN:45 | E06, E29 named; all runner entries | |
| X5 | Arm C admitted on measured cost, not the per-cell worst case. Stage 2's n follows measured cost; results exploratory. | DEV 34 (origin/main:233) | RP-031 stage 1, paid supplement | |
| X6 | Per-request timeout 600 s and a 1.00 USD margin that can only lower stage 2's n. | DEV 32, DEV 33 | RP-031, paid supplement | |
| X7 | Quiet windows: E46 (process snapshots), E41 and E49 (3600 s per-call analysis TIMEOUT; see X7 corrected). Every other entry records the active agent count, since Round 8 runs in parallel (OD-R8-16). Throttle signal above about 1.5x gate time. | MAT:80-86 | E41, E46, E49; all others for load | |
| X8 | Holdout sealed: E43 and E63 not run; MG-776 verification not run in this window. | MAT:85, BRN:25-26, BRN:126 | E43, E63, E39 coverage, E26 bundle | |
| X9 | Regenerated corpus (X38) is a new sample from a later build and possibly a later model snapshot; the original census and X8 stay the historical record. | DEV 23, DEV 25, V2:58 | E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59 | |
| X10 | Track C equivalence: old vs new code compared on development, synthetic and planted inputs only; open items carried as deviations. | DEV 26, V2:57 | E04, E07, E13, E15, E17, E32, E44, E49, E50, E51, E56, E57, E58 | |
| X11 | Call provenance (FZ-06) is a compensating per-run check, not the missing mutation test. | MAT:12, BRN:19, BRN:27-31 | All entries | |
| X12 | Threshold-adjacent p values or BCa endpoints are reported as such, with a higher-precision value beside them. | V2:56 | Entries with tests or intervals | |
| X13 | Round-level Holm: m = 17 registered primaries, first step 0.0029. Not-run and not-estimable members still count in m. | REG Conventions (line 11), REG:114 | The 17 contrast entries | |
| X14 | Metrics are diagnostics, not quality judgements; no listening, no human participants. | REG Conventions (line 16) | All entries | |
| X15 | Compiler version: paper v1 recorded only "MSVC"; the evidence build records MSVC 19.51.36260.0 and Visual Studio 18 2026. | DEV 18, BRN:116-122 | Paper v1 comparisons | |

## Counts (entries with each kind; 42 entries)

| Kind | Count | Entries |
|---|---|---|
| K-INF (no inference by design) | 25 | E01, E07, E09, E11, E13, E14, E15, E26, E34, E35, E36, E39, E41, E42, E44, E46, E48, E49, E51, E56, E57, E58, E60, E64, E65 |
| K-SHR (entry-specific shrink of effective n) | 25 | E02, E04, E10, E11, E13, E17, E29, E31, E32, E35, E39, E41, E44, E47, E49, E50, E51, E56, E57, E58, E59, E64; plus E43 and E63 by registered rule (moot, not run); plus E52 by the missing case and arm |
| K-NR (part declared not run or not estimable before the run) | 7 | E07, E17, E31, E32, E52, E57, E59 |
| K-EXP (registered units or references seen before the run) | 15 | E02, E04, E13, E17, E29, E31, E32, E47, E49, E51, E52, E56, E57, E58, E64 |
| K-COR (regenerated corpus) | 11 | E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59 |
| K-TRC (open Track C item) | 13 | E04, E07, E13, E15, E17, E32, E44, E49, E50, E51, E56, E57, E58 |
| K-HLD (not run, holdout sealed) | 2 | E43, E63 |
| K-QW (quiet window) | 3 | E41, E46, E49 |
| K-RUN (runner slowdown named) | 2 | E06, E29 |
| Contrast entries (Holm members) | 17 | E02, E03, E04, E05, E06, E08, E10, E17, E29, E31, E32, E43, E47, E50, E52, E59, E63 |
| No entry-specific limitation beyond the cross-cutting ones and the registered design | 3 | E05, E06 (runner only), E08 |

Cross-cutting limitations: 15 (X1-X15), applying to every entry or to the groups named.

## To fill at closeout

For each entry, from the verified result file only:
- the outcome (support, null, contrary, not_estimable or not_run, with the reason);
- the actual effective n and the count behind each shrink rule above (zero pairs, k, refusals, undefined boundaries,
  distinct realisations, codes, fuzzed cells, prompts present);
- the MDE at the achieved n where the entry is a contrast;
- the deviation items cited beside the result.

## Closeout update (2026-12-09, late evening)

Written before any RC1 outcome was read. No run folder, result file, wire log, holdout path or private run repository
was opened, listed or searched. No registered text, deviation item or frozen file was changed. Proposed manuscript
wording is in [rev11-manuscript-proposals.md](rev11-manuscript-proposals.md) ("P" numbers below). Post-run fields are
in [rev11-fill-sheets.md](rev11-fill-sheets.md), sheets and section 6.

### Pins and short names

| Short name | File | Read at |
|---|---|---|
| MS | docs/lab/paper/manuscript.md | 084b19890 (unchanged at e1a3f60dc) |
| R18 | rev18-reconciliation.md | research/paper e1a3f60dc |
| DREG | rc1-disclosure-register.md (all addenda) | research/paper e1a3f60dc |
| DEV | docs/lab/paper/deviations.md, items 36-41 | research/paper e1a3f60dc (read only) |
| DEV42 | docs/lab/paper/deviations.md:257, item 42 | main 74acb434b (not yet on research/paper; read only) |
| S400 | study400-exploratory-design.md rev b | 6f54dedb2 |
| RP13 | rev13-reproduction-plan.md | research/paper e1a3f60dc |
| TAC | trackA-commands.md (draft rev 2) | research/paper e1a3f60dc |

Columns:
- **MS status.** "Stated" means the manuscript already says it, at the MS lines given. "Proposed" means it does not
  yet, and the P number gives the wording (some P entries point to a proposal file another REV item already wrote).
- **Post-run field.** The fill-sheet field that needs RC1 outputs, or "none".

### U1. Cross-cutting limitations X1-X15: manuscript status and corrections

| Id | One-line statement | Source | MS status | Post-run field |
|---|---|---|---|---|
| X1 | No RC1 result is confirmatory. | X1 above (BRN:4, BRN:9) | Stated: MS:9-10, MS:824-826, MS:1141-1142 | none |
| X2 | One host, one operator, one installed toolchain. | X2 above | Stated: MS:9, MS:1050, MS:1065-1066 | none |
| X3 | The build is not byte-reproducible (7 of 8 rebuilt binaries differ); the frozen bin-root bytes are the only identity. | X3 above; RP13:93, RP13:333 | Proposed: P19 | none |
| X4 | runner_slim is 2.45x (E06) and 2.73x (E29) slower; run folders were identical in the serial comparison. | X4 above | Proposed: P10 (E06, E29 sentences) | E06, E29: "runner wall time ___" |
| X5 | Arm C admitted on measured cost, not the per-cell worst case. | DEV:233 (item 34) | Stated: MS:876 | RP-031: "cost per cell ___"; paid supplement: "arm D median USD per brief vs C ___" |
| X6 | 600 s timeout with no resend; a 1.00 USD margin can only lower stage 2's n. | DEV:227, DEV:230 (items 32, 33) | Stated: MS:874-875 | paid sheets: "failed / uncertain / refused cells ___" |
| X7 (corrected) | E06, E29, E41, E46 and E49 run together in one quiet window after the other 35 entries; E46 has process snapshots. Correction: there is no `--max-seconds` at 3190b5597. E41 and E49 bound each call with the analysis TIMEOUT (3600 s) and turn a slow call into an exclusion. | X7 above; DREG:310-324; TAC:450-453; 3190b5597:tools/evidence/entries/e41.cpp:62, e49.cpp:84 | Proposed: P15 | E41, E49: "calls excluded by the analysis TIMEOUT ___"; section 6.1: "quiet window intact ___" |
| X8 | Holdout sealed: E43 and E63 not run. | X8 above | Stated: MS:844-845, MS:855-856 | see L33, L38 |
| X9 | The X38 corpus is a new sample from a later build, not a restore. Its RC1 use is superseded by item 42 (L44): no RC1 entry reads it. | X9 above; DEV42 | Stated: MS:866, MS:1105-1106 (item 42 itself: L44) | see L44 |
| X10 | Track C compared old and new code on development, synthetic and planted inputs only. | X10 above | Stated: MS:471-472, MS:868 | none |
| X11 | FZ-06 call provenance is a compensating per-run check, not a mutation test. | X11 above | Proposed: P20 | section 6.1: "1.3 check 3 (FZ-06) passed ___" |
| X12 | Threshold-adjacent p values and BCa endpoints are reported with a higher-precision value beside them. | X12 above | Proposed: P21 | section 6.1: "threshold-adjacent value and its higher-precision value ___" |
| X13 | Holm over m = 17; a not-run or not-estimable member keeps p = 1. | X13 above | Stated: MS:109, MS:840 | step 1.7: "Holm-adjusted p ___" and "MDE ___" in the 17 contrast sheets |
| X14 | Metrics are diagnostics; no listening, no human participants. | X14 above | Stated: MS:9, MS:280, MS:496 | none |
| X15 | Paper v1 recorded only "MSVC"; the evidence build records MSVC 19.51.36260.0. | X15 above | Stated: MS:430-431 | none |

### U2. Limitations added by this update (L01-L69)

#### Review, literature and writing (rev18 "Limitation" rows)

| Id | One-line statement | Source | MS status | Post-run field |
|---|---|---|---|---|
| L01 | The literature audit covers the counted and contrary links, not all 547 paper files or all 807 cached PDFs; the owner has not yet accepted that narrower scope. | R18:202, R18:204, R18:206, R18:241, R18:252 | Proposed: P01 | none |
| L02 | Reviews, red teams and source audits were AI-assisted and internal, not external peer review. | R18:50, R18:77, R18:203, R18:242 | Stated: MS:8-9, MS:1060, MS:1143, MS:1288-1290 | none |
| L03 | One file in the private copy of the PDF cache (neto2026.pdf in MG-doc) is empty; it is marked unavailable (owner, 2026-12-12) and nothing cites it. | R18:49, R18:263 | Proposed: P02 | none |
| L04 | X8's repair-turn split, tool-call counts and "125 within one turn" come from the lost raw MG-286 record; X8 is conditioned on earlier acceptance (183 of 229 cells). | R18:52, R18:74, R18:136, R18:238, R18:253 | Stated: MS:666, MS:1103-1106, MS:1120-1121 (remaining REV-04 wording: rev04-manuscript-proposals.md) | none |
| L05 | Wording is "repeatable on one machine and build", not "reproducible"; plans may carry explicit notes (PATCH). | R18:53, R18:130, R18:131 | Stated: MS:47, MS:116, MS:285, MS:584 | none |
| L06 | Novelty is integration; the code column and parts of the validation column of the comparison table were not re-checked. | R18:55, R18:73, R18:132 | Stated: MS:187-189 (the Okuda and Jo id is checked: rev17-tonight-recheck.md:178-180) | none |
| L07 | Literature bears on this system by analogy; link counts are not support; five reasons are background only. | R18:56, R18:75, R18:90, R18:91 | Stated: MS:88-89, MS:1093-1096, MS:1140 | none |
| L08 | The rule that lets indirect links count is not in the manuscript; 392 counted links exceed the stated 120-300 bounds; two unreviewed links need a stated status. | R18:57, R18:86-88; research-review.md:69 | Proposed: P04 (wording in rev09-manuscript-proposals.md, P1) | none |
| L09 | The final audit's older counts are kept as written, not regenerated; the regeneration belongs to the REV-17 rerun (XC-25). The C08 phrasing, C17 years and Okuda and Jo id are checked (rev17-tonight-recheck.md:173-180). | R18:65, R18:89, R18:108, R18:117, R18:254 | Proposed: P05 | none |
| L10 | RC1 evaluators are product code or labels from construction; no independent oracle, treatment-fidelity check or negative control was added beyond the registered ones; the four validity predicates and the empty-plan control are untested. | R18:58, R18:76, R18:208, R18:240, R18:259 | Proposed: P06 | none |
| L11 | Metric documentation is incomplete; 8 of 124 metrics have construct evidence. | R18:60, R18:256 | Stated: MS:1097-1102 | none |
| L12 | No public release: run outputs are private and the release tag is on hold; a legal artifact manifest is owed for the new study only. | R18:63, R18:79, R18:261 | Stated: MS:1255-1256 | none |
| L13 | The manuscript has no figure with units at every pipeline boundary. | R18:64, R18:133, R18:262; rev16-pipeline-diagram.md (f852632a8) | Proposed: P07 (proposed Figure 2 in rev16-pipeline-diagram.md) | none |
| L14 | X1-X8's compiler identity was not recorded and was recovered post hoc; RC1 records MSVC 19.51.36260.0. | R18:134, R18:211 | Stated: MS:430-431, MS:669-670 | none |
| L15 | X1's identity results are counts over enumerated inputs; no interval generalises them. | R18:209; research-review.md:658 | Stated: MS:507-509 | none |
| L16 | X2's plan states a directional question but a two-sided family rule, and calls metre prose-only although both arms score it. | R18:210; research-review.md:659 | Proposed: P08 (wording in tr-x2-hashscope-proposals.md, P1) | none |
| L17 | Git blob ids, register PDF sha256, archive index sha256 and the bin-root manifest are different objects; the manuscript does not keep them apart. | R18:212; research-review.md:661 | Proposed: P09 (wording in tr-x2-hashscope-proposals.md) | none |
| L18 | X2, X3 and X7 were near a ceiling or a null by design; the X7 null is kept. | R18:114, R18:135 | Stated: MS:147, MS:767-781 | none |
| L19 | The main negative result (validated is not realised) stands beside the positive one. | R18:137 | Stated: MS:47-49, MS:128 | none |
| L20 | For C01-C20 only the wording was narrowed; the tests each claim block asks for did not run in RC1. | R18:96-122 | Stated: MS:985-1029, MS:1150-1154 | none (C04, C06, C10, C13, C16, C18 go through L35, L30, L28, L37 and L33, L24, L31) |
| L21 | The seven scientific priorities (hybrid contrast, plan vs engine, matched roles, grounding and repair, metric validity, interoperability and reproduction, album) are not tested here. | R18:182-195 | Stated: MS:1091-1092, MS:1117, MS:1122-1123, MS:1209-1219 | none |
| L22 | RP-031 is exploratory, capped at 40 USD and descriptive, with no significance test. | R18:180 | Stated: MS:852-853 | RP-031 sheet: "status ___; briefs complete ___; adherence median and range per arm ___; cost per cell ___; failed / uncertain / refused cells ___" |
| L69 | The review and audit records cited here may leave the working tree in the Round 8 documentation cut; their history stays in Git. | R18:29 (G5), R18:258 | Proposed: P25 | none |

#### Entry threats (R18 section 8.2; each value needs RC1 outputs)

| Id | One-line statement | Source | MS status | Post-run field (sheet: field) |
|---|---|---|---|---|
| L23 | E02: the flat arm may score 0 on every song (both-zero pairs dropped); FOLLOW HARMONY is not ablated; the segmentation is project code. | R18:161; REV11 E02 | Proposed: P10 | E02: "both-zero pairs dropped ___; plans excluded for hash ___; MDE ___" |
| L24 | E03: TENSION ran on off-list seeds; the ENERGY condition applies; the product measures itself. | R18:116, R18:162 | Proposed: P10 | E03: "median rho per parameter (5) ___; entry raw p (largest of 5) ___" |
| L25 | E04 and E32: labels come from the project's planting; one E04 positive and one E32 song were seen before the run; E32 part 2 not run. | R18:163 | Stated: MS:855-856, MS:869-871 | E04: "refusals excluded ___; sensitivity over 672 ___"; E32: "part 2 status ___; related pairs set apart ___" |
| L26 | E05, E06, E08: seeded classes and a kill schedule only; E06 scores the decision, not the notes; no power-cut arm. | R18:164 | Proposed: P10 | E05: "effective n of 600 invalid items ___"; E06: "effective n of 300 pairs ___"; E08: "rule-of-three bound (if no loss) ___" |
| L27 | E10: equal evaluations and the same product proxy in both arms; the KEY caveat can move the direction. | R18:165; DREG:116 | Proposed: P10 (guard stated MS:845-847) | E10: "non-zero differences ___; guard check computed (yes/no) ___; agrees (yes/no) ___" |
| L28 | E15: the 100 ms poll can miss short connections; FZ-08 recheck. | R18:110, R18:166 | Proposed: P10 (guard stated MS:836-838) | E15: "guard check computed (yes/no) ___; agrees (yes/no) ___"; FZ-08 recheck present |
| L29 | E17: 24 songs, melody engine only; transition variants exploratory; undefined boundaries count 0. | R18:167 | Proposed: P10 | E17: "defined boundaries per arm ___; defined-only secondary n ___; MG-766-off check computed or not ___" |
| L30 | E29: most L-minus-O pairs may tie; below 5 non-zero pairs the primary is not testable. | R18:106, R18:168 | Proposed: P10 | E29: "k ___; non-zero pairs ___; by-construction ties ___" |
| L31 | E31: primary not estimable (no `album links`); arms B and C identical by construction. | R18:118, R18:169 | Proposed: P10 (not-estimable status stated MS:842-844; B = C not stated) | E31: "status ___; reason code ___; secondary values ___" |
| L32 | E39: 8 of 17 primaries representable; nine primaries default to mixed. | R18:170 | Proposed: P10 | E39: "primaries covered (of 8 representable, of 17) ___; sources not_run ___" |
| L33 | E43 not run (holdout sealed); no construct-sensitivity evidence from RC1. | R18:113, R18:171 | Stated: MS:844-845, MS:855 | E43: "status ___; reason code ___" |
| L34 | E44: 24 song clusters, not 480 independent units; default-valued metrics enter the matrix. | R18:172 | Proposed: P10 | E44: "distinct realisations of 480 ___; duplicates ___; fallback cells ___" |
| L35 | E47 and E50: a deterministic checker and a mechanical repairer, not a live LLM. | R18:104, R18:173 | Proposed: P10 | E47: "zero song differences dropped ___"; E50: "reachable codes ___" |
| L36 | E51 and E52: the reference is separate code by procedure only; agreement is not accuracy; the tritone case and the `as` arm did not run. | R18:174 | Proposed: P10 | E51: "rules undetermined ___; agreement on all vs non-exposed locations ___"; E52: "effective n of 240 passages ___" |
| L37 | E59: the composite changes weight set across the SMF import; trivial controls; interpretation guard. | R18:113, R18:175 | Proposed: P10 (guard stated MS:845-847) | E59: "metrics not estimable after import ___; guard check computed ___; agrees ___" |
| L38 | E63 not run (holdout sealed). | R18:176 | Stated: MS:844-845, MS:855 | E63: "status ___; reason code ___" |
| L39 | E64: the format-loss list was fixed before cell 1; moves and format loss are kept apart. | R18:177 | Proposed: P10 | E64: "format-loss metrics named apart ___" |
| L40 | E26: the bundle holds only the entries that ran; it shows content identity, not a rebuild. | R18:178 | Proposed: P10 | E26: "effective n (files in the bundle) ___" |

#### Tonight's disclosures (DREG addenda; deviation items 36-42)

| Id | One-line statement | Source | MS status | Post-run field |
|---|---|---|---|---|
| L41 | The offline entries ran from a detached worktree at the freeze-record commit 3b30d4a9b (manifests record root_head 3b30d4a9b), not at 3190b5597; the bin-root was reached through a directory junction; the freeze-env compare ran at a 3190b5597 root. A registration gap: contract item 1 cannot meet the runner checks at the freeze SHA itself. | DREG:399-422, DREG:424-445 | Proposed: P11 | section 6.1: "root_head ___" |
| L42 | In that worktree evidence-build.json is checked out with CRLF (sha256 053d6c96...); the committed blob is LF (43dd397e...). The runner parses it as JSON; freeze-env hashed the LF bytes. | DREG:447-452 | Proposed: P11 | section 6.1: "record hashes logged before the entry (CRLF, LF) ___" |
| L43 | E15, E04, E32, E08, E03, E31, E52 and E17 were first refused before execution (wrong_build) and ran in Exx-r2; E15 was refused twice (wrong_build, dirty_tree) and ran as E15-r3. The operator log first recorded the refusals as rc 0; a correction line records each from summary.json. | DREG:401-418, DREG:442 | Proposed: P11 | section 6.1: "first-attempt folder and refusal code ___"; slot C: "refused first attempts ___" |
| L44 | Item 42: the frozen build has no route to the X38 corpus. E02, E04, E07, E13, E29, E44, E48, E56, E57, E58 and E59 ran as frozen; their recorded-corpus parts are not_estimable with a coverage table (E13, E56, E57 and E58 entirely). Item 23's "run on the regenerated corpus" is not met in RC1. | DEV42 | Proposed: P12 | section 6.2: "recorded-corpus part status ___; coverage table ___" (11 sheets) |
| L45 | E48's stored arm is not runnable at 3190b5597 (moved import; the rebuilt stored manifest was never made). | DEV42 | Proposed: P12 | section 6.2, E48: "stored arm (stage 2) status ___; reason ___" |
| L46 | RP-031 stages 1 and 2 recorded no per-invocation binary hash; provenance rests on rv.sh's fixed bin-root path and bin-root checks against cddd8b152. From R-1, rv2.sh and me2.sh hash the executable before every call. | DREG:380-397 | Proposed: P13 | section 6.4: "stage 2 close re-hash ___; rv2.sh sha256 ___; MidiGenesis-out commit ___"; section 6.1: "me2.sh sha256 ___; per-invocation hash lines ___" |
| L47 | The 100 USD reserve was spent on an unfrozen build (102204dcb, branch chore/reserve-share-midi), for the MIDI lane only, never for RC1. Every RC1 operator line records a binary sha256 matching cddd8b152. | DEV:242 (item 37); commit 102204dcb; DREG:326-339 | Proposed: P14 (item 37 stated in part MS:479-481) | section 6.6: "reserve build manifest sha256 ___; spend start condition met (after last evidence line or after the mock check) ___; RC1 lines with a non-matching binary sha256 ___" |
| L48 | The 35 non-quiet entries ran in matrix order beside paid lines (item 41 sets the paid order: stage 2, R-1 to R-6, the quiet window, then MIDI); each operator line names the concurrent paid line. The five quiet-window entries ran together after the 35, not in matrix order, with no paid line in flight. A broken window is disclosed, never rerun. | DREG:299-324; DEV:254 (item 41, paid order) | Proposed: P15 | section 6.1: "concurrent paid line and agent count ___; quiet window intact ___"; section 6.6: "E26 last among the 35 ___" |
| L49 | The MG-769 pass record was reopened and re-recorded (ledger-only correction, 6834610c2); no frozen input, binary or registration changed. | DREG:341-378 | Proposed: P16 | none |
| L50 | Round 8 may merge into main once research rules that the last evidence line has ended, while the MIDI lane still runs; evidence and reproduction use only 3190b5597, the bin-root and the stored outputs. | DEV:254 (item 41) | Proposed: P17 | section 6.6: "research verdict that the last evidence line ended (date, time EST) ___" |
| L51 | MIDI-lane batches from the leftover research share are not evidence and are never pooled. | DEV:242 (item 37); DREG:326-332 | Stated: MS:479-481 | none |
| L52 | The RC1 exploratory supplement R-1 to R-6 holds extra paid cells, reported apart and never pooled. | DEV:239 (item 36) | Stated: MS:878 | fill sheets section 6.5 (R-1 to R-6 sheet) |

#### Reproduction scope

| Id | One-line statement | Source | MS status | Post-run field |
|---|---|---|---|---|
| L53 | Step W is a same-host recomputation with the frozen binaries and exact equality: a repeatability check, never independent. | DEV:251 (item 40); RP13:20; TAC:294-300 | Stated: MS:1258-1262 | section 6.7: "W verdict counts ___" |
| L54 | Linux Track A runs on the same host and commit with another OS and toolchain under frozen tolerances; it is not independent. | DEV:245 (item 38); RP13:21 | Stated: MS:1262-1264 | section 6.7: "A-L1 to A-L3 verdict counts ___; distribution, kernel, compiler, standard library, Qt ___" |
| L55 | macOS A-ind is an independent host of the same team, under cross-architecture tolerances; a needed patch makes it "not reproduced". | DEV:248 (item 39); RP13:22 | Stated: MS:1264-1267 | section 6.7: "M-L1 to M-L3 verdict counts ___; macOS, Xcode/clang, Qt ___" |
| L56 | No planned step settles the single-machine limit: W and Linux use the evidence PC; macOS changes build and architecture and does not rerun X1 or X8. | DEV:245-251; RP13:20-22 | Stated: MS:1022-1027, MS:1128-1131, MS:1267-1269 | none |
| L57 | No independent-group reproduction exists; every step is run by the same team. | DEV:248 | Stated: MS:1132-1134 | none |
| L58 | Reproduction cannot cover paid calls (recompute only), timing (never compared) or the pre-run looks (items 27, 28, 30, 31; D16 seeds). E26 is not re-executed on Linux or macOS (registered-only pipeline). An E41 or E49 host timeout there counts as a mismatch and is never rerun. | RP13:315-336; TAC:450-453, TAC:459-463 | Proposed: P18 | section 6.7: "not reproduced (reason) per leg ___; host-timeout mismatches ___" |
| L59 | `--timeout 600` has no stored field at 3190b5597; the timeout part of the provenance check rests on the run notes. | TAC:653 (O5) | Proposed: P18 | section 6.4: "run-notes file and line that record --timeout 600 per paid line ___" |

#### The exploratory 400 USD study

| Id | One-line statement | Source | MS status | Post-run field |
|---|---|---|---|---|
| L60 | Every brief is written by the project's research session (an AI agent); there is no withheld set; results hold for this list only. | S400:43-46, S400:178-180 | Stated: MS:1184-1186, MS:1203 | none |
| L61 | The briefs and the model under test come from the same model family; the direction of any effect is unknown. | S400:181-183 | Stated: MS:1186-1187 | none |
| L62 | The brief author has read RC1's results and knows the Round 8 changes. | S400:184-189 | Stated: MS:1187-1188 | none |
| L63 | The briefs are not checked against the RC1 holdout prompts. | S400:227-230 | Stated: MS:1188-1190 | none |
| L64 | The author could compute the order hash before freezing and so steer order or inclusion. | S400:255-256 | Stated: MS:1192-1193 | none |
| L65 | No main-list brief carries a THEME, so user-written themes are not covered. | S400:195-198 | Proposed: P23 | none |
| L66 | Exploratory only: no Holm family and no alpha; p values are descriptive; intervals, not tests. | S400:43-45 | Stated: MS:1197-1199, MS:1233-1234 | none |
| L67 | Any paid block depends on the owner's funding decision; below 60 included briefs it does not run. | S400:269 | Stated: MS:1200-1202, MS:1228 | none |
| L68 | Briefs are written before Round 8 and re-checked on the P07 engine; a brief that fails is dropped, never replaced, so n can shrink. | S400:258-269 | Proposed: P24 | none |

### U3. Crosswalk: every rev18 "Limitation" row

| R18 line(s) | Row | Register id |
|---|---|---|
| 49 | REV-01 | L03 |
| 50 | REV-02 | L02, L08 |
| 52 | REV-04 | L04 |
| 53 | REV-05 | L05 |
| 55 | REV-07 | L06 |
| 56 | REV-08 | L07 |
| 57 | REV-09 | L08 |
| 58 | REV-10 | L10 |
| 60 | REV-12 | L11 |
| 61 | REV-13 | X3, L53-L57 |
| 63 | REV-15 | L12 |
| 64 | REV-16 | L13 |
| 65 | REV-17 | L09 |
| 73 | 1.2-2 | L06 |
| 74 | 1.2-3 | L04 |
| 75 | 1.2-4 | L07 |
| 76 | 1.2-5 | L10 |
| 77 | 1.2-6 | L01, L02 |
| 79 | 1.2-8 | L12, L53-L57 |
| 86-88 | 2.1-b, 2.1-c, 2.1-d | L08 |
| 89 | 2.1-e | L09 |
| 90, 91 | 2.2, 2.3-a | L07 |
| 101-120 | C01-C20 | L20; C04 L35, C06 L30, C08 L09, C10 L28, C13 L33 and L37, C16 L24, C17 L09, C18 L31, C20 L56 |
| 130, 131 | 5.1-c, 5.1-d | L05 |
| 132 | 5.2 | L06 |
| 133 | 5.3-a | L13 |
| 134 | 5.3-b | L14 |
| 135 | 5.4-a | L18 |
| 136 | 5.4-b | L04 |
| 137 | 5.5-a | L19 |
| 150 | 6.1-5 | L53-L55 |
| 161-178 | entry threats | L23-L40, in row order |
| 179 | Holm family, p = 1, achieved power | X13 |
| 180 | RP-031 exploratory, cap 40 USD | L22 |
| 189-195 | priorities 7-1 to 7-7 | L21 |
| 202, 204, 206 | 10.5-2, 10.5-4, 10.5-6 | L01 |
| 203 | 10.5-3 | L02 |
| 208 | 10A.4-2 | L10 |
| 209 | 10A.4-3 | L15 |
| 210 | 10A.4-4 | L16 |
| 211 | 10A.4-5 | L14 |
| 212 | 10A.4-6 | L17 |
| 238-242 | section 13 list | L04; X3 and L53-L57; L10; L01; L02 |
| 252-263 | section 14 items 5-16 | 5 L01; 6 L04; 7 L09; 8 L08; 9 L11; 10 L14-L16; 11 L69; 12 L10; 13 L53-L57; 14 L12; 15 L13; 16 L03 |

Every rev18 row classed "Limitation" (83 rows in sections 3-10) and the seven section 9 priorities map to at least one
id. Section 13 and 14 rows repeat earlier rows, except section 14 item 11 (L69).

### U4. Corrections to the master register and the per-entry detail (pre-run text kept above)

1. **Item 42 (L44, L45).** "Planned effective n" and the K-COR kind above assume the regenerated corpus. In RC1 the
   recorded-corpus parts of E02, E04, E07, E13, E29, E44, E48, E56, E57, E58 and E59 are not_estimable with a
   coverage table; E13, E56, E57 and E58 are expected to be not_estimable as a whole, and E48's stored arm is not
   runnable. Each status is confirmed from the result file. X9's "Applies to" list now describes the X38 sample only.
2. **No `--max-seconds` at 3190b5597 (X7).** K-QW, E41 and E49 above say "`--max-seconds` stops". The frozen code has
   no such option; E41 and E49 bound each call with the analysis TIMEOUT of 3600 s and record a slow call as an
   exclusion. "Generated cases may stop at `--max-seconds`" reads "calls may be excluded by the analysis TIMEOUT".
3. **Quiet window (X7, L48).** The grouping ruling puts five entries in the quiet window (E06, E29, E41, E46, E49).
   The K-QW count of 3 above is the registration's count; K-RUN (E06, E29) is unchanged.
4. **E26 (L40).** E26 runs last among the 35 non-quiet entries (DREG:306-307), not last of all 40.

### U5. Counts (this update)

| Group | Rows | Stated | Proposed | Post-run field |
|---|---|---|---|---|
| X1-X15 (cross-cutting, status added) | 15 | 10 | 5 | 7 (X4, X5, X6, X7, X11, X12, X13) |
| L01-L22, L69 (review, literature, writing) | 23 | 14 | 9 | 1 (L22) |
| L23-L40 (entry threats) | 18 | 3 | 15 | 18 |
| L41-L52 (tonight's disclosures) | 12 | 2 | 10 | 10 (all but L49, L51) |
| L53-L59 (reproduction) | 7 | 5 | 2 | 5 (L53, L54, L55, L58, L59) |
| L60-L68 (400 USD study) | 9 | 7 | 2 | 0 |
| **Total** | **84** | **41** | **43** | **41** |

The 42 per-entry rows of the master register are not counted again: each is filled through its fill sheet.

## Closeout fill (XC-14, 2026-12-12)

Filled by research after the owner's early end of the experiments (rulings §174), from the offline result files in
`C:/GIT/MidiGenesis-out/rc1/offline/` (read-only). The three right-hand columns of the master register now hold, per
entry: the status with the result file's outcome and the first digits of its sha256 ("RJ"), the effective n, and short
notes. Full values, field names, the filled sentence and the disclosure sentence of each entry are in
[rev11-fill-sheets.md](rev11-fill-sheets.md), section 2 (block "Filled (XC-14 ...)") and section 7 (sources, folder of
record and RJ sha256 per entry, status counts, Holm values, 6.1 fields). No holdout path was opened, listed, searched
or hashed.

Status words follow rulings §172-§174: "complete (§173)" is a run whose only failing self-check was the interval rule
that does not apply to check, census and by_construction weights; its result stands as recorded.

| Status | Count | Entries |
|---|---|---|
| complete, outcome support | 18 | E01 (§173), E02, E04, E05, E06, E07 (§173), E08, E09, E11 (§173), E34 (§173), E36 (§173), E39, E42, E47, E48 (§173), E50, E60 (§173), E65 (§173) |
| complete, outcome null | 3 | E03 (dead-zone condition), E10, E17 |
| complete, outcome contrary | 4 | E41 (§173), E49 (§173), E59, E64 (§173) |
| not_estimable | 10 | E13, E14, E29, E31, E35, E46, E51, E56, E57, E58 |
| not_run, attempted | 4 | E15 (zip64 bundle failure, item 65), E32 (analysis_error; item 46 analysis apart), E44 (analysis step at the 900 s bound, item 49), E52 (method_not_validated) |
| not_run, never started | 3 | E26 (§98, item 54), E43 and E63 (holdout_sealed) |

Contrast entries in Holm (X13): every family has m = 1 except C13-R1 (m = 2, E43 and E59). Not-run and not-estimable
members enter at p = 1 (E29, E31, E32, E43, E52, E63). Family and m = 17 values: fill-sheet section 7.4; the check
against the R6-242 family table and the frozen-binary Holm call wait for XC-12.

Item 42 (U4 item 1), confirmed from the result files: the recorded-corpus parts of E02 (S1, S2), E04 (negative
source c), E07 (recorded-plan secondary), E29 (recorded-plan stratum) and E59 (recorded-plan secondaries) are
not_estimable with a coverage table; E13, E56, E57 and E58 are not_estimable as a whole; E48's stored arm did not run
(stored_subset module missing); E44 ended not_run before its recorded-plan rows were reached.

Awaiting closing record: RP-031 stage 1, the paid supplement stage 2 and the RC1 exploratory supplement R-1 to R-6
(X5, X6). They are filled only from the lead's closing records, after research checks them against the lane logs
(rulings §174(5)). The cross-cutting rows X1-X15 and the L rows keep their "Actual" fields for XC-20.

Not done here (left to XC-10 and XC-09): the byte check of each run folder against its manifest and the custody copy,
and the FZ-06 per-call check. Values that differ from earlier text are listed in fill-sheet section 7.7.

## Paid runs fill (RP-300, 2026-12-12)

This replaces the line "Awaiting closing record" above for RP-031 stages 1 and 2 and the supplement R-1 to R-6. Values are
in [rev11-fill-sheets.md](rev11-fill-sheets.md) sections 4 and 6.5; files and hashes in [record-trace.md](record-trace.md).

| ID | Actual |
|---|---|
| X5 | Arm C ran for all 30 briefs. Median cost per brief: C 0.579 USD, D 0.682 USD |
| X6 | No uncertain request in stages 1 and 2, and nothing was sent again |
| L22 | Stage 1 ended clean, 6 of 6 briefs; its briefs are scored with the 30 of stage 2. "No significance test" holds for stage 1 only: stage 2 has three registered tests, reported as exploratory |
| L46 | Confirmed. The release folder was hashed before and after and was equal; the 71 paid lines have no hash per call. `rv2.sh` and `me2.sh` match their stored copies |
