# X06: research's independent check (draft for the owner's sign-off on 2026-12-16)

Research lead, 2026-12-14 (EST). Written apart from the PM's check; neither has read the other's before sending.
Base: research/paper at 584ef82c2 (R) and integ/build-1000 at f52ec5600. Every number is copied from a named record;
nothing was rerun for this check. No raw request log, checkpoint or holdout path was opened.

**Verdict.** The RC1 record is fit for the owner's sign-off as an **exploratory** record, with the gaps in X05.
Nothing in it is confirmatory evidence (owner, 2026-12-09). Since the owner's sign-off of 2026-12-12 (e8b8bbf49,
confirmed about 17:30 EST), two records were completed (E39, the registry) and two readings were corrected (E41, the spend
total). No registered result and no claim grade changed.

## X01. Real attempts and status

| Lane | What ran | Status | Source |
|---|---|---|---|
| Offline (frozen build 3190b5597, 0 USD) | 42 registered entries | 25 run, 10 not estimable, 7 not run. Of the 7: E15, E26, E32, E44 and E52 have their own reasons (owner "1 A, 2 A, 3 A", 12-12 17:07 EST); E43 and E63 are not run, holdout sealed | closing records §4; registry on integ (25/10/7); rulings §222 |
| E39 | E39-r3, rc 0, support | **recorded since the sign-off**: operator.log:161, 2026-12-12 13:29:06 EST | MidiGenesis-out rc1/offline/operator.log |
| Paid evidence lines (RP-031 stages 1-2, R-1..R-6, RR-1..RR-5, P3, RND RR-6B) | 1,064 counted cells; 736 gave no accepted plan or song | ended; RR-6B and T1b-ext pair 42 censored by their caps, never resent | closing records §1a; manuscript Slot C |
| MIDI lane (M0..M6, T1, T1b, T2, O, P1, P2, P5) | exploratory songs, not evidence | ended; T2 blocks 7-24 and the $400 study H1 "not run: owner end" | closing records §1b, §1d |
| CLI headless lanes (A1/A2/A3/A5) | none | never started in the RC1 window; the Jan 1 lane is separate | closing records §1d |
| Reproduction | Linux legs A-L1, A-L2, A-L3 | A-L1 and A-L2 accepted; A-L3 main run 28/30 with the record's outcome, E05 and E10 accepted in a labelled second attempt (§235, §237; deviation 74). **Timing run (E06, E29, E41, E46, E49) still owed.** Windows and macOS owed | rulings §213, §235, §237 |

## X02. Costs

- Billed: **934.212748 USD**; in the request logs: **939.321898 USD** (corrected by a second reader, deviation 75, §241).
  By share (before the 0.590420 USD correction, which belongs to the research share's MG-642 rerun): research 366.953688,
  engineering 220.139392, reserve 19.329912, optimised 128.632328, P1 198.567008.
- Opening balance 91.711733 USD is outside the 1,000 USD window. Offline and local Qwen: 0 USD.
- Key ledgers sit below the request logs (keys 2-5: 11.906370, 2.232813, 1.962229, 4.608128 USD). One cause is known
  (answers cut off before any text billed but booked free); its share outside the evidence lines is not itemised (§225).
  Provider usage pages remain the reconciliation source.

## X03. Artifact integrity

- Frozen build: 46 of 46 program files matched the frozen manifest at 13:35 EST on 12-12 (§177).
- Run folders and hash lists: private results repository, commits 2dcf0545b (runs) and 211edc707 (scores) (§194).
- Paper generated files: rebuilt offline at R on 2026-12-14, both tools rc 0, 0 network requests, byte-identical
  apart from a date line. assertionoutline.md blob sha256 aec6e59d3cc66fc98ed70c517df4d560dce415760dcd6e71d058eee9f6533616.
- E41: the validity summary read no pairs (pairs.json not committed). With it, **771 untested and 8 failing of 1,596**,
  not 1,596 untested and 0 failing (§255, §256). The frozen result.json is unchanged; the outcome (contrary) stands.
- **Limit:** at the frozen build a failed write to the checkpoint, request log or spend file goes unnoticed (§225), so
  the records cannot prove every request was logged. Evidence lines show no double send in the checked records.
  Fixed in current code (MG-1134 branch).

## X04. Exploratory findings and limits

All exploratory, one model (claude-opus-5-5), development prompts or briefs; not evidence.
- Offline: of the 25 run, 18 support (15 met a registered criterion), 3 null, 4 contrary. Claim table: 6 of 17
  contrasts newly backed, equal to the threshold, no margin (§188, §193). One grade fell (C13, B to C); none rose.
- RP-031: arm C higher than A and B; no difference shown against D (§200).
- After the sign-off, computed as fixed beforehand (§245-§248):
  - T1b, tool-call limit 12 minus 6: +0.133 (90% CI 0.062 to 0.222), verdict "12 supports a default change".
  - RR-1, tools minus direct: +0.300 (0.158 to 0.426), "T1 replicated".
  - P3: +0.333, with no verdict set.
  - Protocol O and P2: every interval includes 0.
- Limits: the same 30 prompts in every study, so pairs are not independent and the intervals may be too narrow;
  acceptance by the validator says nothing about how the music sounds; no listening claim; no human study. The papers
  were reviewed with AI help only.

## X05. Reproducibility, rights, gaps and next priorities

**Reproducibility.** Every pointer becomes `path @ commit` in this repository: P (the last main commit before the cut)
and R (584ef82c2 on research/paper, never deleted). Each pointer is checked with `git cat-file -e`, and each frozen record by
blob sha256, before the cut. Linux timing, Windows and macOS reproduction are owed. E01's main comparison is not
reproduced on Linux, because Linux lacks the second build.

**Rights.** MIT licence; no copied music, corpora or source text; PDFs are not committed (private copy); no prompt or
answer text committed. The web links in the papers were not opened (§211).

**Gaps accepted at the 12-12 sign-off, still open:**
- R-1..R-6 medians not recounted by a second person.
- MG-823, 826 and 827 not run.
- Governance and docs tests not run on research/paper.
- 71 RP-031 folders without a command line.
- Retractions checked once (§243).
- No per-attempt cost from the request logs.
- AI-only review.
- The §225 write and ledger gaps.
- Paid song runs outside the evidence not checked for double sends.

**New since then:** none that changes a result.

**Needs the owner's permission (unchanged):** reading raw request logs and checkpoints in the private results
repository. This would close the double-send gap.

**Next priorities, each with a date:**
1. Linux timing run in the quiet hour after the current fix gate. Then research's review, trackA revision 5 and
   release of the 39 held files: 18:00 EST on the day after the run.
2. RP-192 ledger reconciliation and classification of the 204 RP spec folders: 2026-12-16 end of day EST.
3. Windows, then macOS reproduction, after trackA revision 5.
4. Pointer table (P, R) checked and the documentation cut, after the owner's sign-off.
5. The $400 study and the Jan 1 lane (A3, A1, A5, A2; 56 USD cap), on the run preflight and per the owner's start.
