# Steering round 3 input: the optimised build v2 and protocol O (2026-12-10)

Status: input for steer.md §13 (Claude and ChatGPT steering conversation). Exploratory MIDI lane only: not RC1, not
evidence of record, never pooled with RC1. Sources on research/paper unless noted.

## 1. Design

- **Origin.** Owner, PM session 09:38 EST: use the frozen build for enough evidence MIDIs, then spend the rest on "the
  best possible midis" with larger token limits, tool-call counts and repair attempts, and compare them with the frozen
  baseline (midi-frozen-vs-optimised-draft.md, header; draft 38f77fe68).
- **F (baseline, no new spend).** The frozen M3 batch: the 20 briefs of m-batch-briefs-v1 × seed labels 4 and 5 =
  40 attempts on frozen 3190b5597 (protocol §1, §5; frozen cbc225509). O1 (78a18a424) corrected the record of F's 11
  rc 3 stops: 9 were provider max-tokens stops at the 8192 plan limit and 2 were plan refusals. F has 29 rc 0 lines.
- **O (one preset, fixed before any send).** M3's logged command for each row, changing only the binary (v2) and adding
  v2's maximum accepted values: `--role-tool-turns` 32, aisong repairs 5, and `--role-max-tokens` and
  `--session-output-tokens` at the documented model maximum (§5; owner "Go bigger"). One preset rather than a search,
  so the comparison has a single contrast. If v2 refuses a value, research amends the preset by dry run before any O
  outcome is seen.
- **Primary.** Paired completion (aisong rc 0 with a committed song), O minus F over the 40 pairs, with a 90% paired
  Newcombe interval (method 10) and the four cell counts. Secondaries are descriptive: the plan-refusal and
  max-tokens rates per arm, repairs used, and the guards (validator, form, locks, loop-limit and truncation counts,
  USD and wall time). No guard is used to pick a winner (§2, §5).
- **Spend.** Lane O hard cap 300.00 USD: the 40-song comparison first, then production with whatever is left. Per send
  C <= min(S + W, S0 + 300.00). If the cap stops the stream, the primary covers complete pairs only and no production
  follows (O2, ac3469572). A song charged more than 6.00 USD pauses the stream until research writes an O-GO file (§5).
- **Parallel running.** The frozen binary takes a machine-wide key-ring lock (real_validation.cpp:4718/:4935, cited
  in §4 and T2 A6). O may run beside a frozen line only if:
  - the two lines use disjoint keys and separate spend files;
  - one credit gate counts both rings;
  - neither runs in the quiet window;
  - the cross-process ledger test has been reviewed by research (GO condition 2; owner "Parallel after the check").
- **GO conditions (five).**
  1. The v2 sha, its binary sha256 and manifest.
  2. A defaults-identity record against the frozen build on mocks.
  3. The ledger test.
  4. A wrapper and driver with no-send refusal tests, pinned by amendment.
  5. The deviation entry with the owner's spend words given in the lead session, and the first row's dry-run W.

## 2. Learning loop, blind listening and the guide (O3, fd0d99f20)

- **Learning loop.** After the 40 comparison songs, production on new briefs runs in batches of 10 under the 300 cap.
  Batch 1 uses O's preset. Before each later batch research may change one setting, based on O's process fields
  (repairs used and their diagnostic codes, tool turns, plan tokens against the old 8192 limit, cost, time) and on the
  owner's listening. The change, its reason and the new preset go into a dated note before that batch's first send.
  No claims are made between batches.
- **Owner's blind listening.** Complete F/O pairs go into the listening folder as A/B in an order drawn from a recorded
  seed, with the answer key kept outside the folder. The owner answers A, B or no preference, with an optional reason.
  The answers are reported as counts plus a descriptive sign test. They are the owner's preference, never research's
  listening and never general listener evidence.
- **Metric profile.** Paired metric differences are computed offline after O ends, with the number of metrics stated.
  No single score is built and no metric is called "better". Agreement between a metric and the owner's preference is
  a note for the next design, not a validation.
- **Songwriter guide.** After the lane ends, a short section on how to make the best MIDI files goes into
  docs/lab/songwriter-guide.md. Each recommendation cites its record and is marked exploratory.

## 3. Context

- **T2** (midi-lane-studies-protocol.md §3, A3-A8; deviation item 43, 64c2a9900) is the settings study on reserve
  build 8555d5e46: role tokens {400, 1500} × role turns {4, 8}, 96 songs, reserve cap 100 USD, session total 32768
  (A4-b/A5). T2 runs before O when both are ready, but its results can change only the *next* preset, never O's
  (O protocol §3, §5).
- **E32** (rulings-2026-12-10.md §25) sets the house pattern for runs after a result is known:
  - a change motivated by a result makes the rerun exploratory;
  - the one changed step is recorded in a dated note before the run;
  - no constant is retuned;
  - all results are reported together, and none replaces another.

  O's learning loop follows the same rule.

## 4. What success looks like

1. All 40 O songs run under the cap, and the primary is reported with its interval and four cells, whatever its sign.
   F's ceiling is 11 possible gains (29/40 complete).
2. The process record shows which of the three settings actually rescued F failures (longer plan, repair, more
   turns) and what each cost per song.
3. The owner has listened to the complete pairs blind and the preferences are recorded before unblinding.
4. The production batches each have a dated one-change note written before they run.
5. The guide states recommendations a songwriter can use, each tied to a record, none phrased as a quality claim.

## 5. Risks

- **Cost per song at maximum settings.** With 32 turns, 5 repairs and maximum tokens, W per song is far above the
  per-song spend. T1's line at only 6 iterations × 8192 already had W = 405 USD (T2 protocol A2), so the 300 cap,
  not W, is the real bound. The cap allows a mean of 7.50 USD per comparison song. A mean above that cuts O short
  and removes production. Each 6.00 USD alarm needs research to write an O-GO file, which can stall the stream
  overnight. If F failed mainly on the 8192 plan limit (O1), most of O's gain may come from one setting while the
  others mostly add cost.
- **Winner's curse.** Picking O's preset or a production setting from T2's best cell would overstate its effect. T2
  is 2 × 2 with a 1500 ceiling, not v2's maximums, so its winner does not even sit on O's grid. The protocol bars
  T2 → O, but the learning loop invites the same bias batch by batch.
- **Metrics as guards, not quality.** The O3 profile will show many paired differences. With many metrics, some will
  "move" by chance or with song length, and longer or denser O songs can look better on counts. The rule against
  any quality wording has to survive into the guide.
- **Deadlines.** There is no O start after Sat Dec 12 22:30 EST and nothing in the quiet window. The keys expire on
  Dec 13 (CLAUDE.md, freeze transition; T2 §1). Any slip in GO conditions 1-5 eats O before it eats production.
- **v2 build timing.** The lead expects v2 Thursday evening or Friday. That timing is not yet on record in the repo.
  Under it, the defaults-identity record, ledger test, wrapper and driver review all happen after that, leaving
  about one day of running. T2's own fallback (all MIDI stays frozen if the optimised build is not GO by Thu 20:00
  EST, T2 §4) does not cover v2, so O needs its own no-go time.
- **Confounding.**
  - Production batches differ in briefs as well as settings, so batch-to-batch change cannot be attributed (O3.4
    states this).
  - Within the comparison, O differs from F in four settings at once and runs days later, so any provider drift is
    folded into the contrast.
  - Longer O songs may be recognisable in the blind A/B, which weakens the blinding.

## Open questions for ChatGPT

1. Given F's 29/40 baseline and n = 40 pairs, is paired completion the most informative primary? Or should a
   pre-stated process measure (for example, rescue of the 9 max-tokens stops) sit beside it before any send?
2. Should O get its own no-go time (for example, v2 not GO by Fri 12:00 EST means only the frozen line runs), and how
   much of the 300 USD should be held back so that a cut comparison still leaves at least one production batch?
3. How should the one-change-per-batch loop guard against the winner's curse? One option is a fixed rule written now
   ("reduce repairs to N if fewer than X% of songs use them"); another is a final confirmatory-style batch on the
   chosen preset with fresh briefs.
4. How can the owner's blind A/B be protected from length and density cues (trimmed excerpts, loudness or length
   matching), and is a single listener's preference worth putting into a songwriter guide at all?
5. Should the 4-setting bundle in O be decomposed later (one-at-a-time ablations on the F failures), or does the
   process record answer "which setting earns its cost" well enough?
