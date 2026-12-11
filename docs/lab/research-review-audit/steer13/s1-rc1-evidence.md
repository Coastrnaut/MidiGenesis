# Steering round 3, input S1: the RC1 evidence state (research, 2026-12-10)

Status: input for steer.md section 13. Doc-only. It changes no ruling, protocol, ledger or deviation row. It was written
from committed research documents on `research/paper` (head ec5c4bf0a) and `main`'s deviation log; no run output, MGL,
song, rank or metric value was read. Abbreviations: RUL = `docs/lab/research-review-audit/rulings-2026-12-10.md`;
A1, A2, A3 = `docs/lab/research-review-audit/agents-1210/a1-rc1-analysis-status.md`, `a2-xc04-05-reconciliation.md`,
`a3-disclosure-addendum-draft.md`; X06 = `docs/lab/research-review-audit/x06-research-closeout-checklist.md`;
DEV = `docs/lab/paper/deviations.md` (items 1-41 on this branch; 42-45 on `main` only).

**Bottom line.** Every RC1 paid line has run and passed its end checks, and its spend reconciles to the cent. No
adherence, quality, rank or outcome value has been computed for any RC1 or supplement line (RUL §20, "Outcome-blindness").
The record supports process claims (what ran, on which binary, at what cost, with which failures) and nothing yet about
whether arm C beats A, B or D. RC1 is exploratory by the owner's ruling of 2026-12-09 12:05 EST
(`rev13-reproduction-plan.md:98`; `rev18-reconciliation.md:25`, G1), so even the finished analysis grades nothing as
confirmatory.

## 1. What is recorded

- **Build.** All RC1 lines ran on the frozen build 3190b5597 (MG-769), bin-root manifest cddd8b152, re-hashed 46/46 at
  block ends (RUL §2b; DEV item 41). The unfrozen reserve build (8555d5e46) is MIDI lane only, not evidence (DEV item 37,
  main item 43).
- **Paid evidence lane, all ended.** RP-031 stage 1 and stage 2 (arms A-D, C2, var-a) ended 22:18:02 EST 12-09; the
  supplement blocks R-1..R-6 ended 06:23:03 EST 12-10 (A1 §1). Block status from the lead's end checks
  (`MidiGenesis-out rc1-supp/endcheck-summary.txt` at 358c4f95, sha256 54529eef…6b23; RUL §20.1, commit 7c803644b):
  stage 2 PASS; R-1..R-6 each T3 PASS with 0 FAIL, except one R-3 line (P010 ring reserved +0.016832), allowed under
  amended K07 (15394c207). R-5's D1 offline rank was audited PASS (RUL §3b).
- **Provenance.** Every line: model claude-opus-5-5, no offline fallback, mock false, 0 uncertain/unresent/replay-refused
  requests; stage 2 replay A+B 23 and D 60, refused 0 (A1 §3.6).
- **Spend.** Research share: spent **219.371478 USD**, reserved 0.137250, room **279.491272** (499.00 - spent - reserved)
  at R-6 end. Stage 2 cost 61.840040 and R-1..R-6 88.974656 against 358.20 (308.20 + 50 reserve). For every block and
  run folder the rise in share spent equals the wire-log `charged_usd` sum, difference 0.000000 (A2 §0; RUL §20.2). One
  key switch (key-1 to key-2 at R-1 P022 s2's usage-limit 400). The RC1 snapshot is the R-6 end value; the RR
  replication (main item 45, cap 150) spends from the same share afterwards and is kept apart (A1 F7).
- **Offline lane (40 entries of record; 42 registered).** E32 is recorded not_run, analysis_error (08:51:34 EST, folder
  E32-r2). E08 has run since 08:51:35. The rest are queued. Sunday's quiet window takes E06, E29, E41, E46, E49, then
  E15 attempt 4 (attempts 1-3 not of record: wrong_build, dirty_tree, runner timeout; RUL §5) and E04 if load is the
  reason it is held (RUL §19). E43 and E63 are registered not_run, holdout_sealed. The 11 corpus entries run as frozen
  with their recorded-corpus parts not_estimable (main item 42).

## 2. E32: cause and route

Engineering's diagnosis (f1f4240ab on round8/e32-nonfinite) confirmed it: fold A's cross-fit threshold was **k = +inf**.
That value is an explicit candidate in the registered calibration (e32.cpp:506-521 at 3190b5597), meaning "no finite
threshold keeps the reuse false-flag rate at or below 0.05; flag nothing". The analysis wrote it raw to
`/result/primary/thresholds/A`, and the canonical writer refuses non-finite numbers (RUL §25, commit 549c5d1ad).
Research's ruling: the primary is **graded**, not not_estimable, since +inf is a determined result of the registered
rule. The route (owner, PM session 09:22 EST: "for e32 go with whats receommneded"):

1. The frozen record stays not_run (analysis_error).
2. A corrected-build re-analysis runs the analysis step only on E32-r2's hash-checked records. The fix writes
   non-finite values as null with a status. Output must be byte-identical to the frozen build on a finite fixture
   (planted test evidence.r8_e32_nonfinite). Output goes to E32-r3-analysis, with no spend and outside the quiet window.
   It is reported beside the frozen record as a disclosed deviation (RUL §22.2(a), §25).
3. An exploratory full rerun follows a separate Round 8 album-route fix (outcome-informed, so never confirmatory).

All three are reported together. The deviation entry still needs the owner's words in the lead session. Part 2 stays
not run (DEV items 29-30). Custody: E32-r2/bundle.zip (358 MB) is excluded from the out-repo commit 235d633f (A1 §4).

## 3. Pre-analysis rulings (made before any adherence value exists)

- **Arm C cell rule** (RUL §20.6). Arm C's cell is its plan realised offline at engine seeds 1-5 (ruling 15883d90a). A
  cell is 0 under ITT only when no usable plan exists. A plan that exists but whose route failed later (R-3 P010: plan
  `proposed`, HTTP 503 on call 10) is realised in the main analysis and counted 0 in a sensitivity row. By result.json
  `plan.status`: 1 proposed, 17 refused (0 under ITT) (RUL §23). A provider refusal before any answer (R-1 P022 s2) is
  operational missingness: excluded from the main analysis, 0 in a sensitivity row.
- **Arm B is 0 under ITT.** No arm B cell has a plan: stage 2 30/30 ended `tool.loop_limit`; R-1 89/90 `tool.loop_limit`
  plus P022 s2 (A1 §3.3).
- **PP C vs B is not estimable** (0 eligible pairs) and no substitute comparison is made (RUL §20.7).

## 4. The share-vs-ring gap

Over the evidence lane, research-share spent exceeds key-ring spent by **1.752356 USD**, all tied to 41 listed failed
results (RUL §20.5; A2 §0). Two are failed-after-send requests charged at worst case (real_validation.cpp:483-484:
P022 s2 0.1886, P010 0.02104). The other 39 are truncated answers (`limit_exceeded`, HTTP 200) charged at reported usage
(:479-482) but booked as unbilled by the ring (key_ring.cpp:406, :646). Consequences:

- End checks now label the class "failed results charged to the share, not booked by the ring".
- Ring spent understates provider billing. The key-credit gate therefore uses share spent (or ring plus gap). The MIDI
  drivers subtract a fixed `ring-gap.txt` of 10.00 (RUL §23).
- Separately, two pre-stage-1 holds (ring 0.130600, share 0.137250) are kept by the no-resend rule. The requests cannot
  be identified from the per-key ledger; a per-request journal goes to the Round 8 backlog (RUL §24).

## 5. What the record can and cannot support

- **Can:** completion, refusal and failure rates by arm, effort and block; cost per cell (A1 §3.4); provenance and
  replay integrity; exact spend accounting; supplement variance structure once realised (descriptive only).
- **Cannot yet:** any arm contrast, adherence value, Holm m = 3 (RP-031) or m = 17 (MG-820) family. All need the 0 USD
  offline steps (arm D rank, arm R, realisation, E63-rule attributes; A1 P6-P13) and the remaining offline entries.
- **Cannot ever (as registered):** confirmatory claims from RC1; pooling supplement, RR or MIDI-lane cells with
  registered cells (DEV item 36); arm B per-protocol comparisons; E32 part 2.

## 6. Before the "experiments done" verdict (T6)

T6 needs five items (X06 lines 29-36) and the "before" rows:

- 39 of 40 offline entries still to record, 7 of them in Sunday's quiet window. XC-01 "research quiet" is sent at its
  start, with no research agents or hashing.
- XC-02a/b/c status lines on a commit (RUL §19, "Status records still owed"). XC-02a must record the 0.130600/0.137250
  reserved amounts as an exception to its literal "Reserved 0" (A1 F5).
- XC-03 release message. Every block-end commit and offline record in MidiGenesis-out with its index (the E32-r2
  bundle.zip gap resolved). Holdout path check 0.
- XC-08 evidence-spend snapshot (219.371478, per-line wire sums, RR and MIDI kept apart).
- XC-06/XC-10 custody snapshots. XC-04 merge of main, XC-05 governance/docs tests through the test token.
- The MG-1031 secret sweep, after Sat 12-12 23:59 EST (RUL §19).
- Still owed by the lead (RUL §20.9): Rule B end-of-entry paid-line logging (now in offline-run3.sh from E04 on, RUL
  §24), D1 binary hash and command line.

## Open questions for ChatGPT

1. RC1 is exploratory and arm B failed by `tool.loop_limit` in every cell. Should the internal report present C vs B at
   all, or only as a route-completion finding, given that B's ITT zero measures a route limit, not musical adherence?
2. Is reporting E32 three ways (frozen not_run, corrected-build re-analysis, exploratory rerun) clear to a reader, or
   should the re-analysis appear only in the deviation register with the paper citing the frozen record alone?
3. The gap shows the ring and the share use different charging rules for truncated answers. For the 400 USD study,
   should one rule be made authoritative before registration, and which one?
4. Which descriptive process results (refusal rate by effort, truncation counts, cost per cell) are worth reporting
   before any adherence value exists, without anchoring the later outcome analysis?
5. Is the T6 definition (all 40 offline entries recorded) right when E15 has needed four attempts and E04 hangs on load?
   Or should T6 allow an entry recorded not_run with a cause, as E32 was?
