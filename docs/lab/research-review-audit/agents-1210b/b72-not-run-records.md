# b72. Not-run and not-estimable records for the paper and technical report (draft, outcome-blind)

Doc-only research agent, 2026-12-10. Drafted from the rulings and the disclosure register only. No result file, result
field, cells status, role-result token or analysis output was read. No path naming the holdout was opened, listed or
searched. Nothing was built, run, spent or committed; no existing file was edited. For the research lead to rule on.

## 0. Sources and tags

| Tag | Source |
|---|---|
| RUL | `docs/lab/research-review-audit/rulings-2026-12-10.md` (§55 not read) |
| REG | `docs/lab/research-review-audit/rc1-disclosure-register.md` |
| EXP | `docs/lab/round6/experiments-r6.md` (frozen entry text, read only) |
| MAT | `docs/lab/round7/run-readiness-matrix-2026-12-08.md` (lines 35, 43, 57, 64-65, 85) |
| DEV | `docs/lab/paper/deviations.md` (items 27, 29, 30 on research/paper; item 46 on main ca639d7ac) |
| DR | `docs/lab/paper/v2/decision-rules.md` rows O-5 (not_estimable) and O-6 (not_run), RL-1 |
| b33, b38, b40, b51, b60 | `agents-1210b/` drafts: E31 notes, E31 paper impact, reuse classes A-D, results skeleton (templates V-NR/V-NE, L-NR, slot H), discussion draft |

## 1. Rules every record follows

1. **Not evaluated is not refuted.** A not_run or not_estimable entry gives no evidence for or against its claim
   reason. The paper never writes "null", "not distinguished", "no effect" or "0" for it (DR O-5, O-6; b60 §"What the
   paper must not say" item 1; RUL §46 for E31's "no source" cells).
2. **Holm (RUL §60 U-1).** In its **family** Holm (registry `multiplicity_registry.json`), the entry enters with
   p = 1, so its family-adjusted p is 1. The entry sentence states the family and its m. At **round level** (RL-1,
   Holm across all 17 registered primaries, m = 17) it also enters at p = 1, sorts last and stays in m: it raises no
   other member's adjusted p by its value; it only keeps m at 17 (b38 §1; same mechanism for E31, E43, E52, E63 and
   E32's frozen line). The m = 17 value appears only in the round-level count line.
3. **Status source.** The status in each record is the one the rulings and register give. In the filled paper the
   status cell is confirmed from the run list (declared not_run) or from the result file by the lead, not by this
   draft (b51 slot H).
4. **Templates.** b51 §1.3: V-NR "{E} ({short}) was not run ({reason}); it keeps p = 1 in its family Holm ({fam},
   m = {mfam})." V-NE "{E} ({short}) was not estimable ({reason}); it keeps p = 1 in its family Holm ({fam},
   m = {mfam}). Coverage: {cov}." Slot H adds "Declared before the runs ({source}) | Not declared before the runs."
5. **Reuse class** (b40 §1): A as is, B with a named fix, C redesign, D record only. The class concerns design and
   tooling, never the result.

## 2. Summary

| Entry | Status | Family (m) | Declared before the run | Reuse class | Record |
|---|---|---|---|---|---|
| E43 | not_run, `holdout_sealed` | C13-R1 (m = 2, with E59) | yes (MAT:85; OD-R8-1) | A (kept, OD-R8-15) | §3.1 |
| E63 | not_run, `holdout_sealed` | C01-R3 (m = 1) | yes (MAT:85; OD-R8-1) | B (`tost_paired` exact HL) | §3.2 |
| E52 | not_run, `method_not_validated` | C01-R4 (m = 1) | no (registered guard fired in the run) | C (redesign) | §3.3 |
| E31 / C18 | primary not_estimable (no source); C18-R2 and the shared-bible comparison not evaluated in RC1 | C18-R2 (m = 1) | yes (MAT:35) for the primary; exit 5 part not declared | C (redesign) | §3.4 |
| E32 line 1 | not_run, `analysis_error` (frozen build) | C18-R4 (m = 1) | no | D (record only) | §3.5 |
| E32 part 2 | not run (declared) | none (secondary) | yes (DEV item 29) | B (needs owner decision) | §3.5 |
| E44 | [pending lead ruling] | none (census) | [pending] | [pending] | §3.6 |

## 3. Records

### 3.1 E43 (MG-800): known-groups and graded sensitivity of metrics to their constructs

- **Registered question** (EXP:778, one-line excerpt): "Do the metrics with a declared construct, taken together,
  respond to their own constructs as constructed …"
- **What did not happen, and why:** the entry was not run. Its primary stratum needs the sealed song set, which stays
  sealed by the owner's decision OD-R8-1 (MAT:85, "E43 and E63 are not run (holdout_sealed, owner OD-R8-1)"). The
  unseal step MG-776 was the registered precondition (MAT:65). This is a registered disposition declared before the
  runs, not a failure (REG table row E43, tag K-HLD; b51 §4.1 row E43, TR wording O-6).
- **What it does not mean:** no evidence that the construct-declared metrics do or do not respond to their constructs.
  The paper says this window gives no per-metric construct-sensitivity evidence; MG-807 metric cards cover relations and
  redundancy only (REG row E43 item 2). Not "construct capture unshown" in the sense of the entry's null branch
  (EXP "Back to the paper if null"), which applies only to a run.
- **Holm:** family C13-R1, m = 2 (E43, E59). E43 enters at p = 1, adjusted p 1. It keeps the family at m = 2, so E59's
  sentence states m = 2 (b51 §4.1 row E59). Round level: p = 1 among the 17, last in order, m stays 17.
- **Paper sentence (V-NR):** "E43 (construct sensitivity on the sealed songs) was not run (holdout_sealed, owner
  OD-R8-1); it keeps p = 1 in its family Holm (C13-R1, m = 2). Declared before the runs (MAT:85). The status is taken
  from the run list."
- **Needed to evaluate it later:** the MG-776 unseal by the authorized operator in the prescribed sequence (MAT:65),
  then E43 as registered; the frozen design is kept under OD-R8-15 ("keep", RUL §21 a7 line). E26's bundle and E39's
  coverage note that E43 is absent (REG rows E26 item 2, E39 item 2).
- **Reuse:** class A, design kept (b40 row E43; b70 part 2 row E43 D for RC1 content, since nothing was produced).

### 3.2 E63 (MG-817): parser-only route on held-out phrasings (E57b)

- **Registered question** (EXP:1170, one-line excerpt): "On held-out prompts the parser was never tuned on, does the
  parser-only route (P-text) carry the attributes …"
- **What did not happen, and why:** not run. Its held-out source includes the 30 sealed briefs, which stay sealed
  under OD-R8-1 (MAT:85). The registered order was MG-776 unseal, then E63 after E57 (MG-812) (MAT:65). Declared before
  the runs (REG row E63, K-HLD).
- **What it does not mean:** no evidence on non-inferiority of held-out coverage. The paper must not write that
  non-inferiority "was not shown" (that is the entry's null branch, for a run). C01-R3 keeps its pre-round state.
- **Holm:** family C01-R3, m = 1; p = 1, adjusted p 1. Round level: p = 1 among the 17, m stays 17.
- **Paper sentence (V-NR):** "E63 (parser-only held-out coverage) was not run (holdout_sealed, owner OD-R8-1); it
  keeps p = 1 in its family Holm (C01-R3, m = 1). Declared before the runs (MAT:85). The status is taken from the run
  list."
- **Needed to evaluate it later:** the unseal (MG-776) and E57 first (MAT:65); and, before any use, the exact
  Hodges-Lehmann follow-up for `tost_paired` (RUL §21: "`tost_paired` waits for the exact HL follow-up, before E63 or
  any primary use"; PB-39, unallocated). A later run inherits the key-verdict caveat (FB-068) and reads the first tempo
  and metre only (REG row E63 items 3-4).
- **Reuse:** class B with the fix above; kept under OD-R8-15 (b40 row E63).

### 3.3 E52 (MG-809): key-estimation accuracy, agreement and chord-map circularity

- **Registered question** (EXP:1002, one-line excerpt): "How accurate is the shipped key estimate on constructed
  passages …"
- **What did not happen, and why:** E52-r2 exited 7 with result not_run, reason `method_not_validated`: the cluster
  bootstrap interval had fewer clusters than its validated minimum. Selfcheck and preflight passed; the manifest's
  `cluster_count` check is `fail`. The registered validity guard stopped it as designed (RUL §38; REG item 36). Run
  09:52:58-11:29:54 EST, 2026-12-10; ruled 11:32 EST.
- **Why no re-analysis (unlike E32):** E32 failed on a code fault in a registered method, so a corrected build could
  compute the registered analysis. E52's data have fewer clusters than the method is validated for; any re-analysis
  would be a new, unregistered analysis (RUL §38; REG item 36). No rerun and no analysis-only treatment inside RC1.
- **What it does not mean:** no estimate of key accuracy, of agreement with the reference finder, or of chord-map
  following. It is a design finding: the entry was under-clustered for its registered method. The key verdict that
  feeds eight primaries (REG note under the tag table) is neither checked nor discredited by E52 in RC1. The tritone
  contradiction case and the Albrecht-Shanahan arm were also not run (REG row E52 item 3).
- **Holm:** family C01-R4, m = 1; p = 1, adjusted p 1. Round level: p = 1 among the 17, m stays 17.
- **Paper sentence (V-NR, b51 §4.1 row E52):** "E52 (notes-only key accuracy) was not run (method_not_validated: its
  registered validity guard refused the cluster bootstrap because the data have [cluster count from the run record;
  lead fills] clusters, fewer than the method's validated minimum); it keeps p = 1 in its family Holm (C01-R4,
  m = 1). Not declared before the runs. The status is taken from the result file." Disclosure line as REG item 36. No
  estimate is reported.
- **Needed to evaluate it later:** a redesigned entry with enough clusters, registered anew (post-run backlog PB-09,
  PB-F20; RUL §38). Lesson L29: check each interval method's validated minimum against the smallest fundable n before
  sealing (b40 L29; b60 lessons table).
- **Reuse:** class C (b40 row E52).

### 3.4 E31 (MG-788) and claim C18: album coherence not evaluated in RC1

- **Registered question** (EXP:554, one-line excerpt): "Does the autonomous album loop raise held-out cross-track motif
  links above chance relative to a shared bible alone …"
- **What did not happen, and why:** E31 ran to process completion, but its primary has no source on the frozen build.
  The 216 exit-2 calls are `studio album links` (`studio.usage.unknown_command`); the command does not exist at
  3190b5597. This was declared before the run (MAT:35, "Primary not_estimable"; analyzer BLOCKER constant). The
  link-based secondaries (A vs C, A minus B contour rate) share that cause (RUL §42; b38 §0). In addition:
  - the registered B vs C ("shared bible vs independent songs") number cannot be produced: B equals C by construction
    and arm C also has a bible (material deviation, declared before the run, MAT:35; RUL §42 note 3);
  - arm A's order-percentile secondary has no source in any cell: 72 exit-5 calls of `studio auto log`, caused by the
    entry script passing the wrong run reference (scripts/experiments/e31/analysis.py:75), a fault on record before
    the freeze but not carried into the entry text, matrix or deviation log (minor deviation; RUL §49);
  - the within-album diversity check A vs C is written `not_estimable` by the frozen analyzer by design
    (e31.cpp:495-496; RUL §46).
- **Scope of "not evaluated" (RUL §46, §53 K5):** C18-R2 (coherence) and the shared-bible comparison are not evaluated
  in RC1. E31 was C18-R2's only registered route; C18-R1 (palette) and C18-R3 (order) get no RC1 test of their own.
  C18-R4 (the duplicate guard) keeps E32 as its route (§3.5).
- **What it does not mean:** not "no shared-bible effect" (RUL §42 note 3) and not "no coherence gain". Cells with no
  source are reported as "no source", never as 0: the summary's `meanOr0` writes 0 for A's order percentile and A's
  `relations_pass` when an arm has no values (e31.cpp:326-329, 461, 488-490); the per-cell `orders.json` nulls are
  the cited source (RUL §46).
- **Holm:** family C18-R2, m = 1 (E31 only); p = 1, adjusted p 1; no other entry's adjusted p changes (RUL §46). Round
  level: p = 1 among the 17, m stays 17. Secondaries: registry family `E31:exploratory` (BH, q = 0.05); with no link
  value it is empty and nothing is adjusted (b38 §1). The registry governs over EXP:565's "Holm within the entry"
  (RUL §46).
- **Paper sentence (V-NE plus slot H, b51 §4.1 row E31 and b38 §2.1):** "E31 (album coherence) was not estimable (no
  source: the album links command does not exist on the frozen build); it keeps p = 1 in its family Holm (C18-R2,
  m = 1). Coverage: [lead fills from the result file]. Declared before the runs (MAT:35)." Then REG item 42's
  disclosure line, ending "Claim C18 is not evaluated in RC1."
- **Status caveat:** the not_estimable status above is the declared one (MAT:35, RUL §42). The recorded
  `result.outcome` is confirmed by the lead from the result file (RUL §60 U-2); this draft did not read it.
- **Needed to evaluate it later:** (1) a product id so `auto log` can address an album run, with its own test; (2) a
  new E31 entry version that uses it (RUL §49, two ids); (3) a `studio album links` measure on the product; (4) an arm
  design where B and C differ (C without a bible) and album briefs that do not share 5 of 6 songs (RUL §42 notes 1, 3);
  (5) the `meanOr0` fix (RUL §46 backlog). A new album design in the next study (b40 row E31).
- **Reuse:** class C (b40 row E31).

### 3.5 E32 (MG-792): the frozen line and part 2

E32 is reported in separate lines that never replace one another (RUL §25 (ii), §29 and its correction line; REG
items 21, 25). This record covers only the frozen not_run line and part 2. Line 2 (corrected-build re-analysis,
deviation item 46) is reported in b51 §6.9 with its own label and is not restated here; line 3 (exploratory rerun after
MG-1111) is planned.

- **Registered question** (EXP:582, one-line excerpt): "Does the album near-duplicate guard find planted near-copies …
  while sparing intended bible motif reuse …"
- **Line 1, what did not happen, and why:** E32-r2 on the frozen build 3190b5597 ended run_failed, result not_run,
  reason `analysis_error: RuntimeError` (01:00:27-01:07:50, 2026-12-10; recorded not_run 08:51:34). Cause (engineering,
  f1f4240ab): fold A's cross-fit threshold was k = +inf, a registered candidate meaning "flag nothing"; the analysis
  wrote it raw and the canonical writer refuses a non-finite number (RUL §25; REG item 21). A code fault, not a design
  failure. Not declared before the run.
- **Part 2, what did not happen, and why:** near-duplicate pairs per autonomous album (guard on vs off, and vs arm C)
  cannot be measured on the evidence build: `auto album` writes draft song branches only, and `album duplicates` reads
  only an album revision (DEV item 29, declared 2026-12-08 before the freeze). Only exit codes were seen on the
  development runs (DEV item 30).
- **What it does not mean:** the frozen not_run says nothing about the guard's recall or false-flag rate. The
  re-analysis is not a frozen-build result and not confirmatory; any rerun after MG-1111 is exploratory (RUL §25 (ii);
  b60 "must not say" item 2). Part 2 gives no evidence on album duplicate rates; the album checks cannot separate a
  shared song bible from near-duplicates in any case (REG row E32 item 5).
- **Holm:** frozen line: family C18-R4, m = 1; per b51 §4.1 row E32 the frozen-line status comes from the result file
  and the row follows O-6, so it enters with p = 1, adjusted p 1, and at round level p = 1 among the 17, m stays 17.
  Lines 2 and 3 enter no Holm computation, neither C18-R4 nor the m = 17 set (b51 §6.9). Part 2 is a secondary and is in
  no claim family.
  - **Open point for the lead:** RUL §29 says "Grading under the registered rule: E32's primary is not supported" for
    the re-analysis line, while b51 §6.9 keeps that line out of every Holm computation and RUL §25 rests "the paper's
    E32 conclusion" on "the registered entry with the re-analysis as a disclosed deviation". The family C18-R4 value
    the paper prints should be ruled once: p = 1 from the frozen not_run (b51, as drafted here), with the re-analysis
    grade stated only in its own line. No value is stated here.
- **Paper sentence, line 1 (V-NR):** "E32 (near-duplicate guard), frozen build: was not run (analysis_error: the
  analysis wrote a registered infinite threshold, k = +inf, which the output writer refused); it keeps p = 1 in its
  family Holm (C18-R4, m = 1). Not declared before the runs. The status is taken from the result file. A re-analysis on
  a corrected writer is reported separately (deviation item 46)."
- **Paper sentence, part 2 (slot H):** "E32 part 2 (near-duplicate pairs per autonomous album) was not run
  (not measurable on the evidence build: the album loop writes no album revision). Declared before the runs (deviation
  item 29). The status is taken from the run list."
- **Needed to evaluate it later:** line 1 needs nothing further; it stays the record. Line 2 is reusable as a method
  once the writer fix (round8/e32-nonfinite c268946b9) passes a Round 8 gate. Line 3 needs MG-1111 and a dated note
  fixing the build sha, the one changed step and every registered constant before the run (RUL §25 (ii)). Part 2 needs
  an album loop that writes an album revision and an owner decision (deviations 29/30; RUL §25 (ii)). E39 shares the
  E32 oracle path; its frozen record is untouched (REG item 21).
- **Reuse:** line 1 class D; line 2 class B; line 3 class B (planned) (b40 rows E32 lines 1-3); part 2 not classed in
  b40, proposed B with the album-revision fix.

### 3.6 E44 (MG-801): effective number of metrics on untouched realisations

- **Registered question** (EXP:806): "How many distinct dimensions do the >=100 registered metrics measure on untouched
  realisations?"
- **What did not happen, and why:** [pending lead ruling]. The lead's brief records a HALT at 12:03:33 EST for lead
  review; no ruling or register item exists yet. The status (ran, not_run, not_estimable or other) and the reason are
  left open.
- **What it does not mean:** [pending lead ruling]. If E44 ends not_run or not_estimable, no effective number is
  reported and the paper's metric count stands without the redundancy reading; not "the metrics are not redundant".
- **Holm:** registered as a census with no claim family and no inferential p (EXP:808-810, "Claim family (Holm): none
  (no inferential p)"). It is not one of the 17 primaries, so whatever its status, no family value and no m = 17 value
  changes. If not run: "was not run ({reason})" with no Holm clause (b51 C-NR form).
- **Paper sentence:** [pending lead ruling]; template C-NR "E44 (effective number of metrics) was not run ({reason})."
  or V-NE without the Holm clause.
- **Needed to evaluate it later:** [pending lead ruling]. Known pre-run caveats carry over to any run: default-scored
  metrics enter the Spearman matrix (DEF), two melody-line rules (MEL2), self-declared constructs (REG row E44).
- **Reuse:** b40 class A (prov.); final class [pending lead ruling].

## 4. Round-level effect (counts only, from the records above)

- Of the 17 registered primaries, this draft covers five entering at p = 1 by declaration or ruling: E31, E32 (frozen
  line), E43, E52, E63. All stay in m = 17 (RUL §60 U-1; b38 §1). E44 is not among the 17.
- The round-level count line uses the b51 §1.4 wording "not-run and not-estimable members at p = 1"; it names these
  entries and never counts them as not backed by evidence against them.

## 5. Questions for the lead

1. E32 family value (§3.5 open point): confirm p = 1 in C18-R4 from the frozen not_run, with the re-analysis grade
   only in its own line.
2. E52: the cluster count for the sentence (from the run record; RUL §38 allows the count only).
3. E31: confirm the recorded outcome category from the result file matches the declared not_estimable (RUL §60 U-2).
4. E32 part 2: b40 has no reuse class; B with the album-revision fix is proposed.
5. E44: ruling on the 12:03:33 HALT.
