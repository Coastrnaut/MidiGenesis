# Owner decision packet: the 30 "decide" items of the research ledger

Research draft, 2026-12-12 (EST). Doc-only: nothing was built, run, sent or spent, and `docs/lab/paper/ledger.json` was
not edited. Source: the 30 items with `"action":"decide"` in `docs/lab/paper/ledger.json`. Evidence paths and line
numbers are read at each item's rev, `f91f77541` (`git show f91f77541:<path>`). Sources under steer.md, Codex wave or
exchange rows and docs/lab/owner were not opened; those cards say "source not open to research" and go by the claim.

## Summary

(Filled in when all 30 cards are written.)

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
