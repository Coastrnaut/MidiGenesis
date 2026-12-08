# Paid evidence supplement on a pre-freeze build: addendum to paid-supplement-draft.md (research lead, 2026-12-08)

Status: DRAFT for the owner. Nothing has run. This file changes no registration file. It takes effect only through a
dated deviation-log row that carries this file's sha256, the sha256 of `paid-supplement-draft.md` and of
`rp031-protocol.md`, and commit P. The owner approves that row's wording in his own words, and it is written before step 0.

## 1. Why this addendum exists

- The five Claude keys expire at the provider on 2026-12-13 (owner, lead session, 2026-12-08). The MG-769 evidence build
  is expected around the weekend of Dec 12-14 (Dec 12 is a Saturday), so the original plan to run on the evidence build is no longer possible.
- Owner, lead session, 2026-12-08: "i will have to execute both with the current keys" (the supplement and RP-031).
- Every paid call ends by 2026-12-12 23:59 EST, which is the key-ring hard stop (chore/key-stop-dec12, main 17c4a82bd).

## 2. Key source and build

- **Keys.** The five keys the owner imported (key-1..5), used through the key ring with the Evidence 500 share
  (`--share research`). Rollover is announced, no uncertain request is resent, and nothing is switched silently.
- **Build P.** One pinned main commit, which the lead builds once in Release after the C27 preflight passes. It is
  recorded with the commit, preset, full compiler version and flags, and engine version (binary sha256 informational
  only). X38 Phase B and this study use the same build P. P is never a slot build or a gate-worktree build.
- **Split by stage.** Only the paid generation of plans runs on P. Everything offline that turns the stored plans into
  values runs again on the MG-769 evidence build after the freeze, from the stored plan files, at 0 USD:
  - realisation of each plan at 5 engine seeds;
  - the arm D ranker;
  - brief-adherence scoring.
  The values from P are kept beside those values, and any difference is reported as a finding. The scores then come
  from the shipped build, and only the generation step is pre-freeze.
- **Build distance.** The report lists every commit between P and the evidence-build commit that touches the paid
  route, the MGL compiler, the realisation engines, the ranker or the attribute rule (from `git log P..<evidence>` on
  those paths), and says whether arm C's plan-first route itself changed.

## 3. How the results are classed (the owner chooses one; research recommends (1))

1. **Preregistered tests in their own family, on a named pre-freeze build (recommended).** The design and the
   Holm family (m = 3: C vs A, C vs B, C vs D) stay as approved on 2026-12-07 ("Tests, own family"). The study is
   registered before any call by its own dated deviation-log row naming build P. It was never a Round 6 entry and
   never moved a claim grade, so the rule that frozen entries make their run of record only on the evidence build
   does not apply to it. The paper reports it as "a preregistered supplement; plans generated on pre-freeze build P;
   scored on the evidence build", with p values and intervals, beside the graded evidence and never pooled with it.
2. **Exploratory only.** As in (1), but with no p values: effect sizes, intervals and costs only. This is safer if the
   owner wants nothing that reads as a test outside the evidence build. It gives up the matched-budget test of
   limitation L17 and C04.

Under either option, nothing in the frozen registration, `frozen.json`, the 17-primary family or the v2 decision rules
changes. RP-031 (stage 1) stays exploratory under both options.

## 4. Budget inside the Evidence 500 share

| Block | Ceiling USD |
|---|---|
| X38 Phase B Claude arms (owner 4A) | at most 80; the measured actual is used |
| Stage 1 = RP-031 (briefs P001-P006, all Claude arms) | 40 |
| Stage 2 (remaining briefs; n fixed by the stage 1 rule) | 500 - X38 actual - stage 1 actual |

At recorded prices the planned worst case (draft section 3) is 336 USD with a 100 USD reserve. With X38 at its full
80 USD, 420 USD remains, which covers the planned worst case and leaves 84 for reruns of technical failures. If the
newest Opus costs more at effort medium, the stage 1 rule reduces n. It never adds briefs after outcomes are seen.

## 5. Schedule (EST; the key ring runs one paid process at a time)

| When | Step | Owner of the step |
|---|---|---|
| Tue Dec 8 evening | C27 preflight; pin and build P | lead |
| Wed Dec 9 by midday | owner approves this addendum, the RP-031 build line and the class (section 3); the deviation-log rows are written; then step 0 mock and the no-send real-path probe on P | owner, lead |
| Wed Dec 9 afternoon to Thu Dec 10 morning | X38 Phase B Claude arms: MG-286, then MG-642, then MG-375. The Qwen arms run on LM Studio between paid runs, at 0 USD | lead |
| Thu Dec 10 midday | X38 actuals are read from the ledger; the stage 2 budget is fixed | research |
| Thu Dec 10 afternoon | stage 1 (RP-031): briefs P001-P006, in blocks of A+B, D, C; n for stage 2 is fixed by the rule and recorded before stage 2 | lead runs, research checks |
| Thu Dec 10 evening to Sat Dec 12 18:00 | stage 2, in blocks of 6 briefs; custody copy to MidiGenesis-out after each block | lead runs, research checks |
| Sat Dec 12 18:00 to 23:59 | reserve for reruns of technical failures only; hard stop 23:59 | lead |
| after MG-769 | offline realisation, ranking and scoring on the evidence build (section 2); report | research |

If X38 Phase B slips past Thu Dec 10 midday, stage 2 starts anyway on a provisional budget of 500 - 80 - 40 = 380 USD.

## 6. What the paper says

The supplement and RP-031 are reported with the build split named in every table caption. They are never presented as
runs of record of the evidence build.
