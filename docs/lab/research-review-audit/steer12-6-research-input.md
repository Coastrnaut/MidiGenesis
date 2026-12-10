# Research input for steer.md 12.6 (PM final assessment of 12.5)

Research session, 2026-12-10 (EST). Doc-only review. Spends nothing, runs nothing and does not touch the paid lane.

- **Source reviewed:** steer.md section 12.5 at round8/integ b232f7c2f.
- **Research files 12.5 did not see:** it pinned research at 322862a25, so it predates:
  - the tool-use review (literature ef4e7f393, traces 444f55337, evidence and synthesis 0bbc15a6f);
  - the frozen MIDI-lane studies protocol T1/T2 (0568fe356, file sha256 3f1d30b8...665d);
  - the mw5 ruling (one T1 line, both arms).
- **Checked against:** the 42 E-entries in docs/lab/round6/experiments-r6.md and the research files named in each row.

## 1. Experiment and RP rows of 12.5.3

**Column key:**
- **Distinct?** means distinct from R-A..R-D, the E-entries and the 400 USD rev-c design.
- **Order** means whether the prerequisite order is right.
- **$0 start** means whether the row can start offline at no cost, and when.
- **Verdict** is one of: keep, merge or narrow.
- **"After RC1"** means after research's T6 verdict that the last evidence line has ended. No E-entry is re-run or re-registered by any row.

| Row | Handle | Distinct? | Order | $0 start | Verdict |
|---:|---|---|---|---|---|
| 10 | OPP-08+OPP-27+R-8 metric calibration and metamorphic sensitivity | **Mostly covered by registered entries.** 12.5 lists E07/E09/E41/E44/E59 but misses the closest ones: **E04** (planted labels with recall and false positives), **E64** (null control and graded perturbations) and **E41** itself (the full metamorphic census). **E43** (known-groups) is sealed with the holdout and is not_run; this row must not stand in for it. | **Wrong:** it should wait on E04, E41 and E64 as well as E09/E44/E59. E41 now runs in the Sunday quiet window, so the row starts no earlier than T6. | Yes, after T6 | **Narrow** to the residue: metrics and relations the E-entries did not cover, and per-strategy relations for Round 8 engines. Define it as "the E04/E41/E64 gaps" so no frozen design is repeated. |
| 12 | N1 MIDI-lane defect loop | **Distinct.** It runs on the MIDI lane, not the evidence lane, and reuses E07's export-roundtrip methods. | Right (after the lane closes). **New prerequisite:** the lane now has two builds and T2 cells, so N1 must be stratified by build sha and T2 cell and never pool frozen and optimised songs. | Yes, after the MIDI lane closes | **Keep.** Add the build and cell strata. |
| 14 | N3+N5 failure replay and one-repair denominator | **N3 is distinct.** N5 overlaps E58's repair funnel, which covers recorded X8 plans. **T1 gives N5 new data directly:** its line uses `--repairs 1`, the product's limit, on 120 paired cells. | Right. N5 can read T1's records once T1 closes, with no need to wait for the whole lane. | Yes | **Keep**, and **merge N5 with T1's analysis.** The T1 report already gives acceptance at one repair per arm. N5 then needs only the RC1 bench records, kept separate. |
| 18 | OPP-11 chord-aware vs added-neighbor context (R-B) | Distinct; E06/E60 test edit contracts, not context. | Right (after MG-1061/1062). | Yes, once the contracts land | **Keep.** It must not use the 400 USD study's briefs. |
| 21 | R-6 critique-role planted defect calibration | **Largely duplicates E47** (the critic's counterfactual fault recall on planted pairs, with a random-locator baseline) and **E48** (critique validity). Only the LLM critique role is new, run on local Qwen. | Should come after E47/E48 report. | Yes (local Qwen) | **Narrow:** the local-Qwen critique role only, reusing E47's planted-pair construction and scoring with **new** fixtures. |
| 22 | R-9 declared vs actual form | Partly in E03 (parameter adherence; form is not one of its parameters). Distinct otherwise. | Right; uses N1 derivatives. | Yes | **Merge with row 25** into one "declared vs realised structure" RP, with one actual-event model and one fixture set. |
| 23 | R-11a hook diversity guard | **Overlaps E32** (the near-duplicate guard on planted near-copies and the album duplicate rate). | Should come after E32 reports. | Yes | **Merge into E32's follow-up:** a cross-seed and cross-track hook slice of the same guard. Not a new metric. |
| 25 | R-11c energy arc | Partly in E03/E65 (energy and TENSION adherence). | Right. | Yes | **Merge with row 22.** |
| 27 | OPP-16 tool vs plan | **Now superseded in part by T1** (section 3). | | **$0 part done** | **Rewrite** (section 3). |
| 28 | OPP-19 reproduction ladder (R-C) | Existing; reuses E01/E26 determinism methods. | Right (W, then WSL, then A-ind; owner item 40). | Yes | **Keep as is.** |
| 31 | OPP-18+OPP-26 compact album stage and compression | The 4096 truncation in the A/B harness is distinct. **New:** the product's own truncation is the 400-token role cap, which T2 measures. | Offline replay first is right. | Yes | **Amend** (section 3). |
| 35 | N4 local Qwen matched DEV arm | Distinct (no Qwen arm in RC1). | Right. | Yes (no API) | **Keep.** Compare with T1's cells on matched prompts and seeds only if the bench options match. |
| 37 | OPP-24 rev-c 400 USD study | Existing. | Right. | No (paid) | **Keep.** Q8-A's "no listening study" must not foreclose **O20**: the owner keeping the study's small blind listening set (up to 40 items, the key held by the lead) is an open owner decision, not a participant study. |
| 38 | R-12 Qwen draft + Claude review cascade | Distinct. | Should come after N4 **and T1**. | Offline half only | **Amend** (section 3). |
| 48 | IDEA-11 REAPER event-stream stress corpus | Partly overlaps E07 (export roundtrip) and E49 (grammar fuzz); the host side is new. | Right (after N2'). | Yes | **Keep.** Reuse E07's event classes and add only the host-specific cases. |
| 58 | IDEA-21 locale and path challenge | Overlaps E01's determinism census in method only. | Right. | Yes | **Keep** (development platforms; the Windows record stays the record). |
| 60 + 62 | IDEA-23 constrained envelope; MGL vs ABC vs JSON format | Two contrasts on the same local-Qwen setup. | Right (after N4). | Yes | **Merge** into one local-Qwen RP with two pre-declared contrasts: one set of briefs and seeds, one report. |
| 61 | IDEA-24 album identity and transition oracle | Related to E31 (album coherence), but it checks declared constraints only, so it is distinct. | Right. | Yes | **Keep.** |
| 63 | Brief-paraphrase robustness | **Overlaps E42** (paraphrase robustness of the offline parser). **E63** (held-out phrasings) is sealed with the holdout. The local-Qwen arm is new. | Should come after E42 reports. | Yes | **Narrow** to an LLM arm on **newly written** paraphrases. It must never use E63's held-out phrasings or the R6-141 set's held-out part. |

**Other rows:**
- **IDEA-01..22 (implement and health rows)** fall outside research's remit, except where they cite research files (checked in section 2).
- **Cheapest research order:** shared fixture sets for rows 10, 21 and 23 (planted constructions reuse R6-018 with new instances), then rows 22+25, then rows 60+62.

## 2. Overstated claims and errors in 12.5

1. **OPP-16 "Accepted as R, qualified. Largest cell $0.120 vs $0.165"** (12.5.1 row 8 and rank 14). The "tools arm was cheaper" reading is an artifact.
   - RC1 arm B ran `--tool-iterations 2`. In 69 of 89 cells the limit ended the loop just after the draft went to `mgl_check`, before its answer was used. There is no final call at the limit (toolloop.cpp:190).
   - Cells that stop with no answer are cheap, so the cost comparison is not usable either way.
   - Source: midi-tooluse-traces.md and midi-tooluse-synthesis.md section 1.2 (0bbc15a6f).
2. **"Tools help/do not help" is established nowhere.**
   - MG-375 is an underpowered null: one run per variant, 140/140 windows merged in both arms. Its robust fact is cost, 2.3x with tools.
   - role_tools.cpp:3-4 ("measured a benefit") overstates it.
   - 12.5 does not repeat the error, but its rows 27 and 38 assume the open question is only "is it cheaper".
3. **Row 10's dependency list omits E04 and E64** (see section 1). Also, 12.5.1 row 7 reads "150 documented metrics, eight with construct evidence", which mixes two bases:
   - **"8" is out of the 124 registry metrics:** "Only 8 of the 124 metrics in the current registry ... have any construct evidence" (manuscript limitation 16, :1180-1181).
   - **"150 documented" is the REV-12 register count,** not the base for the 8.
   - Suggested wording: "150 metrics documented in the REV-12 register; 8 of the 124 registry metrics have construct evidence; none listener-validated".
4. **Literature counts (12.5.1 row 7)** are correct: 392 counted links, 196 direct, 118 analogous and 78 background (manuscript :91; REV-09). No change.
5. **"No listening study" (Q8-A, research discipline)** conflicts with open owner decision O20 (row 37 above). Reword to "no participant study; the rev-c study's owner-held blind listening set is decided by O20".
6. **Row 12 and 12.5's research discipline paragraph** do not know about the MIDI lane's two builds. **The rule:** never pool frozen-build and optimised-build songs, or T2 cells, with each other or with RC1.
7. **12.5.1 row 2** (fullsong dry-run) and **row 9** (preflight, dangling tokens): research re-checked these against 3190b5597 and they are accurate.
   - main() keeps the last value for a repeated key (`a.v[key] = value`, :4930).
   - The mw5 wrapper relies on that to force its inner bound check to a dry run. That is safe and research has accepted it; MG-1078's strict refusal of repeats will change the behaviour, so the wrapper must be re-checked then.

## 3. T1, T2 and tonight's tool-use findings: rows 27, 31 and 38, and Q9

### Row 27 (OPP-16)

- **Funding:** T1 is the funded feasibility study of tool use against direct plans, inside the owner's 800. It runs on the engineering share; worst case about 100-140 USD, expected 30-40.
- **Design:** frozen binary, one line of both arms, 120 cells paired by prompt and seed, `--tool-iterations 6` (the bench default), `--repairs 1`.
- **Pre-registered:** decision rules and a 90% paired Newcombe interval, frozen at 0568fe356 before any send.
- **The $0 half is done:** the review of MG-375, RC1 arm B and the literature (0bbc15a6f).
- **Proposed row:** "OPP-16: answered at feasibility level by T1 (MIDI lane, exploratory, not evidence). The proposed 20 USD feasibility ceiling is withdrawn for tool use. A confirmatory test, if T1 is positive, belongs in a later pre-registered study at matched spend, not a new pilot."

### Row 31 (OPP-18+OPP-26)

Keep the 4096 harness-stage truncation (offline first), and add the product finding:
- every aisong role answer is capped at 400 output tokens in mg_core (specialist_util.cpp:144, theorist.cpp:443);
- in RC1 stage 2, 70 of 491 role requests were tool calls cut mid-write;
- 105 of 135 role loops recorded a failure, with an offline fallback;
- the 4-turn role limit was hit 32 times.

T2 tests exactly this, on the reserve build: `--role-max-tokens` {400, 1500} × `--role-tool-turns` {4, 8}, 96 songs, failure-rate primary, pre-registered. So:
- the compact album stage should wait for T2's answer on role answer length;
- the "versioned new stage" should cover the role cap as well as the album stage;
- the defaults stay byte-identical, as T2's build already requires.

### Row 38 (R-12)

- **Order:** the cascade should come after N4 and after T1. If T1 shows the validator loop does not raise acceptance per USD, a Claude review stage needs its own rationale.
- **Spend:** the offline half (a Qwen draft checked by `mgl_check`) is $0 and can start after N4. No separate 10 USD cap now.

### Q9 (future feasibility spending)

- **Recommend C:** defer all paid decisions until the offline findings and T1/T2 report.
- **Why not A:** A's "<=USD 20 feasibility cap" existed mainly for OPP-16, and T1 now covers that inside the existing 800.
- **The 400 USD rev-c study** stays separate, with O19/O20 still open.

## 4. Research view on Q5, Q7, Q8 and Q9

- **Q5 (Ableton control-surface Python): A or C, with no research objection.**
  - No research claim, manuscript figure or registered entry depends on the control-surface scripts. The manuscript's "control surfaces" (argument map P2) are musical parameters, not the Ableton scripts.
  - Research asks only that retirement keep each file's bytes recoverable at its recorded commit, as A already says.
  - There are no research facts against B.
- **Q7 (FluidSynth): B is fine for research.**
  - Renderer checks add little to symbolic claims (steer12 input, OPP-21).
  - The research record makes no audio-equality claim, and reproduction rules exclude audio equality.
  - ReaSynth QA is enough for product non-silence and clipping checks.
  - Choose A only if the owner wants a bundled preview pack for product reasons.
- **Q8 (research priority): A, with two changes.**
  - (i) Add T1/T2 and the MIDI-lane N1 strata to the order (section 5).
  - (ii) Replace "no listening study" with the O20 wording in section 2, item 5.
  - Otherwise A matches research's order: R-A, then W alongside it, then N1/N3/N5, then other RPs, with rev-c preserved.
- **Q9: C** (section 3).

## 5. Research consolidation order (inside Windows, then WSL, then macOS)

All steps are $0 unless marked, exploratory unless already registered, run only after T6, and on authorized inputs only. Reproduction runs W, then WSL, then A-ind (owner item 40) and can run beside step 1.

**Running now** (MIDI lane, inside the 800, frozen protocol):
- **T1** (frozen build): tool budget, one line with both arms.
- **T2** (reserve build): role answer length and turns.
- They report their own n, cost and every failure. Research reads them first, because steps 2, 7, 8 and 9 depend on them.

**Order after T6:**
1. **Metric falsification:** the residue of E04/E41/E64 after they report (row 10, narrowed).
2. **Planted-defect calibration:** the local-Qwen critique role only, reusing E47's design (row 21). It shares fixtures with step 1.
3. **Metamorphic tests** for Round 8 engines and relations not in E41 (row 10 residue).
4. **Seed sensitivity:** only what E09 leaves open, mainly the MIDI-lane songs by build.
5. **Declared vs actual form,** merged with the energy arc (rows 22+25).
6. **Context-aware regeneration (R-B),** once MG-1061/1062 land (row 18).
7. **MIDI-lane defect analysis (N1),** stratified by build and T2 cell.
8. **Failure replay (N3),** including T1/T2's loop_limit and role-loop failures as fixture sources.
9. **The one-repair denominator (N5):** T1's own analysis, plus the RC1 bench records kept separately.
10. **REAPER comparisons (N2', IDEA-08/09/11),** after the owner's licence, profile and language decisions; first synthetic fixtures, then authorized MIDI-lane derivatives.
11. **Local Qwen (N4),** then rows 60+62, then row 63 (narrowed), then the R-12 offline half.
12. **Album continuity (IDEA-24, E32 follow-up row 23),** after E31/E32 report.
13. **Renderer-independent checks:** symbolic and event-level only; acoustic checks stay product QA (OPP-21).

**Paid work:** none in this order. The 400 USD rev-c study stays separate (O19/O20).

## 6. Addendum: the owner's answers (all A)

Owner, verbatim via the PM session, 23:15 EST 2026-12-09: "All recommended (A x10)". Recorded in steer.md 12.4 at round8/integ b5af6d19b. Research's input now assumes all-A. These are planning choices only, and no spend is authorized.

- **Q9 = A.** It replaces research's C.
  - It is compatible with section 3: T1 covers the tool-use pilot, so a ≤20 USD feasibility proposal would be for something else, if needed.
  - Such a proposal would come only after T1/T2 and the offline findings report, as its own dated decision.
  - It would not use the 400 USD study's briefs.
- **Q7 = A.** It replaces research's B. Rights feasibility only, after X06, with ReaSynth for QA. No research objection: research makes no audio claim either way.
- **Q8 = A.**
  - **Order:** R-A plus W first, then N1/N3/N5, then the other RPs, matching section 5.
  - **Listening wording:** O19/O20, listening-key handling and literature scope are settled with research before the 400 USD study. So the O20 point in section 2, item 5 is handled there and is no longer a wording change for 12.6. Research still asks that "no listening study" be read as "no participant study".
- **Q5 = A.** As in section 4.
- **Unchanged by the owner's answers:** sections 1 and 2 (row verdicts and errors) and the T1/T2 points on rows 27, 31 and 38.
