# Paper handoff (RP-037), 2026-12-03

Branch `research/paper`, source pinned at f30c9b8d. Paper docs only; no product file was changed.

## 1. Status
- **Manuscript:** [manuscript.md](manuscript.md), titled "A Deterministic, Transactional Substrate for LLM-Planned Symbolic
  Composition: The MidiGenesis System and Seven Offline Tests".
  - It is a complete draft, revised after a hostile review ([adversarial-review.md](adversarial-review.md): weak reject,
    8 must-fix) and audited ([final-audit.md](final-audit.md)).
  - All 8 must-fix items are done or narrowed and disclosed. 11 of 14 should-fix items are done; 3 are disclosed as
    future work.
  - Update 2026-12-03 (later): the manuscript was then aligned to the 20 argument nodes
    ([argument-nodes/](argument-nodes/), audit [manuscript-node-audit.md](manuscript-node-audit.md): 52 locations, 16 ok,
    20 narrowed, 16 concessions added). The combined thesis in [argument-map.md](argument-map.md) is a scoped draft
    until C13 closes: on the deterministic offline path the substrate can make explicit targets checkable, refuse stale
    or locked edits at the checked granularity, re-execute from a recorded plan and seed on one machine and build, and
    make cost and network boundaries explicit by design; no comparative, quality or listening claim.
- **Research ledger** ([ledger.json](ledger.json), 2026-12-03): all features done except RP-086..089, RP-130 and
  RP-150 (C13, waiting on an OpenAlex search rerun) and RP-031 (blocked: no provider cap).
- **Engineering Round 5** (MG-612..643): 29 of 32 pass on `origin/main` b7fdcf55 (MG-638, MG-639, MG-643 pending).
  A gate pass is not an evaluation in this paper.
- **Not ready to submit until authors decide:**
  - C13 (symbolic metrics are diagnostics) is open, so the combined thesis stays a draft;
  - the AI-assistance statement;
  - authors, the repository URL and the venue;
  - whether to keep Allmendinger et al. 2022, which is cited for the point it supports although it is listed as
    contrary evidence;
  - checks of SeraEdit and M6(GPT)3 against their published versions.
- **Scope:** no human participants, listening or ratings; no provider spend; no LM Studio use.

## 2. Literature (verified counts, regenerated register of 2026-12-03)
Source files: [validation-report.md](validation-report.md), [claim-evidence-matrix.csv](claim-evidence-matrix.csv),
[bibliography.bib](bibliography.bib), [counterarguments.md](counterarguments.md) and [novelty-matrix.md](novelty-matrix.md).
- **Outline:** 20 claims × 4 reasons = 80 reasons.
- **Verified links:** 366 of 460 proposed links counted, against a target of 240. A link counts only if its identity
  is checked, it was read in full text, its locator was read, its finding is accurate, it supports the reason, and an
  independent re-review agreed. The 366 links come from 292 distinct works.
- **Directness:** 158 of the 366 are indirect (transactions, code agents, reproducibility, privacy), not music studies.
- **Coverage:** 80 of 80 reasons have at least 2 counted links and 76 have at least 3; no reason is blocked. 8 reasons
  have no counted direct link.
- **Not counted:** 92 proposed links were judged partial; 2 are unreviewed.
- **Reviews:** repeated independent review rounds per claim and a blind opposing literature red team per claim; claim
  wording was narrowed where the evidence was weaker (Claim (final) in each node). Earlier figures in this file (201
  counted, 151 works, C04-R4 blocked) were superseded on 2026-12-03.
- **Closest work:** 16 systems compared; SeraEdit was read from the author's Zenodo deposit (R1, not the published
  version).
  - Two of the original novelty points no longer hold. Stale refusal is prior art (SeraEdit), and so is an LLM plan
    expanded by non-neural engines (M6(GPT)3).
  - What remains, worded "not found among the 16 examined", is mostly design-level: a typed plan language with tested
    seeded replay of the offline path (LLM authorship untested; LLM outputs recorded, not reproducible), persistent
    workspace locks (design only), the integration, and self-tests of the metrics as diagnostics of selected
    constructs (C13 open). <!-- node: C01, C07, C13 (open), C20 -->

## 3. Experiments actually run (offline, pinned build, 24 held-out briefs; none includes an LLM)
| | Result |
|---|---|
| X1 determinism | 72/72 `generate` and 60/60 `mgl compile` pairs byte-identical (one machine, one build) |
| X2 prose vs structured | Preregistered constraints (tempo, key, metre, duration) met in both arms: ceiling. Post hoc: requested genre in 6/24 prose vs 24/24 structured (McNemar p ≈ 7.6e-6); 18 prose briefs fell back to progressive_trance |
| X3 parameter control | `density` (integer 1-4) is a clean 4-level control when sampled properly (ρ 0.97-0.98); the preregistered mapping truncated levels. `energy` changes output only above 0.5 and does not control velocity |
| X4 edit safety | 240/240 stale, locked and invalid edits refused, 80/80 controls accepted; cluster bound over 8 workspaces 0.68-1.00; single CLI principal, no AI actor, false refusals untested |
| X5 roundtrip | MGL fixtures 19/20 identical; generated projects 2/24; all 2,521 lost events are same-pitch overlaps, each reported by a counted decompiler warning |
| X6 metric validity | 5 of 5 testable pitch metrics behave as predicted; 2 were misassigned in the preregistration; `interval.gap_fill` not exposed by the CLI; accent alignment not velocity-invariant (13/24 moved > 0.05) |
| X7 Pareto vs composite | 0.68 of non-dominated candidates lie outside the composite top 3, the same as a random ranking (null 0.70, P = 0.15) |

Prior negative results are reported: MG-286 (A1 vs A0 opposite to H2) and MG-287 (11 validity failures). The P1a
provider runs (Qwen Q1-Q4, Claude C1-C2) are reported as exploratory, one run per cell.

**Blocked arms**, each needing a new owner-approved provider cap and, for some, harness work:
- RQ01: plan language vs direct note writing by an LLM.
- RQ04: roles vs a single generalist.
- RQ05: tool-grounded diagnosis.
- RQ11: matched Claude vs Qwen.
- RQ18: album plans (the offline arms no longer need a product change: an album layer was merged after the pinned
  build, MG-629/630, pass at the batch gate on main ef73eb90, 2026-12-03, not evaluated; only an LLM-planned arm needs a cap).
- RQ09, RQ10 and RQ19 are deferred.

## 4. Main limitations
- One machine and one build.
- Template briefs, which caused the X2 ceiling.
- Material dominated by one genre (19/24 progressive_trance).
- The system is tested with its own metrics and briefs.
- No LLM in any confirmatory test.
- The preregistration is internal, committed 10.5 minutes before the first run.
- The X4 harness was committed after the run.
- 360 `analyze` runs were not logged.
- Literature support is often indirect (158 of 366 counted links; 8 reasons have no counted direct link), and no
  cited study tests MidiGenesis itself.

## 5. Engineering research proposals (backlog; the owner decides the round)
Each comes from a measured result above. Numbers refer to the paper's run outputs and scripts in `exp/`.

1. **Offline prose genre recognition (X2 post hoc).**
   - *Rationale:* 18 of 24 prose briefs naming a genre silently became progressive_trance. The offline path should
     follow, or announce that it did not follow, the requested genre.
   - *Accept:* on `exp/briefs.json` prose at seeds 1-3, the requested preset is produced in ≥ 66 of 72. Every other
     case prints an explicit fallback notice naming the requested and the used preset (0 silent fallbacks).
2. **Engines should not emit same-pitch overlaps (X5).**
   - *Rationale:* every X5 roundtrip loss is a same-pitch overlap that MIDI cannot represent. The decompiler drops these
     notes, with a warning.
   - *Accept:* across 24 briefs × 3 seeds, generated projects contain 0 same-pitch overlaps on a track (or they are
     shortened at generation). The X5 roundtrip of the 24 generated projects is event-identical in ≥ 22 of 24.
     Decompiler losses appear in machine-readable JSON with counts per category.
3. **Expose every metric through `analyze` (X6, deviation 5).**
   - *Rationale:* the CLI reports 39 of 110 metrics, so `interval.gap_fill` could not be tested.
   - *Accept:* `analyze --all` (or the default output) lists all registered metrics with their direction. The metric
     count equals the catalog count.
4. **Typed parameters (X3).**
   - *Rationale:* `density` is an integer, but the catalog does not say so, and `preview` truncates fractional values
     silently.
   - *Accept:* the catalog prints the type and step. `preview --param density=2.2` is either refused or echoes the
     effective value 2.
5. **Make `energy` a real control (X3).**
   - *Rationale:* values 0-0.5 give identical output; changes are 1-19% and velocity does not follow.
   - *Accept:* on the 6 drum strategies, at ≥ 5 levels over the full range, ρ ≥ 0.8 for both notes per bar and mean
     velocity, and the change from lowest to highest level is ≥ 15%.
6. **Velocity invariance of `rhythm.accent_alignment` (X6).**
   - *Accept:* under velocity ×0.82, ≥ 90% of the 24 X6 pieces change ≤ 0.05. Alternatively, document the metric as
     velocity-dependent, with its direction.
7. **Persistent workspace locks and a false-refusal measure (X4, SeraEdit comparison).**
   - *Rationale:* in X4 the lock was a flag in the submitted score. Prior art measures false refusals; we do not.
   - *Accept:* an extended X4 run with these results:
     - a submitted score that clears a lock flag is refused 100% of the time;
     - an MCP or provider actor gets the same refusals as the CLI;
     - of ≥ 80 valid edits made after locks exist, the number wrongly refused is reported, with a target of 0.
8. **Ranking: show the trade-off set (X7).**
   - *Rationale:* the composite top 3 is no better than a random ranking at covering the non-dominated set.
   - *Accept:* candidate views show the non-dominated set and the objective values. Any composite reports its profile
     and weights, and flags profile mismatches with the brief's genre.
9. **Run the blocked LLM arms (needs a new owner cap).**
   - *What:* RQ01 (MGL plan vs direct notes), RQ04 (roles vs generalist), RQ11 (matched Claude vs Qwen).
   - *Design:* use the frozen briefs and the paired, clustered statistics in `exp/stats.py`, with free-form prose briefs
     to avoid the X2 ceiling.
   - *Accept:* a preregistration frozen and committed externally before the first run; the spend stays within the cap.

## 6. Where everything is
- Ledger: [ledger.json](ledger.json).
- Preregistration and deviations: [preregistration.json](preregistration.json), [deviations.md](deviations.md) (16).
- Experiments: [experiments.md](experiments.md), plus scripts in `exp/`.
- Raw outputs: `out/paper-exp/run1/` (gitignored, hashes in [artifact-manifest.json](artifact-manifest.json)).
- Literature: `evidence/literature/` plus the generated register files.
