# B42: owner decision packet (research, for relay through the PM)

Date: 2026-12-10 (EST). Author: research agent B42 for the research lead. Doc-only. Nothing was built, run, sent,
sealed or spent. No RC1 outcome or adherence value is stated or used. The answers are the owner's; this packet decides
nothing.

Merged from: b29 section 6 (D-1..D-12), b19 Part 3 (Q1-Q8), b14 section 11 (BQ1-BQ5), b22 section F (PB-F01..PB-F20),
b35 open point 1 (E32 part 2), b15 items that need an owner call (F2, F17, F21, F24, F25), b16 section 8 (D1-D3 and the
wording question), and the "owner decides" lines in `rulings-2026-12-10.md` (sections 20, 25, 26, 32). Each question
appears once. Where two sources asked the same thing, both ids are listed under "Sources".

**Count: 23 open decisions**, plus 1 to check before asking (section E) and 11 already answered (section F).

## How to read this

- "The 400 USD study" is the planned follow-up study (paid, new keys after Dec 13) that asks whether giving the model
  read-only song tools changes how often it writes valid sections of short songs. Arms: **P** = plan only, **P+** = plan
  plus validator feedback, **T** = plan plus read-only song tools and an on-demand draft check.
- "T6" is research's verdict that the last evidence run has ended (earliest Sun 12-13, about 08:00 EST; more likely
  11:00-15:00 EST). "X06" is the closeout checklist after T6.
- A short answer is enough: the item number plus the option letter (for example "1A, 2A, 4B"). "As recommended" for a
  whole section also works. Please give answers in the lead or PM session with the time, so they can be quoted.

## Summary table (ordered by what blocks earliest)

| # | Decision | Research recommends | Blocks | When needed |
|---|---|---|---|---|
| 1 | Main question and arms of the 400 USD study | A: tools vs feedback-only, three arms | study design, preregistration draft | now |
| 2 | Exploratory or confirmatory; where registered; who reviews | A: exploratory | preregistration draft | now |
| 3 | Who holds the sealed briefs, who holds the salt, pool size | A: fresh PM-started session; PM; keep about 215 | brief writing | now |
| 4 | E32 part 2 in the exploratory rerun | A: allow part 2 in the rerun only | E32 rerun protocol (b35) | now |
| 5 | Live re-check of the plan-length fix | B: later, on new keys, small cap | MG-1128 live check | before Sat 12-12 23:59 if on current keys |
| 6 | Model, effort, and which values are primary | A: pinned Opus, low effort, oracle values | preregistration | before the protocol is drafted |
| 7 | Song context given to all arms | A: none | preregistration | before the protocol is drafted |
| 8 | Listening in the study; drop the volunteer plan | A: optional owner session; drop volunteers | amendment and preregistration | before the protocol is drafted |
| 9 | Rerun a song once if the provider stopped it | A: yes, same cell | preregistration | before the protocol is drafted |
| 10 | Seal the two study amendments now | A: seal now, money later | amendments 005/006 | before any pilot send |
| 11 | Money and keys for the 400 USD study | A: new dated cap, new keys | paid pilot | before the pilot |
| 12 | How RC1 is closed and published | A: internal first draft only | closeout, venue work | at T6/X06 |
| 13 | Literature scope (XC-28) and the other XC-28 items | A: accept narrower scope | X06 sign-off | at X06 |
| 14 | Retire the five funding-trigger files | A: retire after quoting | docs merge (MG-1099) | after the experiments |
| 15 | Does the "bytes kept at a named commit" rule cover five pinned protocols | A: yes | docs merge | after the experiments |
| 16 | Where the 167 hand-off files go | A: engineering and PM decide | docs merge | after the experiments |
| 17 | Is trackA-commands.md frozen before Track A | A: yes, if frozen before Track A runs | docs merge, Track A | before Track A runs |
| 18 | MG-642 album-plan stage limit 4096 | A: research rules first; no change to the recorded table | post-run sweep item 7 | after Sat |
| 19 | Research ledger design | A: option C in `.autonomy/` | research ledger move | after Round 8 merges |
| 20 | Words for the REAPER Lua exception | A: give the words | DAW automation work | when that work starts |
| 21 | ScoreSpeak full text | A: supply it, or drop the citation | one citation | no deadline |
| 22 | A redesigned E52 in a later study | B: backlog only | nothing now | no deadline |
| 23 | A listener panel in a later study | B: no; keep the no-participant rule | nothing now | no deadline |

---

## A. Needed now (they block today's 0 USD design work)

### 1. The main question and arms of the 400 USD study

- **Question.** Should the study ask "do read-only song tools change how often one model writes valid sections of short
  songs?", comparing tools (T) with plan plus feedback (P+), with a plain plan arm (P) beside them?
- **Why it matters.** Every later step (briefs, settings, cost table, preregistration) follows from this. A red team
  found that "tools" bundles several changes; the P+ arm separates feedback from song reading. The price of fitting
  400 USD is a narrow title: one model, one route, one four-track template, low effort, about one minute per song.
- **Options.**
  - A. Three arms (P, P+, T), main contrast T vs P+, fall back to two arms (P+, T) if the pilot shows cost is high.
  - B. Two arms only (P+, T) from the start, at a larger number of songs.
  - C. Keep the older question (the earlier H2/H3 scoped-editing study) as the main question instead.
- **Research recommends A.** It answers the tools question cleanly and still fits 400 USD at planning prices; the older
  question stays a candidate for later.
- **Blocks.** Design freeze, preregistration draft (R19-28), amendment B. Critical-path step 2.
- **Sources.** b29 D-1; b19 Q7, Q8, sections 2.1, 2.12; b22 PB-F04, PB-53; b15 F2, F21; 13.R3 6.1.

### 2. Exploratory or confirmatory, where it is registered, and who reviews it

- **Question.** Is the study labelled exploratory (estimates with intervals, no "proved" wording) or confirmatory (a
  stated hypothesis, alpha and power, registered outside the project before the pilot)? Where is it preregistered, and
  who is the independent research and statistics reviewer?
- **Why it matters.** The owner's earlier wish was to "prove" that tools help. An exploratory study cannot prove it. A
  confirmatory one can make that claim, but needs outside registration (for example OSF) before the pilot, analysis
  code frozen by hash, and design fixes first.
- **Options.**
  - A. Exploratory; preregistered as a private timestamped commit; reviewer named later by the owner.
  - B. Exploratory, but also registered publicly (for example OSF).
  - C. Confirmatory, registered publicly before the pilot, with a named reviewer.
- **Research recommends A.** The 400 USD budget and one-model scope suit an estimate, not a proof; B is a cheap upgrade
  if a public record is wanted.
- **Blocks.** Preregistration (PB-60); the abstract wording.
- **Sources.** b29 D-2; b19 Q1; b22 PB-F03; b15 F17 and section 6.

### 3. Who holds the sealed briefs, who holds the salt, and how many briefs to seal

- **Question.** The study needs a fresh set of song briefs that nobody running the study has seen. Who keeps them (the
  "custodian")? Who draws the random value (the "salt") that picks which briefs are used? Should about 215 briefs be
  sealed even if the study uses fewer than 150?
- **Why it matters.** If the people who run or analyse the study see the briefs early, the result can be bent without
  anyone meaning to. Brief writing cannot start until the custodian is named.
- **Options.**
  - A. Custodian: a fresh agent session started by the PM for this job only, with the owner as fallback. Salt: the PM.
    Pool: keep about 215 (unused briefs stay sealed for a later study).
  - B. The owner is the custodian; the PM holds the salt; pool about 215.
  - C. As A, but seal only as many briefs as the study needs.
- **Research recommends A.** It keeps the research lead and engineering away from brief text and costs the owner no
  time. (b19 later moved to grid-made briefs, main set 78; the custody rules stay the same.)
- **Blocks.** Brief authoring kit and sealing (PB-55).
- **Sources.** b29 D-8; b14 BQ1-BQ3; b22 PB-F07. BQ4 and BQ5 are research rulings and need no owner answer.

### 4. E32 part 2 in the exploratory rerun

- **Question.** E32 (the album reuse check) will be rerun as an exploratory line after the Round 8 album-route fix
  (MG-1111). Should that rerun include part 2, which was declared not run in RC1?
- **Why it matters.** The fix only affects part 2. Without part 2, the rerun is only a repeat of part 1 and adds little;
  research would then drop it or keep it as a short reproducibility note. Either way, the RC1 record's part 2 stays
  "declared not run".
- **Options.**
  - A. Allow part 2 in the exploratory rerun only.
  - B. Keep part 2 not run; run part 1 only as a short reproducibility note.
  - C. Keep part 2 not run and drop the rerun.
- **Research recommends A.** It is offline, costs 0 USD, and is the only version that measures what the fix changed.
- **Blocks.** Further work on the b35 rerun protocol (PB-08). The rerun itself waits for MG-1111 to pass on a main gate.
- **Sources.** b22 PB-F15; b35 section 3 and open point 1; rulings section 25 (ii).

### 5. A live re-check of the plan-length fix (MG-1128)

- **Question.** Should a small paid live check of the Round 8 plan-length fix get a spending cap? The check reruns five
  briefs whose plans were cut off, at 3 seeds each, and the other 15 briefs once.
- **Why it matters.** Offline tests prove the code path. Only a live run shows whether real plans now fit. It is a
  check, not evidence, and is reported apart from every other run.
- **Options.**
  - A. No live check; offline tests only.
  - B. Run it later on the new keys, after Round 8 merges, under a small cap that research and the lead price first from
    a dry run.
  - C. Run it before Sat 12-12 23:59 on the current keys, from the MIDI share.
- **Research recommends B.** The current keys belong to the registered runs first, and the fix reaches main only after
  the experiments end.
- **Deadline.** Option C is only possible before the current keys expire (Sat 12-12 23:59 EST).
- **Sources.** b22 PB-F19, PB-27; b6 section 9 (L1, L2).

## B. Needed before the study protocol is drafted (0 USD; they block the preregistration draft)

### 6. Model, effort, and which values count as primary

- **Question.** Which model and effort level are pinned for the study? Are the primary numbers computed by the
  independent checker (the "oracle") or by the product itself?
- **Why it matters.** Medium effort is closer to an earlier run but costs more and roughly halves the number of songs.
  Using the independent checker keeps the product from grading its own work.
- **Options.**
  - A. The newest Opus pinned by id at freeze, effort `low` (stated as a limit), primary values from the oracle.
  - B. As A, but effort `medium` (fewer songs).
  - C. As A, but product values primary.
- **Research recommends A.** Low effort fits the budget with room for enough songs, and the oracle keeps the measure
  independent.
- **Sources.** b29 D-4; b19 Q3; b22 PB-F05; b15 F11.

### 7. What song context all arms receive

- **Question.** Do all arms get no song context (as the product ships), or all get the song's chords?
- **Why it matters.** With no context, the tools add information as well as checking. With chords for everyone, the
  tools add only note reading and checking. A separate arm for this is not affordable.
- **Options.** A. `none` in all arms, stated as a limit. B. `chords` in all arms.
- **Research recommends A.** It matches how the product ships, and the limit is stated plainly.
- **Sources.** b29 D-5; b19 Q4; b15 F2.

### 8. Listening in the study, and removing the volunteer plan

- **Question.** Keep an optional owner-only blind listening session in the study (at most 60 minutes, counts only)? And
  remove the old plan for volunteer listeners (O07) by a forward-looking amendment?
- **Why it matters.** The project has a no-participant rule, so volunteers would conflict with it. One owner listener is
  too small to support any claim, so the session can only be a labelled side note.
- **Options.**
  - A. Keep the optional owner session, labelled "conditional on both songs passing", never in the abstract; remove O07.
  - B. Drop listening from the study; remove O07.
  - C. Keep O07 (volunteers), which needs a change to the no-participant rule.
- **Research recommends A.** It matches the owner's earlier approval of limited owner listening (section F) and keeps the
  no-participant rule.
- **Sources.** b29 D-7; b19 Q6; b22 PB-F06; b15 F24, F25.

### 9. Rerun a song once if the provider stopped it

- **Question.** If the provider (not the model) stops a song, for example a billing refusal, may that song be rerun once
  as the same cell? Nothing is ever resent inside a run.
- **Why it matters.** Without this, provider problems count against an arm and can bias the comparison.
- **Options.** A. Yes, once, same cell, logged. B. No, count it as a failure.
- **Research recommends A.** It is the owner's standing key-switch rule (section F) applied to the new study; this is
  a one-word confirmation for the new protocol.
- **Sources.** b29 D-6; b19 Q5; rulings section 32 update 2.

### 10. Seal the two study amendments now

- **Question.** Should research seal amendment A (expected 005: the earlier F2 family and arm D released as "not run,
  re-scoped") and amendment B (expected 006: the study protocol and its funding triggers) now, with the money decided
  later?
- **Why it matters.** Sealing before any pilot result shows the rules were fixed in advance. The amendments need the
  owner's quoted words and time.
- **Options.** A. Seal both now; decide money at the funding step. B. Seal both only when the money is approved.
- **Research recommends A.** Early sealing costs nothing and strengthens the record.
- **Blocks.** PB-58; then the pilot.
- **Sources.** b22 PB-F01, PB-58; b29 D-3.

### 11. Money and keys for the 400 USD study

- **Question.** After the current keys expire on Dec 13, which new keys and which 400 USD cap (with date) are activated,
  and which provider terms apply per key? Should the study quote the old funding-trigger files and amendments 001-004
  word for word (with commit and sha256) and delete the unused draft of amendment 003?
- **Why it matters.** No paid pilot can start without new keys and a dated cap. Planned split: 40 USD reserve, pilot
  capped at 50 USD, the rest for the main run with 10% for reruns.
- **Options.**
  - A. A new dated 400 USD cap and new keys after Dec 13, split as above; quote the old files; delete the 003 draft.
  - B. As A, but a smaller first cap for the pilot only, the rest approved after the pilot triggers.
  - C. Defer the study.
- **Research recommends A.** The pilot triggers already stop the study if cost or noise is too high, so a single cap is
  safe.
- **Blocks.** The paid pilot (PB-61), critical-path step 10.
- **Sources.** b29 D-3; b19 Q2, section 2.9; b22 PB-F02.

## C. Needed at T6 and the X06 closeout (from Sun 12-13)

### 12. How RC1 is closed and published

- **Question.** Is RC1 finished as one internal first draft, not submitted anywhere, with any later reuse needing owner
  approval?
- **Why it matters.** It sets the closeout scope and holds back venue work until the owner decides.
- **Options.** A. Internal first draft only; no submission; later reuse by owner approval. B. Prepare RC1 for a venue now.
- **Research recommends A.** RC1 is exploratory; the new study is the better candidate for publication.
- **Blocks.** R19-30 venue work; closeout framing.
- **Sources.** b29 D-9; 13.R3 6.2.

### 13. Literature scope (XC-28) and the other XC-28 items

- **Question.** Accept the narrower literature audit (every counted link read at its source, 527 opposing entries
  checked, not all 807 archive PDFs read in full)? The same XC-28 packet also asks about the three sealed-set skips
  (E43, E63, MG-776), the Track C1 ledger gap, parked CUT decisions and the open reviews.md items.
- **Why it matters.** The review counts as complete only when the full audit is done or the owner accepts the narrower
  scope.
- **Options.**
  - A. Accept, stated as one limitation sentence; targeted reading moves to the 400 USD study (no delay).
  - B. As A, plus check the 12 newer opposing entries (a few agent hours).
  - C. Read all 807 first (several agent days; delays X06).
- **Research recommends A.** RC1 is internal and never submitted, so a full read costs days for little gain.
- **Blocks.** X06 sign-off (XC-29) and the doc cut.
- **Sources.** b22 PB-F18; `xc28-literature-scope-question.md`; a4 section 6.2 item 21.

### 14. Retire the five funding-trigger files

- **Question.** Once the study protocol quotes them word for word, do the five old funding-trigger files retire (research
  stays at 19 files), or stay until the study ends (24 files)?
- **Options.** A. Retire after quoting, by owner amendment. B. Keep until the study ends.
- **Research recommends A.** The bytes stay verifiable at a named commit, and the file count stays within the cap.
- **Sources.** b22 PB-F09; b1 section 6 Q1; b29 D-3, D-11.

### 15. The "bytes kept at a named commit" rule and five pinned protocols

- **Question.** Does rulings section 26 item 3 (bytes kept at a named commit plus a row in the locator table) also cover
  the five protocols pinned by deviation entries: rc1-supplement-spend-plan.md, midi-lane-studies-protocol.md,
  t2-order.txt, t1b-protocol.md, rr-replication-protocol.md?
- **Options.** A. Yes (research stays at 19). B. No, they stay as files (24).
- **Research recommends A.** They are working files pinned by hash, the same case item 3 was written for.
- **Sources.** b22 PB-F10; b1 section 6 Q2; b29 D-11.

### 16. Where the 167 hand-off files go

- **Question.** The 167 files outside the research set (largest groups: reference/ 67, cycles/ 32): engineering and the
  PM decide where they go. Does the owner confirm that?
- **Options.** A. Engineering and the PM decide. B. The owner decides.
- **Research recommends A.** They are not research files; research takes no position on the manual.
- **Sources.** b22 PB-F11; b1 section 6 Q3; b29 D-11.

### 17. Is trackA-commands.md frozen before Track A runs?

- **Question.** If the Track A command file is frozen before Track A runs, it joins the pinned set until the Track A
  record exists.
- **Options.** A. Yes, freeze it before Track A. B. No, it stays a working file.
- **Research recommends A**, if Track A runs at all before X06.
- **Deadline.** Before Track A runs.
- **Sources.** b22 PB-F12; b1 section 6 Q5; b29 D-11.

### 18. MG-642 album-plan stage limit of 4096

- **Question.** Do you approve a change to the stage table of a recorded experiment (MG-642) to raise its album-plan
  output limit of 4096?
- **Why it matters.** It changes a recorded experiment, so it needs research's ruling first and then the owner.
- **Options.** A. No change to the recorded table; any new limit applies to new runs only. B. Change the recorded
  table, with a deviation entry.
- **Research recommends A** (provisional: research's ruling comes first, as SWEEP item 7 requires).
- **Blocks.** Post-run sweep item 7 (PB-44). After Sat.
- **Sources.** b22 PB-F16, PB-44.

## D. Needed after Round 8 merges into main

### 19. Research ledger design

- **Question.** How is the research ledger kept? Option C: a separate research ledger with ids mirrored to engineering
  ids. Where does the file live? Do new research specs follow OD-R8-5 (kept on branches, removed before merge)? Does
  "specs" in CLAUDE.md's research section mean MG specs only (so `specs/rp-*` stay allowed)?
- **Options.**
  - A. Option C in `.autonomy/research-ledger.json` (if engineering hosts it); yes to OD-R8-5 from the first new
    research feature after Round 8 merges; yes, "specs" means MG specs.
  - B. As A, but the file stays at `docs/lab/paper/ledger.json` (+1 doc).
  - C. Option A (keep the current separate ledger, no checks) or option B (research inside the engineering ledger).
- **Research recommends A.** It adds a checkable close record without importing engineering gates.
- **Sources.** b29 D-10; b16 section 8 (D1-D3, wording); b22 PB-F08, PB-51.

### 20. Words for the REAPER Lua exception

- **Question.** Will you give, in the lead session, the words for a CLAUDE.md exception that allows REAPER Lua scripts
  for automated DAW work?
- **Why it matters.** The owner ruled out manual DAW steps; automation needs REAPER scripts, and CLAUDE.md can only
  carry an exception in the owner's own words.
- **Options.** A. Give the words now. B. Later, when DAW work (MG-1088..1091) is scheduled. C. No exception.
- **Research recommends B.** Nothing in the evidence lane needs it before then.
- **Sources.** b22 PB-F14; S13 section 6, section 8 decision (4).

## E. No deadline

### 21. ScoreSpeak full text

- **Question.** Can you, or someone with library access, supply the ScoreSpeak full text? Automated fetches were refused.
- **Options.** A. Supply it. B. Drop the citation until it can be read.
- **Research recommends A** if easy; otherwise B. Nothing is cited unread.
- **Sources.** b22 PB-F17, PB-48.

### 22. A redesigned E52 in a later study

- **Question.** E52 stopped because its data had fewer clusters than its method needs (the registered "not run"
  stands). Is a redesigned E52 with enough clusters wanted in a later study?
- **Options.** A. Yes, plan it for the next study. B. Keep it in the backlog only.
- **Research recommends B.** It is a design finding; the 400 USD study has a different question.
- **Sources.** b22 PB-F20; rulings section 38.

### 23. A listener panel in a later study

- **Question.** A red team noted that only a panel of listeners could answer "do tools make better songs" directly. That
  needs a change to the no-participant rule. Should it be considered for a later, separate study?
- **Options.** A. Yes, consider it later (needs ethics wording, a fixed panel and a separate budget). B. No; keep the
  no-participant rule.
- **Research recommends B.** The standing rule holds; the owner can reopen it at any time.
- **Sources.** b15 F25 and section 8 option D.

---

## Check before asking

- **O's no-go time** (b29 D-12; b22 PB-F13; S13 decision (1); research's earlier suggestion: no-go Fri 18:00, money
  back to the frozen lane). Since then research gave O its GO (rulings sections 39 and 43) and the owner set O's key
  split (section F). b29 says do not re-ask if already resolved. The PM should check whether the owner gave a no-go time;
  ask only if O has not started and no time was given.

## F. Already answered (do not ask again)

| Topic | Owner's words | Time and place | Source |
|---|---|---|---|
| Round 8 merges into main after the experiments | "round8 can merge into main after the experiments are done, while the midi run is happening..." | 12-09 ~20:45 EST, PM session; confirmed in the lead session, "Yes, amend it" | CLAUDE.md |
| Nine corpus entries released | "Run as frozen (Recommended)" | 12-09 21:44 EST, PM session | rulings section 19 |
| E32 re-analysis | "for e32 go with whats receommneded" | 12-10 09:22 EST, PM session | rulings section 25 |
| E32 deviation item 46 | "Yes, append and run (Recommended)" | 12-10 10:28 EST, lead session | rulings section 29 |
| Docs merge map (MG-1099) | "Count them"; "researches merge plan, but dont lose the assertion outline"; "Count after fixing (Recommended)" | 12-10 09:26 EST, PM session | rulings section 26 |
| Listening time limit | 60 minutes | 12-10 ~10:59 EST | b22 section F |
| Owner-only blind listening (O4) | "Yes, limited evidence" | 12-10 11:01 EST | b22 section F |
| O-min | "Fold into O"; "Tools off if ready, else 2" | 12-10 11:04 and 11:08 EST | b22 section F |
| Key split for O | "as recommended" | 12-10 11:07 EST, lead session | rulings section 33 |
| Continue after a refused key | "restart the runs with the next key, dont lose any work" | 12-10 ~10:52 EST, research session | rulings section 31 update |
| Automatic key switch and rerun of refused cells | "next time we run into our spending limit for key 3, automatically switch to key 4 and repeat the runs to not lose any work"; then "Yes, add it (Recommended)" | 12-10 ~10:56 EST, PM session (the PM's log; CLAUDE.md corrected from ~11:10 at 1c5fcbf2a); 11:01 EST, lead session | CLAUDE.md; rulings section 32 update 2 |

Note: the RC1 assertion outline is kept whole; any change to its shape is a separate owner decision (rulings section 26
item 8). No change is proposed here.

## Sources

`agents-1210b/b29-13r3-research-response.md` sections 3, 5, 6; `b19-study400-design-v2.md` sections 2.9-2.12, Part 3;
`b14-study400-brief-set-protocol.md` section 11; `b22-post-run-backlog.md` sections A, C, E, F and the critical path;
`b35-e32-exploratory-rerun-protocol-draft.md` sections 3, 8, open points; `b15-redteam-study400-design.md` F2, F11,
F17, F21, F24, F25, sections 6, 8; `b16-research-ledger-speckit-design.md` section 8; `b6-plan-token-failures.md`
section 9; `../xc28-literature-scope-question.md`; `../rulings-2026-12-10.md` sections 19, 25, 26, 29, 31-33, 38, 39,
43; `../steer13/s13-claude-opening.md`.
