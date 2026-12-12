# Owner decision packet: the 30 "decide" items of the research ledger

Research draft, 2026-12-12 (EST). Doc-only: nothing was built, run, sent or spent, and `docs/lab/paper/ledger.json` was
not edited. Source: the 30 items with `"action":"decide"` in `docs/lab/paper/ledger.json`. Evidence paths and line
numbers are read at each item's rev, `f91f77541` (`git show f91f77541:<path>`). Sources under steer.md, Codex wave or
exchange rows and docs/lab/owner were not opened; those cards say "source not open to research" and go by the claim.

## Summary

- 30 cards. By recommended route: 11 need the owner's words, 14 research can close, 4 the lead or engineering can
  rule, 1 closes as a duplicate (RP-350 into RP-754).
- Owner's words needed (most urgent first): RP-701 (Qwen stratum, chord-only kind), RP-393 (literature scope, X06),
  RP-487 (publication and deposit), RP-376 (does the one-hour listening count as evidence), RP-723 (ledger design,
  D-10), RP-743 (licence table, rights prompt), RP-754 (two quick human checks), RP-711 (REAPER Lua wording),
  RP-758 (classic window vs Studio 2.0), RP-757 (empty neto2026.pdf), RP-323 (b42 item 15).
- Research can close: RP-267, 416, 380, 381, 382 (owner confirms the list in one line), 488, 603, 712, 645, 389, 442,
  329, 651, 776.
- Lead or engineering rules: RP-724, 761, 694, 773.
- Already ruled in part, so those findings close now: RP-701 (exploratory, dev briefs), RP-487 (OD-4 hold; bin-root
  copy rule), RP-376 (one-hour cap), RP-761 (Mac branch), RP-757 (evidence backup), RP-442 (lead decision D4),
  RP-488 (no second paid study).
- Rejected ideas (RP-777): see [rejected.md](rejected.md): 119 rows, 108 confirm, 7 ask the owner, 4 reopen.

## How to answer

Give the item number and an option letter (for example "RP-701 A, RP-393 A"), or "as recommended" for a group, in the
lead or PM session with the time, so the answer can be quoted.

---

## Cards, highest value first

### 1. RP-701 Study-400 design asks

- **Question.** Which open design asks go into the 400 USD study protocol before it is frozen?
- **Options.** A: research writes the mechanical asks into the protocol; the owner rules on the Qwen stratum and the
  chord-only kind. B: adopt all ten asks, including the chord-only kind. C: defer every ask to after the freeze.
- **Recommendation.** A. Unit fields, the [2,2,2] fixture, fixed grammar weights, offline drand check and "no-offset
  line is unreadable" are rule text with no owner choice. Drop the chord-only kind: the owner already chose S-12
  option B (no chord symbols in export), so no independent labeller exists. Allow the 0 USD Qwen stratum only as a
  separately labelled exploratory table.
- **Evidence.** `docs/lab/research-review-audit/study400-owner-packet-1.md:134` "It needs an independent chord labeller
  from notes"; `docs/lab/paper/candidate-studies.md:135` (S-12 "DECIDED option B by the owner").
- **Effect and who acts.** A: research edits the protocol draft; engineering confirms tempo rounding and the drand
  check (`mg_evidence`); the owner gives two words (Qwen yes or no, chord-only drop). B: needs a new engineering row.
- **Owner ruled?** In part: "Exploratory, dev briefs" (2026-12-09,
  `docs/lab/research-review-audit/steer13/s8-next-studies-budget.md:9`). The Qwen and chord-only asks are open.

### 2. RP-393 Narrowed literature-audit scope (XR-25, XC-28)

- **Question.** Does the owner accept that the audit covered only counted links and checked contrary entries, not all
  807 archive PDFs?
- **Options.** A: accept, state it as a limitation, and research checks the 12 newer contrary entries (0 USD). B:
  accept without the extra check. C: reject and audit all 807 PDFs before X06.
- **Recommendation.** A. The limitation sentence is already in the manuscript; the 12-entry check is small. C would
  cost days and delay X06 for links that carry no counted claim.
- **Evidence.** `docs/lab/paper/reviews.md:550` "Owner acceptance of the narrowed literature-audit scope";
  `docs/lab/research-review-audit/xc28-literature-scope-question.md:5-27` (paste-ready question).
- **Effect and who acts.** A: owner says "accept"; research checks 12 entries and closes the X06 row. C: research
  re-reads 807 PDFs.
- **Owner ruled?** No. `agents-1210b/b73-rev-status.md:73` lists it as "waiting on owner" (b42 item 13). RP-757's
  XR-25 part is the same question: answer once, close both.

### 3. RP-487 Publication and archival deposit path

- **Question.** What is published, where, with which persistent identifier and which legal statements?
- **Options.** A: internal first draft only now; deposit, venue and AI Act statement decided before any submission.
  B: public preprint plus a Zenodo or Software Heritage deposit now. C: no publication plan until the 400 USD study.
- **Recommendation.** A. The release is on hold (OD-4), and the RC1 runs are exploratory. A deposit plan (identifier,
  BagIt or RO-Crate manifest, anonymised for review) can be written now at 0 USD and used later.
- **Evidence.** `docs/lab/reference/guides/build.md:216` "stays on hold (owner decision OD-4): no tag, no release."
- **Effect and who acts.** A: research drafts the deposit plan and the Art. 50(2) sentence; the owner rules again at
  submission. B: the owner authorises publication, which is a real blocker under CLAUDE.md.
- **Owner ruled?** In part. OD-4 holds the release. Copying the bin-root folder, record and freeze-env.json to the
  private results repo is already the rule (`docs/lab/round7/baseline-readiness-note.md:150-151`): close that finding.
  The clean-VM check moves to RP-754.

### 4. RP-376 Owner blind listening session

- **Question.** Does the owner's one-hour listening session count as limited evidence, and on which render and excerpt
  choices does it run?
- **Options.** A: yes, as owner-only, descriptive, blind evidence (draft amendment O4), with sourced fade, excerpt and
  loudness choices. B: run it as a private sanity check only, never cited. C: no session.
- **Recommendation.** A. The owner already plans to listen and capped it at one hour. Recording it blind, with the key
  outside the folder, costs nothing more and lets the paper say what was heard, without any panel claim.
- **Evidence.** `docs/lab/research-review-audit/listening-plan-owner-60min-draft.md:6-7` "i dont wanna spend more than
  1 hour listening to songs".
- **Effect and who acts.** A: owner says "counts as limited evidence"; research appends O4, sources the 15 ms fade and
  the BS.1770 pure-tone caveat; engineering finishes the packet tool (MG-1140) and kit (MG-1045). B or C: research
  drops O4.
- **Owner ruled?** In part: the session and its one-hour limit (2026-12-10). Whether it counts as evidence is open.

### 5. RP-723 Research ledger shape, home and checks

- **Question.** Should research keep its own ledger, where should it live, and what checks it?
- **Options.** A: option C: separate RP ledger, all eight Spec Kit skills, file moves to `.autonomy/research-ledger.json`
  after Round 8 merges, one read-only check plus a `source: RP-NNN` lint. B: one shared ledger with two id spaces.
  C: keep it as it is in `docs/lab/paper/ledger.json` with no check.
- **Recommendation.** A. No tool reads the file today and it has drifted before. A read-only check is cheap and catches
  planted bad copies. Keep the file in place until Round 8 merges, because the owner just loaded 519 items into it.
- **Evidence.** `docs/lab/research-review-audit/agents-1210b/b16-research-ledger-speckit-design.md:24` "No tool, test
  or script reads it."
- **Effect and who acts.** A: owner gives D-10 words; engineering adds the check and lint under a new MG id; research
  moves the file once. B: both ledgers and mg_ledger change.
- **Owner ruled?** No (b42 item 19, "after Round 8 merges"). The 2026-12-12 split (commit 59311c244) used the current
  file but did not rule on its home. Retiring spec folders already has an owner rule (CLAUDE.md Spec Kit section).

### 6. RP-743 Rights, licences and personal data

- **Question.** Are rights to send material, artifact licences and personal details handled before sending or release?
- **Options.** A: a licence table per artifact class (MIT code, provider terms for model output, SoundFont licences)
  plus a "may you send this?" prompt and a brief personal-data flag as new MG ids. B: licence table only, product
  unchanged. C: defer to release time.
- **Recommendation.** A for the table now, product prompts as MG ids after the runs. Consent to send is not a licence
  check, and the X8 plans and MIDI cannot be released without stated terms. Rater data stays aggregate-only by default.
- **Evidence.** `docs/lab/paper/archive/review-wave2/law.json:38` "Under which terms will the X8 plans and realised MIDI
  be released".
- **Effect and who acts.** A: owner approves the table and the prompt; research drafts the table; engineering builds the
  prompts with tests. B: research only.
- **Owner ruled?** No.

### 7. RP-754 Checks that need a person or a real environment

- **Question.** Which human-only checks does the owner run, and which are ruled out?
- **Options.** A: owner runs the two quick checks (second Windows account cannot open transcripts; preview audible on
  speakers, about 15 minutes); clean-VM launch waits for a release; lead runs an overnight campaign and records it;
  Claude Desktop handshake and MG-609 screenshots stay pending. B: rule all out as stated limitations.
- **Recommendation.** A. The two quick checks close long-standing "owner-only" lines in two guides. The others need a
  release, a free night or a capture run.
- **Evidence.** `docs/lab/reference/guides/privacy-security.md:199` "A real check with a second Windows account ... is
  owner-only".
- **Effect and who acts.** A: owner (two checks), lead (campaign), engineering (MG-609 captures); research records the
  dated results in the guides. B: research words the limitations.
- **Owner ruled?** No.

### 8. RP-711 Rules still to write into CLAUDE.md

- **Question.** Which process rules should CLAUDE.md gain or be reshaped into?
- **Options.** A: owner gives the words for the REAPER Lua host-script exception now; the lead adds one tested holdout
  search helper; lead and research agree the quiet-window message; the rule-card rewrite waits for the next release
  candidate. B: rewrite CLAUDE.md as dated rule cards now. C: leave CLAUDE.md as it is.
- **Recommendation.** A. The Lua exception is approved as a plan choice but CLAUDE.md does not name it, and DAW
  automation cannot start without it. The pathspec trap makes holdout searches silently cover nothing, so a helper
  is a safety fix. A full rewrite is large and fits the parked documentation work.
- **Evidence.** `docs/lab/research-review-audit/steer13/s6-product-direction.md:55` "The Lua exception. It is approved
  as a planning choice (12.4 Q4)."
- **Effect and who acts.** A: owner (Lua words), engineering (helper), lead and research (message format). B: owner
  approves a large CLAUDE.md change.
- **Owner ruled?** In part: the Lua exception is approved as a plan choice; its CLAUDE.md wording is not.

### 9. RP-724 Role-tools-off mode on main

- **Question.** Should the tested `--role-tools off` mode move to main so tools-on and tools-off runs share one binary?
- **Options.** A: merge it to main with result recording and refusal tests (invalid combinations exit 2, nothing sent).
  B: retire the branch.
- **Recommendation.** A. The 400 USD study compares tool use with plan-only arms, and that comparison is cleaner on one
  binary. The change is two files, already reviewed by research.
- **Evidence.** `docs/lab/research-review-audit/agents-1210b/b32-disclosure-items-35plus.md:259` "O-min = T0
  (`--role-tools off`) on binary 65bcd68d7".
- **Effect and who acts.** A: lead merges it under a new MG id through a batch gate. B: lead deletes the branch.
  The acceptance allows a lead ruling, so no owner words are needed.
- **Owner ruled?** No; a lead ruling is enough.

### 10. RP-758 Product scope options and small fixes

- **Question.** Which optional product directions and small fixes get scheduled?
- **Options.** A: fix the key-ring bug now (lead); owner rules on keeping both the classic window and the Studio 2.0
  shell; iOS front end and visual bridges go to the backlog. B: schedule all four. C: decline all.
- **Recommendation.** A. The key-ring fix is small: `real_validation connect` without `--preflight` ignores the key
  ring, unlike bench and aisong. iOS has no `QProcess` and VisualCore is not on the host, so both are large and
  untestable now. Two GUI shells is a real product choice.
- **Evidence.** `docs/lab/engineering/idea-inventory/parts/round8a/missing.md:81` "no decision on keeping both the
  classic window and the Studio 2.0 shell."
- **Effect and who acts.** A: lead (key-ring MG id), owner (shell choice). B: engineering takes two large features.
- **Owner ruled?** No.

### 11. RP-757 Paper and research-docs housekeeping

- **Question.** Which paper chores remain, and which need the owner?
- **Options.** A: owner replaces the empty `neto2026.pdf` in the private MG-doc repo (or says "drop it"); XR-25 is
  answered under RP-393; research does the rest (ledger baselines, RP-105 title, artifact manifest from a committed
  generator, header convention). B: research also stops tracking generated views (sources.csv, SOURCES.md, matrix).
- **Recommendation.** A. Only the owner can write to MG-doc. B touches tracked files other tools read, so it belongs
  with the parked documentation work, not now. The evidence backup rule (robocopy /E into MidiGenesis-out) is already
  the PM's standing rule: close that finding.
- **Evidence.** `docs/lab/paper/reviews.md:93-94` "Open: the empty `neto2026.pdf` in MG-doc (owner's private
  repository)."
- **Effect and who acts.** Owner: one PDF or "drop". Research: chores in scoped commits. Engineering: none.
- **Owner ruled?** No for the PDF and XR-25. Yes for the backup (`docs/lab/agents/project-manager.md:47-50`).

### 12. RP-323 Docs merge and placement of paper inputs

- **Question.** Does the "bytes kept at a named commit" rule cover the five pinned protocols, and where do the 167
  hand-off files and the paper inputs go?
- **Options.** A: yes for the five protocols; engineering and the PM place the 167 hand-off files; each paper input is
  placed by the rev16 table and removed only after its readers are repointed. B: the five protocols stay as files.
- **Recommendation.** A. The five are working files pinned by hash, the case the rule was written for. The prompt-kit
  index and the MG-621 note are already merged into living docs (2026-12-10), so that finding can close.
- **Evidence.** `docs/lab/research-review-audit/agents-1210b/b42-owner-decision-packet.md:42` "Does the "bytes kept
  at a named commit" rule cover five pinned protocols | A: yes".
- **Effect and who acts.** A: owner says "15A"; engineering and PM place the hand-off files; research repoints and
  places the paper inputs after the experiments.
- **Owner ruled?** No for item 15 and 16. Read-only placement (RO) already follows owner Q3 option A
  (`docs/lab/research-review-audit/rev16-placement-extra.md:25`).

### 13. RP-761 Process residuals for closeout

- **Question.** Which process steps remain before the closeout, and who decides them?
- **Options.** A: close the Mac-branch finding (already ruled); the lead merges duplicate memory notes and removes the
  two offline execution-root worktrees after closeout; the one-or-two-ledgers question goes to RP-723. B: hold all
  for an owner ruling.
- **Recommendation.** A. These are routine lead tasks except the ledger question, which RP-723 already carries. The
  two "second reading" rows repeat the first three and close with them.
- **Evidence.** `docs/lab/agents/engineering-lead.md:44-45` "The owner confirmed (17:20) that this branch is never
  merged into main".
- **Effect and who acts.** Lead: memory index and worktree removal (no holdout paths touched). Owner: none beyond
  RP-723.
- **Owner ruled?** Yes for the Mac branch. The ledger question is open under RP-723.

### 14. RP-350 Two-account transcript check

- **Question.** Can another Windows account open the encrypted transcripts?
- **Options.** A: close RP-350 as a duplicate and answer it under RP-754. B: keep it as its own item.
- **Recommendation.** A. RP-754 finding 1 cites the same three lines and asks the same owner-only check.
- **Evidence.** `docs/lab/reference/guides/privacy-security.md:199` "A real check with a second Windows account ...
  is owner-only".
- **Effect and who acts.** Research marks it a duplicate; the owner's answer under RP-754 closes both.
- **Owner ruled?** No (same as RP-754).

### 15. RP-267 Optional offline engine seeds 6-10 for RP-031

- **Question.** Should the 0 USD offline engine seeds 6-10 run after R-6 ends?
- **Options.** A: adopt; the lead runs them offline after R-6, outside any quiet window, and research reports them as
  descriptive. B: decline and state seeds 1-5 only.
- **Recommendation.** A. They cost no money and widen the realisation table. They must not overlap a quiet window or
  the paid lanes.
- **Evidence.** `docs/lab/research-review-audit/x06-research-closeout-checklist.md:258` "research decides on the
  optional 0 USD engine seeds 6-10 after R-6 has ended."
- **Effect and who acts.** Research records the decision; the lead runs the seeds. No owner words needed.
- **Owner ruled?** Not needed: the checklist gives the decision to research.

### 16. RP-416 Anytime-valid sequential stop rule

- **Question.** Should studies adopt an anytime-valid sign e-process for optional stopping?
- **Options.** A: do not adopt now; record the null simulation and keep it for an optional paid arm. B: adopt and open
  an `mg_evidence` item.
- **Recommendation.** A. The 400 USD study is exploratory with intervals and no alpha, so no arm needs an early stop.
  MG-761 stop rules are a different construct. Reopen if a later confirmatory study has an optional paid arm.
- **Evidence.** `docs/lab/eng-support/opportunities-c.md:134` "rejection rate <= 0.05 plus Monte Carlo error over
  10,000 runs" (the acceptance test).
- **Effect and who acts.** Research records "not adopted" with the reopen condition. B: engineering builds and tests
  the e-process.
- **Owner ruled?** Not needed: the acceptance gives the decision to research.

### 17. RP-380 Perceptual questions answerable only by listening

- **Question.** Which perceptual claims can an owner blind A/B settle under the no-participant rule?
- **Options.** A: research sorts the nine questions: those that fit the owner's one-hour session (RP-376) go there;
  the rest are recorded "not answerable: no-participant rule". B: record all nine as not answerable.
- **Recommendation.** A. One hour holds a few short A/B pairs (for example open vs closed phrase endings, hook
  audition), not musician discrimination or orchestration-naming tasks.
- **Evidence.** `docs/lab/reference/root/README.md:73` "no listening study was run and none is claimed".
- **Effect and who acts.** Research writes the dispositions; the owner listens only inside RP-376.
- **Owner ruled?** Yes, the governing rule: no participant study. No new words needed.

### 18. RP-381 Selection and ranking against human judgement

- **Question.** Do selection, ranking and critique match human judgement, with missing judgements counted?
- **Options.** A: research gives each of the ten comparisons an offline proxy (fixture, ranked baseline, paired seeds)
  or "blocked: no-participant rule"; missing judgements are reported. B: mark all ten blocked.
- **Recommendation.** A. Several have honest offline proxies (brief as the unit with paired seeds; minimum structure vs
  named form). Musician floors, polarised raters and generator-vs-reference listening stay blocked.
- **Evidence.** `docs/lab/research-review-audit/agents-1210b/b42-owner-decision-packet.md:50` "B: no; keep the
  no-participant rule".
- **Effect and who acts.** Research only. No owner words needed.
- **Owner ruled?** Yes, the governing rule.

### 19. RP-382 Musician-facing workflow questions

- **Question.** Which musician-facing workflow questions get an offline proxy, and which stay blocked?
- **Options.** A: research drafts the twelve dispositions (scripted proxy or "blocked: no-participant rule") and the
  owner confirms them with one line. B: research records them alone.
- **Recommendation.** A. The acceptance asks for a disposition "recorded by the owner". Most are blocked: recovery by
  displayed labels, spoken feedback, live gesture timing. Scheduled MIDI output (MG-523) and lock preservation of an
  imported fragment (MG-443) have scripted proxies.
- **Evidence.** `docs/lab/engineering/rounds/round3/research/evaluation-protocol.md:3` (MG-315 protocol note; the
  claim adds "the protocol alone establishes no feature").
- **Effect and who acts.** Research drafts; owner says "as recommended".
- **Owner ruled?** The no-participant rule stands; the per-question list is not confirmed.

### 20. RP-488 Research studies with no id yet

- **Question.** Which proposed studies get an RP id, a protocol slot or a rejection?
- **Options.** A: record CS-3, CS-5 and CS-6 as rejected for now (owner, 2026-12-09: no second paid study); CS-9 maps
  to MG-1088..1091; the Cycle 7 hypotheses S1-S10 stay a backlog draft; the arm-D planner step is P06 after X06; the
  C11 node study and real-run effect measurement get RP ids. B: give every row an RP id.
- **Recommendation.** A. Most rows already have a ruling in the sources; new ids only where nothing carries them.
- **Evidence.** `docs/lab/paper/candidate-studies.md:571-578` "a second paid study is rejected".
- **Effect and who acts.** Research records the rulings and opens two RP ids. No owner words needed.
- **Owner ruled?** Yes for the second paid study (2026-12-09).

### 21. RP-603 Genre bands and style scope

- **Question.** Are genre ranges sourced, applied one way, and honest about styles they do not represent?
- **Options.** A: research marks the 24 "general practice" profiles as engine-derived (or sources them) and states that
  bands were calibrated on the engine's own output; engineering gets one MG id for a single tempo-range policy that
  honours a hard user tempo and shows the effective preset and fallback. B: wording only, no product change.
- **Recommendation.** A. Three components treat tempo three ways (soft note, 10% warning, hard check with a clamp), and
  a request can map silently to a preset. Labels cost nothing; the policy is a small, testable change.
- **Evidence.** `docs/lab/paper/evidence/literature/review-round5-C16.json:420` `"general_practice": 24` (of 52
  profiles).
- **Effect and who acts.** Research (labels and limitation text), engineering (one MG id with tests). No owner words.
- **Owner ruled?** Not needed.

### 22. RP-712 MIDI-making lessons for users and the in-app AI

- **Question.** Where do the measured lessons on making good MIDI songs go?
- **Options.** A: after the MIDI lane ends, research adds a "how to make the best MIDI files" section to the songwriter
  guide (each tip cites its record, marked exploratory) and proposes role-prompt changes as one MG id. B: guide only.
- **Recommendation.** A. The register and texture lessons are concrete (floor and width per engine family, stacking,
  extended chords) and the in-app roles are where they help most. Prompt changes must be tested, so they need an id.
- **Evidence.** `docs/lab/songs2/NOTES.md:107` "Registers have both a floor and a width."
- **Effect and who acts.** Research (guide section, proposal), engineering (role prompts with tests). No owner words.
- **Owner ruled?** Not needed.

### 23. RP-645 Paper study design and register gaps

- **Question.** Which design and register gaps must the paper close before its comparisons are fair?
- **Options.** A: research rules each gap: CS-3 fairness rules written into CS-3 (scheduled with that study, now
  rejected for the 400 USD study); blocked-roles resource vector and X8 plan-sensitivity marked future work; the 125
  orphan reviews and open link verdicts resolved now; MusiChat added to Table 1 after its version of record is
  checked; audio and seam sources added to the register; trap, pop, rock and R&B tempo sources searched. B: defer all.
- **Recommendation.** A. The orphan reviews, MusiChat and register rows are 0 USD paper work that a reviewer would
  catch.
- **Evidence.** `docs/lab/paper/evidence/literature/C01.json:342` "CS-3 must give its direct-notes arm the same
  check-and-repair allowance."
- **Effect and who acts.** Research only. No owner words.
- **Owner ruled?** Not needed.

### 24. RP-389 Screening candidates left open for the lead

- **Question.** Which open screening candidates count, and which are dropped?
- **Options.** A: the research lead reads each candidate (VNS counterpoint, TOMI, Compose & Embellish, Libretto,
  ScorePrompts, C09-R1, C19-R2, C17-R1, C08-R4, C03-R1) and records count, contrary or exclude with a reason.
  B: exclude all unread candidates with "not read".
- **Recommendation.** A. Several are possible direct leads; dropping them unread would weaken the literature claim.
- **Evidence.** `docs/lab/paper/screening.csv:121` "possible direct lead ... full text not read; for the lead".
- **Effect and who acts.** Research lead only. No owner words.
- **Owner ruled?** Not needed.

### 25. RP-442 Former experiment entries as their own entries

- **Question.** Should each former or merged Round 6 entry idea get its own registered entry?
- **Options.** A: close as folded: E40 became a build feature, E53/E55 became acceptance tests, E21/E30 went into E29,
  E12 into E31, E16 into E02, the X5 rerun into E07; E49 stays planned under R6-174. B: register them anew.
- **Recommendation.** A. The Round 6 registration is frozen; each fold is recorded in the generator text, and new
  entries would change frozen hashes.
- **Evidence.** `docs/lab/round6/tools/blocks/a2_autonomous_production.py:518` "the former E12 entry is removed".
- **Effect and who acts.** Research records "folded" with each target. No owner words.
- **Owner ruled?** Lead decision D4 (2026-12-03) already made the folds.

### 26. RP-329 Apply the RP-236 wording to CLAUDE.md

- **Question.** Is the proposed research-section wording applied to CLAUDE.md?
- **Options.** A: research applies it, redrafted against the current section, in a CLAUDE.md-only commit once RP-233
  is done. B: drop the proposal.
- **Recommendation.** A. The section has changed since the draft, so redraft first. RP-233 is still pending, so the
  item waits; no owner choice is involved.
- **Evidence.** `docs/lab/research-review-audit/rp-236/proposed-research-section.md:3` "**Proposal only**: CLAUDE.md
  was not edited".
- **Effect and who acts.** Research lead; confirmed in the lead session per the CLAUDE.md change rule.
- **Owner ruled?** Not needed.

### 27. RP-651 Musician features inferred from the red-team register

- **Question.** Which Codex-inferred features does research propose to engineering, and which are already covered?
- **Options.** A: research re-reads the register for each of the eight inferences and records "stated ask with a
  proposed MG id", "covered by MG-nnn" or "no ask". B: drop all as inferences.
- **Recommendation.** A. They are Codex inferences "pending re-read"; one is already MG-170/494/677 territory. A
  re-read keeps real asks and drops invented ones.
- **Evidence.** `docs/lab/paper/redteam-register.json:3` "report only; not part of the counting rule". The crosswalk
  rows (x15:347-354) were not reopened here.
- **Effect and who acts.** Research only. No owner words.
- **Owner ruled?** Not needed.

### 28. RP-694 Backlog and CLI-backend asks matched to ids

- **Question.** Is every workflow ask in the backlog and CLI-backend records carried by an id or listed open?
- **Options.** A: research matches each ask to an MG id or backlog row, lists the rest open with a reason, and
  rechecks "70 of 73" from its source. B: leave the records as they are.
- **Recommendation.** A. The figure checks out at its source; the matching is 0 USD and stops asks being lost.
- **Evidence.** Locators are Codex wave rows: source not open to research. The named file shows the figure:
  `docs/lab/engineering/backlog.md:107` "70 of 73 stage-2 max_tokens endings cut a tool call".
- **Effect and who acts.** Research matches; engineering confirms ids. No owner words.
- **Owner ruled?** Not needed.

### 29. RP-773 Engineering ratchets and governance records

- **Question.** Which gate-time proposals and governance checks are delivered, and which stay open?
- **Options.** A: the lead marks each one: P3 checker self-tests and P7 CI-parity smoke "not adopted" with a reopen
  condition; coverage-index count "delivered (governance.coverage_index_counts)"; the ratchet, waiver, allow-list and
  dropped-tests rows "record only"; uncarried process asks given a home. B: leave all open.
- **Recommendation.** A. These are engineering records; research cannot verify two of them.
- **Evidence.** `docs/lab/eng-support/gate-time-profile.md:164` "Run the negative checker self-tests only when checker
  files change". Rows RR18-0025, RR18-0027 and codex-wave-018:26 cite steer.md: source not open to research.
- **Effect and who acts.** Engineering lead. No owner words.
- **Owner ruled?** Not shown in sources research may open.

### 30. RP-776 Findings judged to need nothing further

- **Question.** Is each of the five findings really finished?
- **Options.** A: confirm all five closed. B: reopen any as its own item.
- **Recommendation.** A. OMR and passage cueing have no MG and were screened out; the two crosswalk rows are pointers
  with no content; the no-neural-models scope is enforced (MG-138); deviations.md is a record with owner approvals;
  the reread index holds each idea as its own row.
- **Evidence.** `docs/lab/reference/root/README.md:77` "Specialized neural music models were removed in round 2
  (MG-138)".
- **Effect and who acts.** Research closes the item. No owner words.
- **Owner ruled?** Not needed.

## Owner questions from the resumed RP work (12-12 afternoon)

These come from the six resumed RP agents; details are in each `specs/rp-NNN-*/status.md` on research/paper. None spends
money until the owner names a cap.

| Item | Question | Research recommendation |
|---|---|---|
| RP-333/334 | Plan-vs-direct-notes study: local Qwen only, or Claude up to about 253 USD? Add draft-first and staged-brief arms? | Local Qwen first (0 USD); Claude only after the direct-notes arm exists and the Qwen run shows a usable effect |
| RP-335 | Run a scoped-edit vs whole-rewrite study? | Yes, offline, after `smf diff --target` exists |
| RP-337 | May the approved A1 experiment (25 USD cap) add an equal-budget resample arm and a verdict-only arm? | Yes, inside the same 25 USD cap |
| RP-331 | Matched roles-vs-single-agent run: a paid Claude cap, or LM Studio time for local Qwen? | LM Studio time first (0 USD) |
| RP-341 | A cap for the RQ05 tool-failure diagnosis study | Hold: the 334 recorded failures are already labelled at 0 USD; decide after the independent second labeller reports |
| RP-341/342 | Tool-loop default after the T1b verdict; a recorded Claude Desktop session; adopt design v4 for the 400 USD tools study | Default iteration limit at least 6 (limit 2: 1 of 227 cells finished; limit 12: 119 of 120); the rest wait on T1b |
| RP-372..375 | Copy screen: regenerated X8 motifs as the sample; a base-rate run; licence terms per key (RP-001, GM1); GM1 table check; album palette baseline | Fix the screen first (engineering ask 8: it compares planted songs with their whole source), then a 0 USD base-rate run |
