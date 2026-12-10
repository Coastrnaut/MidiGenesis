# Steer 13 input S5: methods and validity lessons, and how to keep claims honest

Research input for steer.md §13 "Steering round 3", 2026-12-10. Sources are on `research/paper` unless marked "main".
Rulings below are `docs/lab/research-review-audit/rulings-2026-12-10.md` (here "rulings").

> Research note (2026-12-10, rulings §36): the T1 interval quoted in section 1, "0.208-0.420", is Newcombe method 8 (plain phi). Method 10 gives 0.203-0.423. The verdicts do not change.

## 1. What happened this round

**RR replication supplement.** `rr-replication-protocol.md` was frozen at 9fb36c46a with the owner's "Yes, cap 150".
Two amendments were appended under §7, and neither changed the frozen text above them:
- **C1** (ee4357bd1) fixes a time stamp and adds the PM-session approval. The time fix is covered under "Time-zone stamp" below.
- **C2** (c255a3fc2) was written before any RR send. The lead checked the run records (operator-binary.log, room.log,
  cells.jsonl) and found a collision. Seed labels 1-10 of claude-direct-mgl were already used by the stage-2 D draws,
  and 11-20 by R-5 D2. So RR-1's planned labels 6 and 7 would have repeated earlier labels. RR-1 and RR-2 moved to
  31,32 and RR-4 kept 21-30. The point matters even though "seeds are labels only" (the request carries no seed).
  The bench compiles each plan at its cell seed (real_validation.cpp:3783-3785 at 3190b5597), so a repeated label would
  repeat a realisation, and "new" samples would have quietly duplicated old ones. The protocol had said the lead must
  confirm the labels before the first send (§6). That check, not the author, caught the problem.
- The protocol is honest about its own design. RR-1 is "a deliberate replication of a seen result" (T1: +0.317, 90%
  interval 0.208-0.420, `t1-report.md`), and the report says so. The arm samples follow one balance rule chosen
  "without reading any RC1 contrast" (§2).

**Deviation items 42-45 (main, `docs/lab/paper/deviations.md`, lines 257-267).**
- 42 (74acb434b) runs 11 corpus entries as frozen without the regenerated corpus. It says plainly that item 23's
  promise ("run on the regenerated corpus") is not met in RC1.
- 44 (ff66d7140) is T1b, 43 (64c2a9900) is T2 and 45 (1fee5d909) is RR. Each one says "exploratory … not evidence,
  not RC1, not pooled". Each pins the build, the binary sha256, the wrapper and driver sha256 and the protocol commit
  and sha256. Each gives a hard cap enforced by the binary or wrapper, and has a no-resend stop rule.
- Item 43 is on the build that was not frozen (8555d5e46). It shows that build's defaults are identical to the frozen
  build when its options are absent (`defaults-identity/report.txt`), and it carries a fixed label: "unfrozen build
  8555d5e46 … not evidence".
- Number 43 was reserved inside item 44 and appended after 45. The file is append-only, so the numbers are now out of
  order (see §3).

**E32 (rulings §22, 7e57b03cb; §25, 549c5d1ad).**
- The frozen run E32-r2 ended `not_run (analysis_error: RuntimeError)`. Engineering's diagnosis (f1f4240ab on
  round8/e32-nonfinite) traced it to fold A's cross-fit threshold. The registered calibration produced k = +inf, which
  was written raw into `primary.thresholds.A`, and the canonical writer refuses non-finite numbers.
- §22 first set the rules of evidence, then any fix. Step 1 reads process facts only and no estimate. The fix is
  limited to the output path: write null with a status and a reason. Byte-identical output on a finite fixture and a
  planted test (`evidence.r8_e32_nonfinite`) prove nothing else changed. Only the analysis step is re-run, into a new
  folder, and E32-r2 is never written.
- §25 grades the primary rather than calling it not_estimable. The registered candidate list (e32.cpp:506-521) contains
  +inf on purpose, so k = +inf is a result of the rule ("flag nothing"), not a missing value. Only the written form
  changes. Research asked for `k_status: infinite` in place of the misleading `not_estimable` label.
- A full rerun after the album-route fix is outcome-informed. It is therefore labelled **exploratory** and preceded by
  a dated note listing the one changed step and every unchanged constant.
- All three results are reported side by side: the frozen not_run, the re-analysis on the corrected build, and the
  exploratory rerun. None replaces another. The E32 deviation entry is not yet on main (head 64c2a9900); it waits for
  the owner's words in the lead session.

**Frozen vs exploratory labelling.** The rule now in use has three parts:
- a frozen-build result on a registered entry is RC1 evidence;
- anything else gets a fixed label string that names the build and says "not evidence / not RC1 / not pooled";
- nothing exploratory joins the Holm family (item 45; RR §4).

Owner decision OD rc1-exploratory (12-09) already labels RC1 itself as exploratory relative to the later peer-reviewed
400 USD study. So there are two levels of "exploratory", and readers can confuse them.

**Outcome-blind rulings made before analysis (rulings §20, 7c803644b).**
- §20 opens with a blindness statement. No adherence, rank or metric value had been computed. One agent's `head -c`
  of a stage-2 cells.jsonl showed one cell's metric fields; this is disclosed, the values were not recorded, and
  nothing depends on them.
- §20.6 sets the arm C cell rule for route failures by plan status and applies it to every rc 3 cell. A cell scores 0
  under ITT only when no usable plan exists. If a plan exists but the route failed (R-3 P010), the plan is realised
  offline, and the route failure counts in the completion rate and a 0-sensitivity row. This supersedes register item 6.
- §20.7 declines to substitute a comparison when per-protocol C vs B has 0 eligible pairs.
- The rules were fixed by status field (`plan.status` only) before any value existed, so neither direction of the
  ruling can have been chosen for its effect.

**Gap-label correction (§20.5).** The end checks called the share-vs-ring gap (1.752356 USD) "worst-case charges".
In fact only 2 of the 41 listed items were worst-case charges (real_validation.cpp:483-484). The other 39 were
truncated answers charged at reported usage (:479-482) and not booked by the ring (key_ring.cpp:406, :646). The label
became "failed results charged to the share, not booked by the ring". The correction had a practical consequence: the
key-credit gate must use share spent, not ring spent, because ring spent understates billing.

**Time-zone stamp.** RR §6 recorded the owner's approval as "13:46 EST". That was UTC, because the shell's
America/New_York lookup falls back to GMT in Git Bash. C1 corrects it to 08:46 EST by amendment and does not edit §6,
so the frozen sha stays valid. The working rule is now plain `date` or `TZ=EST5EDT`.

**Freezing by sha and appending amendments.** Every paid study cites "protocol commit + sha256". Later facts go in
appended amendments (RR C1/C2; T2 A3-A8; T1b B1/B2) or in rulings rather than in the protocol. For example, rulings
§22.1 records the RR wrapper acceptance "so the protocol sha … cited in item 45 stays unchanged", and the T1b records
are kept beside a protocol file left unchanged (rulings "T1b records").

**Owner approvals relayed verbatim.** Each deviation entry quotes the owner's words with time and session. Item 45, for
example, cites research 08:46 EST, the PM session and the lead session, and includes the question the owner answered.
That makes approval scope checkable: "Yes, cap 150" approves a cap, not a design.

## 2. Lessons

1. **Pre-send checks against records catch what authors miss.** The C2 collision came from the run records, not
   from the protocol author's memory. Seed-label uniqueness should be a mechanical check in the wrapper, not a person's
   confirmation.
2. **"Not estimable" vs "determined but non-finite" is a validity distinction, not a formatting one.** Writing +inf as
   null with `not_estimable` would have hidden a graded result. Labels on null fields need a fixed vocabulary.
3. **Labels in end checks become claims.** "Worst-case charges" was wrong for 39 of 41 items, and it nearly fed the
   wrong figure into a credit gate.
4. **Clock provenance is part of the record.** One wrong zone turned an approval time into a five-hour error. It was
   caught only because the approval was quoted together with its time.
5. **An outcome-informed fix produces an exploratory result even when the fix is a correct bug fix.** The E32 split
   (frozen / re-analysis on the corrected build / exploratory rerun) is the model to reuse.

## 3. Keep and simplify

**Keep:**
- sha-frozen protocols with appended amendments;
- verbatim owner quotes with time, session and the question asked;
- fixed label strings for every exploratory result;
- outcome-blind rules decided on status fields;
- byte-identity proof for any analysis fix;
- reporting every version of a result side by side.

**Simplify:**
- **One amendment place per study.** Today facts are spread across protocol amendments, rulings sections, the
  deviation log and run-folder notes. RR alone touches the protocol (C1, C2), rulings §22.1 and item 45.
- **Number deviation entries when they are appended, never by reservation.** The 42, 44, 45, 43 order on main will
  confuse readers and tools.
- **Move the seed-label, time-zone and gap-label checks into the wrappers** (a refusal with an rc) and out of prose.
- **Use one word for each level of "exploratory".** For example, "RC1 (exploratory round)" vs "post-RC1 exploratory
  study", fixed in the 400 USD study protocol.
- **Use a shorter rulings format.** rulings-2026-12-10.md has 27 sections, numbered out of order (1, 1b, 1c, 2b, …),
  in 450+ lines. One dated file per decision class, or a table of ruling id, effect and superseded item, would be
  easier to audit.

## Open questions for ChatGPT

1. For a confirmatory 400 USD study, should exploratory follow-ups such as RR, T1b and T2 be pre-declared as a
   separate family in the registration, or kept wholly outside it as now?
2. Is grading the E32 primary at k = +inf ("flag nothing") the right reading of a registered candidate set? Or should a
   reviewer expect the result to be reported as degenerate and given less weight?
3. Which pre-send checks (seed-label uniqueness, clock zone, label vocabulary) are worth enforcing in code against
   the cost of more wrapper logic?
4. Is one append-only deviation log plus one rulings file per day enough for a reader to rebuild what was decided
   and when? Or is a single structured, machine-checked decision register worth the migration?
5. How should the paper word the two levels of "exploratory" (RC1 as a whole vs post-RC1 studies) so neither is read
   as confirmatory?
