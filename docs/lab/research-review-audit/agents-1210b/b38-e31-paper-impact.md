# b38. E31 paper impact (rulings §42), outcome-blind

Scope: every place in the paper and claim apparatus that expects E31's registered B vs C ("shared bible vs independent
songs") number or otherwise relies on E31. Source of the facts: rulings-2026-12-10.md §42, the registered entry
(docs/lab/round6/experiments-r6.md:550-576, 1271), scripts/experiments/multiplicity_registry.json, and the frozen
analyzer source `tools/evidence/entries/e31.cpp` at 3190b5597 (read as code only). No result file was opened. No RC1
outcome is stated. Proposals only; no file other than this one was written.

## 0. What §42 removes (as registered vs as available)

| Registered item (experiments-r6.md:563-564) | Status on the frozen build (from §42 and e31.cpp at 3190b5597) |
|---|---|
| Primary: held-out link rate over chance, A minus B | No source (`studio album links` unknown command, exit 2; e31.cpp:35-37 BLOCKER). Not estimable; p = 1 in Holm. |
| Secondary: B vs C on the primary ("the paper's shared-bible vs independent-songs number") | Cannot be produced. Link-based, so no source; and B equals C by construction (e31.cpp:48-50: both realise the same songs with `album add-track`; arm C also has a bible). Material deviation. |
| Secondary: A vs C on the primary | No source (link-based). |
| Secondary: A minus B on the R6-219 contour link rate | No source (link-based; e31.cpp:536 reads it from `links`). |
| Secondary: percentile of A's chosen order among 720 | No source in any cell (72 exit-5 calls of `studio auto log`, `orch.auto.run_unknown`). Lead's facts still needed (§42). |
| Secondary: within-album diversity A vs C (non-inferiority) | The frozen analyzer writes `not_estimable` by design (e31.cpp:495-496: "A's songs have no album record readable by the album commands"). Not named in §42; flagged here. |
| Secondaries: B and C classic-v1 order percentile; conformance A/B/C; near-duplicate flags; evaluations used | Have a code path (album arc/relations/duplicates for B and C, the loop's own checks for A). Their values are not looked at here. Conformance for B and C is limited: per e31.cpp:48-49 B's bible holds only the key set and tempo band, so palette, harmonic signature and motif coverage are not tested in any arm. |

Code fact that affects wording (not an outcome): the summary `secondary.order_percentile.A_chosen` and A's
`relations_pass` are written with `meanOr0` (e31.cpp:326-329, 488-490, 461), which writes 0 when an arm has no values.
If A has no order percentile in any cell, the file will show 0 for `A_chosen`. The paper must report that cell as "no
source", never as a percentile of 0. The per-cell file `orders.json` keeps the nulls and is the source to cite.

## 1. Multiplicity (mechanism only, no values)

- Holm family C18-R2 (multiplicity_registry.json `families.C18-R2`) is confirmatory with one member, `E31.primary`.
  With p = 1 its Holm-adjusted p is 1. No other member shares that family, so nothing else in the family changes.
- Round level (technical-report.md:1475-1477, manuscript.md:909-910, m = 17): E31 stays in the set with p = 1 (rule
  RL-1). Holm is step-down: a p = 1 member sorts last and does not raise any other member's adjusted p by its value. It
  only keeps m at 17 instead of 16, so every other member's step multiplier is one higher than it would be if E31 were
  dropped. That is the registered, conservative choice; dropping E31 from m would be an undeclared change. Same
  mechanism as E43/E63.
- Secondaries: the registry routes them to the exploratory family `E31:exploratory` (BH, q = 0.05, member prefix
  `E31.secondary.`). When no link value is measured, the frozen analyzer writes `secondaries` as an empty array
  (e31.cpp:500-502), so the BH set for E31 is empty and nothing is adjusted. Side note, no change proposed here:
  experiments-r6.md:565 says "secondaries Holm within the entry" while the registry says BH; it does not matter for E31
  (empty set) but research should rule which governs if another entry is affected.

## 2. Places, with proposals

### 2.1 docs/lab/paper/manuscript.md

**:909-915 (SLOT E).** Says E31's primary was declared not estimable "(not run / not estimable, status from the result
file; its secondaries are observed)". The last clause is now wrong: the link-based secondaries, A's order percentile
and the diversity check have no source. Change.

Old (once):
```
estimable, status from the result file; its secondaries are observed); E43 and E63 are registered not_run because the
```
New:
```
estimable, status from the result file; it keeps p = 1 in Holm; of its secondaries only the B and C order percentiles,
  conformance, near-duplicate flags and evaluations used have a source, and the B vs C (shared bible vs independent
  songs) number cannot be produced because B equals C by construction (SLOT H)); E43 and E63 are registered not_run because the
```

**:923-927 (SLOT H).** Lists parts declared not to run (E43, E63, E32 part 2). E31's missing parts belong here too.

Old (once):
```
  (item 29); each status is confirmed from the run list or result file. A part not run is not counted as an exclusion
```
New:
```
  (item 29); each status is confirmed from the run list or result file. E31 parts with no source on the frozen build:
  the primary and every link-based secondary (no `studio album links`), the B vs C shared-bible vs independent-songs
  number (B equals C by construction), A's order percentile (`studio auto log` exit 5 in every A cell) and the
  diversity check; each is reported as "no source", never as zero, null or "no effect". A part not run is not counted as an exclusion
```

**:931-948 (Table 11).** Item 30 row (:942) stays. Add rows under the "new" placeholder once the deviations.md items
exist (numbers to be assigned by the lead; the entry needs the owner's words like other deviation items):

| Item | What must be said | Beside |
|---|---|---|
| new (§42 note 3) | E31: B and C realise the same songs and both carry a bible, so B equals C by construction; the registered shared-bible vs independent-songs number cannot be produced and is not reported as "no shared-bible effect". Declared before the run (readiness matrix line 35) | E31; SLOT H |
| new (§42 note 1) | E31: the 24 album briefs are built from the 24 fixture songs; neighbouring briefs share 5 of 6 songs, so the units are not independent albums | E31 |
| new (§42 exits) | E31: the primary and link-based secondaries have no source (`studio album links` absent); A's order percentile has no source (`studio auto log` exit 5, cause pending lead facts) | E31; SLOT H |

**:524-528 (summary of items 26-41), :942 (item 30).** Development contact with E31's brief. No change.

**:376, :414.** Pinned build has no album layer. About the pinned build, not RC1. No change.

**:1216 (limitation 9), :1250 (Section 10.1, "the album claim C18 is a design proposal").** Still true. Optional
clarity, recommended:

Old (once):
```
an album-level plan (the pinned build had no album layer; the album claim C18 is a design proposal).
```
New:
```
an album-level plan (the pinned build had no album layer; the album claim C18 is a design proposal, and RC1 entry E31
could not estimate its registered contrasts on the frozen build).
```

**:1298, :1318-1319 (Section 11, candidates).** Album study deferred on cost. No change.

### 2.2 docs/lab/paper/assertionoutline.md and its JSON source

**assertionoutline.md:938 (C18 claim).** Ends "and no album plan has been run (RQ18 has not been run; ...; RQ19
deferred)." After RC1 the offline album loop did run (process fact from §42), so "no album plan has been run" becomes
stale once RC1 is reported, while nothing about coherence was measured. The claim keeps its design-proposal status.

Old (once in assertionoutline.md):
```
and no album plan has been run (RQ18 has not been run; its offline arms no longer need a product change, an LLM-planned arm needs a provider cap; RQ19 deferred).
```
New:
```
and no album plan has been evaluated: RC1 entry E31 ran the offline album arms on the frozen build, but its primary (held-out cross-track links) and its shared-bible vs independent-songs comparison have no source there (no link command; the two arms are equal by construction), so C18 was not evaluated in RC1 (an LLM-planned arm needs a provider cap; RQ19 deferred).
```

**docs/lab/paper/evidence/literature/C18.json:4 (`revised_claim`).** The same phrase appears 6 times in this file; 5 of
them are history strings in `wording_log` (:1516, :1520, :1538-1542) and `revised_claim_before_round*` (:1676-1678) and
must stay. Apply the replacement above only inside the `revised_claim` value on line 4 (its tail: `... RQ19
deferred).",`), append a `wording_log` line ("2026-12-xx rulings §42 / b38: revised_claim last clause: RC1 E31 not
estimable; previous wording: ..."), then regenerate assertionoutline.md with docs/lab/paper/tools/integrate.py rather
than hand-editing it.

**C18.json:1609, :1613, :1620, :1662-1664 (red-team and referee answers).** Historical answers that cite RQ18. No
change.

**docs/lab/paper/argument-nodes/C18.md:5-6.** "no album plan has run (RP-155)" and "None tests C18 (RQ18 offline arms
runnable, not run; RQ19 deferred)". Same staleness. Proposal for :6:

Old (once):
```
- **Experiments:** None tests C18 (RQ18 offline arms runnable, not run; RQ19 deferred).
```
New:
```
- **Experiments:** None tests C18. RC1 E31 ran the offline album arms, but its primary and its B vs C comparison have no source on the frozen build (rulings §42); RQ19 deferred.
```
:5 ("no album plan has run (RP-155)") is the red team's quoted counterargument. No change.

**Other evidence JSON (C15.json, review-round5-C15.json, review-round6-C18.json, C18.json:653).** The "bible" hits are
literature notes about album-bible metrics, not E31. No change.

### 2.3 docs/lab/paper/claim-evidence-matrix.csv

:433-451 hold only C18 literature links (R1-R4). No E31 row, no expected number. No change.

### 2.4 docs/lab/paper/candidate-studies.md

:51 (unit "one brief (or one album)") and :600 (album study deferred, about 45 USD per album pair). Neither relies on
E31's number. No change. Optional: a 400 USD album design would need `studio album links` and arms that differ by
construction; that belongs in the post-run backlog (b22), not this file.

### 2.5 docs/lab/round6/experiments-r6.md (read-only, registered text)

- :553-576 (E31) and :1271 (claims map): registers B vs C as "the paper's shared-bible vs independent-songs number" and
  the null path "the B vs C result is reported the same way" (:575, :1271). Under §42 the null path must not be used
  for B vs C: it is not estimable, not null. Registered text stays unchanged; the deviation entry carries the
  correction.
- :563 also lists the diversity non-inferiority check and A's order percentile; both have no source (section 0).

### 2.6 Other paper files that rely on E31 (outside the listed set, found by grep)

**technical-report.md:1479-1482.** Already says E31's row reads "was not estimable (reason)" and "keeps p = 1 in Holm"
(rule O-5), and :1486 forbids "null", "no effect", "not distinguished". Add the B vs C line.

Old (once):
```
These rows never say "null", "no effect" or "not distinguished".
```
New:
```
E31's B vs C (shared bible vs independent songs) secondary is not estimable as well: B and C are equal by construction
on the frozen build (rulings §42), so it is never reported as "no shared-bible effect".

These rows never say "null", "no effect" or "not distinguished".
```

**technical-report.md:1510 (RQ18 row).** Says the offline arms "(shared bible vs independent songs vs shuffled order)
can run at 0 USD, off the pinned build". Now partly stale.

Old (once):
```
so the offline arms (shared bible vs independent songs vs shuffled order) can run at 0 USD, off the pinned build.
```
New:
```
so the offline arms (shared bible vs independent songs vs shuffled order) can run at 0 USD, off the pinned build. RC1 E31 ran them on the frozen build, but the shared-bible vs independent-songs contrast cannot be computed there (no link command; the two arms are equal by construction; rulings §42).
```

**experiments.md:55.** Says "RQ18 (album plan): the album layer now exists (MG-629/630); RC1 E31 and E32 part 1 test
it (deviation item 17)". E31 does not test the shared-plan question on the frozen build.

Old (once):
```
RC1 E31 and E32 part 1 test it (deviation item 17)
```
New:
```
RC1 E32 part 1 tests its duplicate guard; RC1 E31 runs its arms but its primary and B vs C comparison have no source on the frozen build (deviation item 17; rulings §42)
```

**experiments.md:485.** Already records "primary as not estimable (no `album links`) and B-C degenerate by
construction". No change. **:591 (outcome row).** Fill rule: "Not run / not estimable parts" must name the primary,
link-based secondaries, B vs C, A's order percentile and diversity; "Raw p" and "Holm-adj. p" read "not estimable,
p = 1 in Holm", not a number. No text change now (row stays empty until filled).

**deviations.md:221 (item 30)** and **baseline.md:216 (RQ18 blocked).** Historical. No change.

### 2.7 steer13 inputs (docs/lab/research-review-audit/steer13/)

No file mentions E31, "bible" or the B vs C number (grep of all 11 files). s1-rc1-evidence.md, s5-methods-validity.md
and s13-claude-opening.md discuss E32 and the album-route fix MG-1111 only. No wording to change. Recommended addition
(new bullet, not an edit of existing text; s1 and s5 have uncommitted edits by other agents, so the owner of those files
places it): in s5-methods-validity.md after the E32 block, "**E31 (rulings §42).** Primary and link-based secondaries
have no source on the frozen build (`studio album links` absent); B equals C by construction, so the shared-bible vs
independent-songs number is not estimable and never reported as no effect; A's order percentile has no source (`auto
log` exit 5, lead facts pending). E31 keeps p = 1 in Holm; C18 not evaluated in RC1." A matching one-line status in
s1-rc1-evidence.md §1 is optional.

## 3. Claims that lose evidence

- **C18 (album plan) is the only claim affected.** E31 is the only registered route that could move C18-R2 (registry
  `moves: [C18-R2]`, family C18-R2 with one member). With the primary not estimable, C18-R2 gets no RC1 evidence. The
  B vs C number, which the entry named as "the paper's" shared-bible number for C18, is gone.
- C18-R1 (palette): no RC1 test. The fixtures declare no palette (e31.cpp:48-49), so conformance cannot check it.
- C18-R3 (order): only the B and C classic-v1 order percentiles have a code path; they are exploratory secondaries and
  move no reason. A's chosen-order percentile has no source.
- C18-R4 (duplication): E31's near-duplicate flags are secondaries; the reason is moved only by E32, which is outside
  this note.
- **C18 must be marked "not evaluated in RC1"** (its coherence contrast and shared-bible comparison). It was already a
  design proposal with no supporting experiment, so its wording does not weaken further; only the "no album plan has
  been run" clause and the expectation of a B vs C number change (section 2.2).
- No other claim cites E31. E04's link to C18-R2 (experiments-r6.md:163) is a detector-recall entry and is unaffected.

## 4. Open item

§42's exit-5 question (is `auto album` -> `auto log` run-id loss a frozen-build bug; seen on 2026-12-08; any other entry
calling `auto log` after `auto album`) is still with the lead. If another entry is affected, this impact list grows;
none of the files above names another such entry.
