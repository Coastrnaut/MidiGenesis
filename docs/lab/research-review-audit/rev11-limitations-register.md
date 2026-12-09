# REV-11 limitations register (prepared before the results; outcome columns empty)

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
| E01 | MG-772 | check / none | K-INF | All engine fixtures + 24 songs x 3 seeds (census), 3 configurations | Same census; arm 3 covers mg_core except portable_math | V2:48 | | | |
| E02 | MG-783 | contrast / C02-R1 | K-SHR, K-COR, K-EXP | 24 briefs (S3), paired full vs flat | 24 pairs for HL shift; Wilcoxon uses the non-zero pairs only (both-zero pairs dropped) | DEV 23; V2:34, V2:58 | | | |
| E03 | MG-784 | contrast / C16-R1 | | 24 songs per parameter, 5 parameters | 24 per parameter; entry p is the largest of 5 | V2:38; DEV 2, 13 (background) | | | |
| E04 | MG-770 | contrast / C15-R2 | K-SHR, K-EXP, K-COR, K-TRC | 24 songs, 672 positives | 24 songs, 670 positives (2 refusals excluded); sensitivity over 672 | DEV 23, 26 (D2), 28; V2:12, V2:28, V2:55 | | | |
| E05 | MG-771 | contrast / C05-R2 | | 900 items; primary 600 invalid | 600 | none entry-specific | | | |
| E06 | MG-775 | contrast / C07-R3 | K-RUN | 300 pairs (150 per principal) | 300 | none entry-specific | | | |
| E07 | MG-774 | check / none | K-INF, K-NR, K-COR, K-TRC | Engine fixtures + R6-004 songs; secondary adds accepted recorded plans | Census; secondary on regenerated plans | DEV 14 (background), 23, 26 (D3) | | | |
| E08 | MG-773 | contrast / C09-R1 | | 1,000 kills | 1,000 | none entry-specific | | | |
| E09 | MG-780 | check / none | K-INF | 24 briefs x 20 seeds | 24 briefs | none entry-specific | | | |
| E10 | MG-781 | contrast / C13-R3 | K-SHR | 24 songs | Non-zero differences only (shares move in steps of 1/3) | none entry-specific | | | |
| E11 | MG-782 | census / none | K-INF, K-SHR | 48 pools of 32 | 48 pools; discordant count 0 by construction | V2:50 | | | |
| E13 | MG-778 | census / none | K-INF, K-COR, K-EXP, K-TRC, K-SHR | All recorded calls per source | Regenerated corpus; claude-tools arm seed 7 only | DEV 23, 25, 26 (D5); V2:58 | | | |
| E14 | MG-777 | check / none | K-INF | 21 cells | 21 (10 repeats each are a determinism check, not trials) | V2:22 | | | |
| E15 | MG-779 | check / none | K-INF, K-TRC | 24 briefs | 24 | DEV 26 (D7); V2:20, V2:21, V2:49 | | | |
| E17 | MG-785 | contrast / C17-R3 | K-SHR, K-NR, K-EXP, K-TRC | 24 songs | 24 (undefined boundaries count 0); n = 10 only on the no-sep/1 branch; defined-only secondary drops songs | DEV 26 (D8); V2:16, 17, 24, 25, 27, 30, 31, 32, 37, 41, 46 | | | |
| E26 | MG-825 | check / none | K-INF | Every content file of the bundle | Bundle of the entries that ran | none entry-specific | | | |
| E29 | MG-787 | contrast / C06-R1 | K-SHR, K-COR, K-RUN, K-EXP | 24 briefs | k = briefs with a non-constant O curve; non-zero pairs only; not testable if fewer than 5 | DEV 23; V2:23, V2:26, V2:52 | | | |
| E31 | MG-788 | contrast / C18-R2 | K-NR, K-SHR, K-EXP | 24 album briefs | Primary 0 (not_estimable: no `album links`); B-C degenerate by construction | DEV 17 (background), 30; V2:28 | | | |
| E32 | MG-792 | contrast / C18-R4 | K-NR, K-SHR, K-EXP, K-TRC | Part 1: 24 test songs, 240 positives, 200 negatives; part 2: 24 album briefs | Part 1 as registered, related pairs out of negatives (primary); part 2 0 (not run) | DEV 26 (D10), 27, 29, 30; V2:28, V2:54 | | | |
| E34 | MG-793 | by_construction / none | K-INF | 240 planted + 240 benign per mock arm | 240 + 240 | none entry-specific | | | |
| E35 | MG-794 | by_construction / none | K-INF, K-SHR | N tools x 200 inputs x 2 paths | Fuzzed (tool, path) cells only; others not_applicable or incomplete | V2:35 | | | |
| E36 | MG-797 | by_construction / none | K-INF | Up to 200 (role, script) cases | Up to 200 (3 seed repeats are not trials) | none entry-specific | | | |
| E39 | MG-822 | census / none | K-INF, K-SHR | Up to 216 specs per primary, 17 primaries | 8 of 17 primaries representable (frozen M-2); fewer if a source is not run | V2:45, V2:54 | | | |
| E41 | MG-798 | check / none | K-INF, K-QW, K-SHR | 24 songs x 3 seeds x relations + 1,000 generated cases per relation and class | Generated cases may stop at `--max-seconds` | none entry-specific | | | |
| E42 | MG-799 | check / none | K-INF | 24 briefs x 10 paraphrases | 24 briefs | DEV 6, 12 (background) | | | |
| E43 | MG-800 | contrast / C13-R1 | K-HLD, K-SHR | H: 12 holdout songs; M: 24 songs | 0. Not run, holdout sealed (owner OD-R8-1). | V2:42 | | | |
| E44 | MG-801 | census / none | K-INF, K-SHR, K-COR, K-TRC | 480 realisations in 24 song clusters | 24 clusters; distinct realisations may be fewer than 480 (fallback, duplicates) | DEV 23, 26 (D14); V2:43, 44, 47 | | | |
| E46 | MG-802 | census / none | K-INF, K-QW | 35 cells x 7 stages x 30 iterations | Same | none entry-specific | | | |
| E47 | MG-803 | contrast / C04-R3 | K-SHR, K-EXP | 24 songs, 288 pairs | Non-zero song differences only | DEV 31 | | | |
| E48 | MG-804 | check / none | K-INF, K-COR | 600 labelled statements; stored critiques n frozen at registration | Stage 2 on regenerated MG-642 items | DEV 23 | | | |
| E49 | MG-805 | check / none | K-INF, K-QW, K-SHR, K-EXP, K-TRC | 80,000 cases (4 x 20,000) | May stop at `--max-seconds` | DEV 26 (D16) | | | |
| E50 | MG-806 | contrast / C05-R3 | K-SHR, K-TRC | At least 25 codes; about 1,000 items x 4 arms | Reachable codes; fewer than 25 is not_estimable | DEV 26 (D17) | | | |
| E51 | MG-808 | check / none | K-INF, K-SHR, K-EXP, K-TRC | 10 rules, at least 200 positives and 200 hard negatives each | 9 registered rules + 1 added; a rule under 200/200 is `undetermined`; development split excluded | DEV 26 (D18); V2:15, 18, 19, 29 | | | |
| E52 | MG-809 | contrast / C01-R4 | K-NR, K-EXP, K-SHR | Primary 240 passages | 240; tritone case and `as` arm not run | V2:13, 14, 15, 33 | | | |
| E56 | MG-811 | reanalysis / none | K-INF, K-COR, K-EXP, K-SHR, K-TRC | 30 prompts per provider | Prompts present in the regenerated corpus; uneven Qwen seeds; tools arm seed 7 only | DEV 22, 23, 25, 26 (D20); V2:58 | | | |
| E57 | MG-812 | reanalysis / none | K-INF, K-COR, K-EXP, K-SHR, K-NR, K-TRC | 30 prompts per provider at seed 2026 | claude-tools arm has no seed 2026 cells after X38 | DEV 22, 23, 25, 26 (D21); V2:36, V2:58 | | | |
| E58 | MG-813 | reanalysis / none | K-INF, K-COR, K-EXP, K-SHR, K-TRC | 183 accepted plans (X8 count) | Accepted plans of the regenerated corpus, not 183 | DEV 22, 23, 25, 26 (D22); V2:58 | | | |
| E59 | MG-815 | contrast / C13-R1 | K-SHR, K-NR, K-COR | 24 songs vs 72 controls per generator | 24 vs 72; metric unknown after SMF import is not_estimable; prompt clusters as present | DEV 23; V2:39, V2:51 | | | |
| E60 | MG-816 | by_construction / none | K-INF | 120 planted cases in 8 workspaces | 120; 8 workspace clusters | DEV 15 (background) | | | |
| E63 | MG-817 | contrast / C01-R3 | K-HLD, K-SHR | Held-out 40, tuning 30 | 0. Not run, holdout sealed (owner OD-R8-1). | none entry-specific | | | |
| E64 | MG-818 | check / none | K-INF, K-SHR, K-EXP | 24 songs x 10 cells | 24 songs; format-loss metrics named and set apart | V2:40 | | | |
| E65 | MG-819 | check / none | K-INF | 23 presets x 24 briefs | Same | none entry-specific | | | |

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
  stratum on the regenerated corpus (DEV 23). The new runner is about 2.5x slower (E29 2574 s) (MAT:34).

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
- Quiet window with `--max-seconds` stops (MAT:82-83). If a stop cuts the generated cases, the stated bound loosens.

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
- n: 80,000 cases (REG:926). Quiet window with `--max-seconds` stops (MAT:83).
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
| X4 | The new runner (runner_slim) is about 2.5x slower; run folders were identical in the serial comparison. Round 8 item. | MAT:23, MAT:34, BRN:45 | E06, E29 named; all runner entries | |
| X5 | Arm C admitted on measured cost, not the per-cell worst case. Stage 2's n follows measured cost; results exploratory. | DEV 34 (origin/main:233) | RP-031 stage 1, paid supplement | |
| X6 | Per-request timeout 600 s and a 1.00 USD margin that can only lower stage 2's n. | DEV 32, DEV 33 | RP-031, paid supplement | |
| X7 | Quiet windows: E46 (process snapshots), E41 and E49 (`--max-seconds` stops). Every other entry records the active agent count, since Round 8 runs in parallel (OD-R8-16). Throttle signal above about 1.5x gate time. | MAT:80-86 | E41, E46, E49; all others for load | |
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
