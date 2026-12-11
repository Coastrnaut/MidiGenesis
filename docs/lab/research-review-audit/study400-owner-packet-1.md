# 400 USD study: owner decision packet 1 (the four slots due soonest)

Status: research draft, 2026-12-09 (EST), for the owner through the PM. It decides nothing, registers nothing and
spends nothing. No run output was read. The RC1 holdout prompts, out/, the holdout backup and MidiGenesis-out were not
opened, listed or searched.

Sources (research/paper): the protocol draft
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) rev 2026-12-09e (4b12a793b), sections 3, 6, 8,
9, 13, 14, 16 and 17; [study400-readiness.md](study400-readiness.md) (1782811b1);
[../paper/candidate-studies.md](../paper/candidate-studies.md) sections 1 and 7;
[study400-funding-triggers.md](study400-funding-triggers.md) (sealed, aa9786350) and amendments 001-004;
[option3-400-proposal.md](option3-400-proposal.md) sections 1.3 and 5.1 (b889f1ced); the brief-writing kit
[r14-brief-authoring.md](r14-brief-authoring.md) sections 3, 4, 5 and 7 (ff1444ba3).

## What every option here keeps

- No option spends money beyond the sealed caps: 400 USD for the whole study, 28 USD for the paid pilot.
- No option changes the sealed funding rule (its six tests, called T1-T6) or its amendments 001-004.
- Research and AI agents never see the text of the new withheld briefs, and never open the RC1 holdout prompts.

## Words used in this packet

- **The study.** The new 400 USD study, run after the Round 8 reengineering. It asks whether changing only one part of
  a song (scoped regeneration) keeps the rest intact better than regenerating the whole song.
- **S, W, S-nolock.** The three paid ways of making the change. S changes only the asked-for part and the app blocks
  any change to the rest. W regenerates the whole song with the plain instruction "keep everything else the same".
  S-nolock sends the same request as S, but the app does not block changes to the rest.
- **Brief.** One test case: a song description, a base song the app builds from it, a change request for one part,
  and the list of what must stay unchanged.
- **Withheld briefs.** The 140-210 new briefs used for the real measurement. Volunteers write them. They stay sealed
  until the study runs.
- **Custodian.** The one person who collects, checks and seals the withheld briefs. Research, engineering and the AI
  agents see only counts and hashes (fingerprints of files), never brief text.
- **RC1.** The exploratory paid runs happening now, until Sat Dec 12 23:59 EST. Its **holdout prompts** are a
  protected set of RC1 test prompts. Research and agents never open them.
- **Stages.** A5 is the free practice run (nine practice briefs, no money). P03 is the design stage just before it.
  P05 is writing and sealing the withheld briefs. P06 is the protocol freeze.

## Summary

| Slot | Decision | Needed before | Research recommends |
|---|---|---|---|
| O02 | How W regenerates the whole song | A5 (design stage P03) | One request, as for S |
| O11 | Which kinds of song part a brief may change | A5 (design stage P03) | Track, section, region; no chord-only kind |
| O03 | Who writes the withheld briefs, and who seals them | P05 (longest lead time) | Volunteers write; one named volunteer outside the project seals |
| O10 | May the custodian compare the new briefs with the RC1 holdout prompts | P05 | Yes, the custodian alone, under conditions |

O03 is the most urgent in practice. Finding and briefing volunteers takes weeks, and the funding rule releases all
the paid money if fewer than 130 sealed briefs exist at the decision moment (test T5).

---

## O02. How W regenerates the whole song

**Decision.** Should W, the whole-song arm, be one request to Claude for a full revised song plan (like S, without
the scope), or the product's multi-role song route `aisong`?

**Why it matters and deadline.** S, W and S-nolock are planned as three modes of one paid request builder (proposed
MG-1109). W's request is S's request with only the scope part removed. That design holds only if W is the one-request
route. The answer is needed before A5, at the design stage P03, because it fixes how MG-1109 is specified and what the
research-written pilot briefs must contain. The budget tables of protocol section 13 already assume the one-request
route.

**Options.**

1. **One request, as for S (Recommended).** W gets the description, the base song's plan and the change request, plus
   "keep everything else the same". At most one repair.
   - Cost: planning price 0.60 USD per W cell, the same as S. Fits the 28 USD pilot cap (planned 26.80 USD) and the
     sealed funding arithmetic.
   - Risk: W is less like what a person gets from the product's full song route. A reviewer may say W is a weak
     whole-song baseline. The report states this as a limit and cites the multi-role and matched-budget prior work.
   - Protocol change: none to the design. Section 17 question 2 is marked decided; the "only if W is the one-shot
     route" note in section 3 becomes a plain statement.
2. **One request for the paid test, plus a free local-Qwen `aisong` stratum (exploratory).** Paid W stays as in
   option 1. On some briefs (for example the 30 replicate briefs) the `aisong` route also runs on local Qwen through
   LM Studio, at 0 USD, reported without a test.
   - Cost: 0 USD. Engineering time to run `aisong` from the study runner on the loopback host, and long local run
     times (a multi-role song on a local model can take hours per brief).
   - Risk: it adds a new row to the mechanism map and the fidelity checks. Qwen results say nothing about Claude's
     `aisong`. It could delay the pilot if the engineering is late.
   - Protocol change: a new exploratory row in sections 3 and 3.1 (loopback route), with no test and no Holm family.
3. **The product's `aisong` route as W.**
   - Cost: planning price about 3.20 USD per W cell (candidate-studies.md section 1), more than five times the
     one-request price. Ten pilot W cells alone are about 32 USD, above the 28 USD pilot cap.
   - Risk: under the sealed rule this ends the paid family by arithmetic. The cost test T1 needs the largest pilot
     cell of S, W and S-nolock at about 0.49 USD or less (protocol section 13). An `aisong` W cell is far above that.
     If fewer than 8 W pilot cells get a charge because the cap guard refuses them, T1 is "unknown", which counts as
     not met. Either way the outcome is Release: no S, W or S-nolock main block, and the held money goes back. The
     free family (F1, native arms B vs C) still runs. Nothing exceeds a cap, because the spend guard refuses any send
     that would not fit. The test would also mix two things: route and scope.
   - Protocol change: sections 3, 3.1 and 13 rewritten for a multi-role W; MG-1109 loses its "W = S without scope"
     design. T1-T6 do not change; their arithmetic gives Release.

**Research's reasoning.** The question is whether locking the scope helps. To answer it, S and W must differ only in
scope. Option 1 does that and fits the money. Option 3 cannot fit the sealed cost test, so choosing it means choosing
no paid comparison. Option 2 adds realism for free, but at an engineering and schedule cost, and it is not needed for
the main question.

**What research does after each answer.**
- Option 1: record the answer verbatim with its time; protocol revision: section 17 question 2 decided, section 3
  note settled, one limitation line on the route. The PM tells engineering that MG-1109's W mode ("scope mode `whole`,
  base plan included") stands.
- Option 2: as option 1, plus a draft exploratory row (sections 3, 3.1, 7) and a request through the PM for
  engineering's estimate of the loopback `aisong` work. If the estimate delays the pilot, research proposes dropping
  the stratum rather than moving any date.
- Option 3: a dated research note through the PM showing the T1 arithmetic and the expected Release outcome, before
  anything else changes; then a rewrite of sections 3, 3.1 and 13, with the multi-role prior work cited as prior and
  contrary evidence.

---

## O11. Which kinds of song part a brief may change

**Decision.** Should each brief change one track, one section, or one bar region (the three kinds now planned), or
should "change only the chords" be a fourth kind?

**Why it matters and deadline.** The kind of part is written into every brief. The withheld briefs are spread in about
equal thirds over the kinds, in blocks of 10 (protocol section 8). Research cannot write the nine A5 practice briefs or
the 10 paid-pilot briefs until this is fixed (readiness row R04). So it blocks A5 (design stage P03).

**Options.**

1. **Track, section and region, in equal thirds; no chord-only kind (Recommended).** One rule is fixed now with it:
   if A5 picks the "continuity" measure as the free family's main endpoint, the split becomes 2/5 section, 2/5 region
   and 1/5 track, before the first batch of withheld briefs is sealed. A track change has no before-and-after window
   to measure continuity on. Only the name of the endpoint A5 picks is read, never which arm did better.
   - Cost: 0 USD and no new engineering.
   - Risk: chord-only edits, a common real request, are not studied. The report states that gap.
   - Protocol change: section 17 question 11 decided; section 8 gets the conditional split; the brief kit's
     `scope_kind` list stays `track`, `section`, `region`.
2. **Add a chord-only kind as a fourth quarter.**
   - Cost: 0 USD, but new engineering. The study has no independent way to check chords: the exported MIDI file
     carries no chord symbols (owner decision S-12, "No, not checked"), and the chord-at-a-bar check was dropped from
     the check list. A chord-only brief could not be scored. It needs an independent chord labeller from notes (about
     2 hours of engineering on top of MG-1049, by the REV-10 estimate) plus a new brief check, goldens and spec
     amendments, before A5.
   - Risk: delays A5; reverses part of an earlier placement; each kind gets fewer briefs (blocks of 10 do not split
     evenly into quarters).
   - Protocol change: sections 4.2, 6, 8 and 10 and the brief kit gain a chord check and a fourth kind.
3. **Track, section and region in equal thirds, fixed whatever A5 shows.**
   - Cost: 0 USD.
   - Risk: if A5 picks the continuity measure, about a third of the briefs (the track changes) cannot be scored on
     it, which lowers the free family's power.
   - Protocol change: section 17 question 11 decided; section 8 unchanged.

**Research's reasoning.** The study can only claim what its independent checks can measure. Today nothing outside
the product can check a chord change, so a chord-only kind would produce briefs that cannot be scored. The
conditional split in option 1 is fixed before A5 and depends only on which endpoint A5 picks, not on any result, so it
keeps the free family usable whichever way A5 goes.

**What research does after each answer.**
- Option 1 or 3: record the answer; protocol revision of sections 8 and 17; then write the nine A5 practice briefs and
  the 10 pilot briefs (R04, about 3 hours) and their expected control values (R03, about 2 hours). One stale line is
  fixed in the same revision: section 4.2 still lists "presence of a named chord at a named bar" among the checks.
- Option 2: a dated note to engineering through the PM asking for the chord labeller as a new Round 8 row or an
  amendment, with goldens; R04 waits for it; research drafts the chord check rules for the brief kit.

---

## O03. Who writes the withheld briefs, and who seals them

**Decision.** Who writes the 140-210 withheld briefs, and who is the custodian who checks and seals them: a
volunteer outside the project, or the owner?

**Why it matters and deadline.** This has the longest lead time of any open item. The briefs must be written,
checked against older material and sealed before the protocol freeze (P06). The custodian must be named before any
funding decision. If fewer than 130 sealed briefs exist at the decision moment, test T5 is not met and all the paid
money is released. Research estimates (not measured) 35-47 author hours for the first batch of 140 briefs and 52-70
hours for all 210, at 15-20 minutes per brief. With 3 authors giving 5 hours a week, the first batch takes about
2.5-3 weeks and the second about 1.5 weeks. The custodian needs about 7-10.5 hours for checks, plus time for
replacements, sealing and the audit tool. Authors and custodian are unpaid; the study makes no participant payments.

What the custodian does (brief kit sections 3-5): receives briefs directly from authors, never through a repository,
an issue tracker, a chat with engineering or research, or any AI tool; checks each brief against a fixed list; runs
the offline overlap-audit tool (MG-1110) and the app's offline checks on a Windows machine; seals each batch and
records only hashes in a dated commit; keeps two encrypted copies under a key only the custodian holds; after
registration, builds the base songs offline and confirms the hashes when the set is opened. The custodian never runs
a study arm or a paid call. The custodian also keeps the answer key of the volunteer listening sub-study (protocol
section 16).

**Options.**

1. **Volunteers outside the project write; one named volunteer outside the project is custodian, with a named
   backup (Recommended).** At least 3 authors, none from engineering or research, none the owner. The owner sees counts
   and hashes only.
   - Cost: 0 USD. Recruitment time, and someone willing to run command-line tools.
   - Risk: recruitment may take time; if the custodian drops out, the backup takes over. Few authors can make the set
     less varied; the custodian reports counts per author code, and if one author writes more than half, the report
     says so.
   - Protocol change: section 9.1 names the roles; no exception is needed.
2. **Volunteers outside the project write; the owner is custodian.**
   - Cost: 0 USD; no custodian recruitment, so the start is faster.
   - Risk: the owner steers every AI session daily. One pasted line of brief text would break the seal, so the owner
     must never put brief text into any session, including the PM. The owner would also hold the listening answer key
     while rating, so either a second person keeps that key or the owner's ratings are not blind. Reviewers may see
     the custodian as not independent. Protocol section 9.1 says "outside engineering and research", which the owner
     meets, but the paper must state the exception.
   - Protocol change: section 9.1 states that the owner is custodian, with the no-paste rule; section 16 names who
     keeps the listening key; the brief kit's "unless the owner is custodian" lines apply.
3. **The owner writes briefs too (author and custodian).**
   - Cost: 0 USD; fastest start.
   - Risk: authors must not have seen RC1 prompts, the product's prompt kit or its examples. The owner has worked with
     that material, so overlap risk rises and the briefs are not independent of the project. Research does not
     recommend this.
   - Protocol change: as option 2, plus a stated author exception in section 9.1 and an author-level sensitivity
     analysis.
4. **Not decided yet; research drafts a volunteer call first.**
   - Cost: 0 USD.
   - Risk: every week of delay moves P05 and P06. If the sealed set is late or short at the decision moment, T5 fails
     and the paid family is released.
   - Protocol change: none yet.

**Research's reasoning.** The value of fresh briefs rests on people outside the project writing and holding them.
Option 1 keeps that cleanly and needs no exception in the paper. Option 2 is workable if recruiting a custodian proves
slow, but it needs two extra rules (no brief text in any session; someone else keeps the listening key). Option 3
weakens the main claim that the briefs are fresh.

**What research does after each answer.**
- Option 1: draft a one-page plain volunteer invitation (authors and custodian) for the owner to send; the owner
  sends it, not research. Once the custodian is named, research hands over the template, the check list and the
  audit rules through the custodian's own channel (R14), and the custodian freezes them by recording their hashes.
  Research then sets dates from the custodian's start. A related open point goes to the custodian, not to the owner
  now: whether authors write the base-song plan by hand (research recommends yes, kit decision D1).
- Option 2: the same hand-over to the owner; research drafts the no-paste rule and the listening-key rule for
  sections 9.1 and 16, and asks the owner, through the PM, to name who keeps the listening key.
- Option 3: as option 2, plus the stated exception and a pre-declared author-level sensitivity analysis.
- Option 4: research drafts the invitation and asks again at the next owner window, with the schedule impact.

---

## O10. May the custodian compare the new briefs with the RC1 holdout prompts

**Decision.** Before sealing, may the named custodian compare the new withheld briefs with the RC1 holdout prompts,
to make sure no new brief copies one, or should that check be skipped and the gap stated?

**Access, in every option.** Research and AI agents never open, list or search the holdout prompts, in any option.
If access is given, only the named custodian has it. Research sees only counts per source and the highest similarity
value, never a prompt, a brief, or which brief matched which prompt.

**Why it matters and deadline.** The overlap audit makes sure the new briefs are really new: not copies of older
prompts, examples or each other. Its source list must be fixed before the custodian freezes the audit kit and checks
the first batch (P05). The other RC1 sources (tuning prompts, paper briefs, experiment briefs) are committed files and
are already on the list. The holdout prompts are the one protected source.

**Options.**

1. **Yes, the custodian alone, under conditions (Recommended).**
   - Conditions: access only after the RC1 runs of record have closed; the prompts go from their current keeper to
     the custodian directly and offline, never through a repository, a chat with engineering or research, or any AI
     tool; they are used only as an input to the offline audit tool on the custodian's machine; the custodian's copy
     stays in the custodian's encrypted store beside the sealed archive; the audit report shows only counts per source
     and the maximum value; no hash that could point to a particular holdout prompt appears in any shared record (red
     team finding RT-M9). An author whose brief is flagged is told the flag code and value only, never the matching
     prompt.
   - Cost: 0 USD; a little custodian time.
   - Risk: one more person handles the protected prompts. That person is outside engineering and research and reports
     counts only. If the owner is custodian (O03 option 2), the same rules apply to the owner.
   - Protocol change: none to the design. Section 9.3 states the conditions; section 17 question 10 is decided.
2. **Yes, the custodian alone, by the tool only, with no reading by eye.** The same conditions as option 1. In
   addition the custodian runs the tool on the prompt file without reading it, and any flag against a holdout prompt
   is settled by replacing the brief, never by reading the pair and keeping it.
   - Cost: 0 USD. A few more briefs may be replaced than needed, because a chance match cannot be cleared by a read.
   - Risk: lowest human exposure among the "yes" options. A false flag costs one brief.
   - Protocol change: section 9.3 and the audit rules allow only REPLACE for a holdout flag.
3. **No; skip the holdout source and state the gap.**
   - Cost: 0 USD.
   - Risk: a new brief could resemble a holdout prompt without anyone knowing. The risk is low, because authors never
     see any RC1 material, but the paper must state it and a reviewer may ask about it.
   - Protocol change: section 9.3 drops the holdout source and adds a stated gap; the brief kit's source table marks it
     "not compared".

**Research's reasoning.** The audit exists to show the new briefs are fresh. Leaving out the one source most like
the new briefs weakens that claim. The custodian is already trusted with every withheld brief and reports counts
only, so giving the custodian alone this source adds little risk. Option 2 is a stricter version if the owner wants
the prompts read by as few eyes as possible.

**What research does after each answer.**
- Option 1 or 2: record the answer; protocol revision of sections 9.3 and 17; carry the conditions into the audit
  rules revision (R15), including the RT-M9 fix for holdout match hashes. Research does nothing that touches the
  prompts. The hand-over is between the keeper and the custodian.
- Option 3: record the answer; protocol revision with the stated gap; remove the holdout match class from the audit
  rules and the tool's goldens.

---

## Ready-to-send questions (for the PM to relay)

**Question 1 (O02, needed before the free practice run A5).** In the new 400 USD study, the whole-song arm (W)
regenerates the whole song with "keep everything else the same". How should W send its request?
- **One request, as for S (Recommended).** One request for a full revised song plan, the same as the scoped arm but
  without the scope. 0.60 USD per cell. Fits the 28 USD pilot cap and the sealed funding rule. The report states that
  W is simpler than the product's full song route.
- **One request, plus a free local-Qwen check of the full song route.** As above, and on some briefs the product's
  multi-role `aisong` route also runs on local Qwen at 0 USD, reported without a test. Needs extra engineering and long
  local run times.
- **The product's multi-role `aisong` route.** More like real use, but about 3.20 USD per cell. Ten pilot cells exceed
  the 28 USD pilot cap, and the sealed cost test cannot be met, so the paid comparison would end with the money
  released. Only the free comparison would run.

**Question 2 (O11, needed before the free practice run A5).** Each brief asks for a change to one part of a song.
Which kinds of part should the study use?
- **Track, section or bar region, in equal thirds; no chord-only kind (Recommended).** No new engineering. If the free
  practice run picks the continuity measure, the split moves to 2/5 section, 2/5 region, 1/5 track before any brief
  is sealed. Chord-only edits are stated as a gap.
- **Add "change only the chords" as a fourth kind.** Needs a new independent chord checker before the practice run,
  because the study cannot check chords today. Delays the practice run.
- **Track, section or bar region, in equal thirds, fixed.** No new engineering, but if the practice run picks the
  continuity measure, about a third of the briefs cannot be scored on it.

**Question 3 (O03, longest lead time; needed before brief writing and sealing).** About 140-210 new test briefs must
be written by hand and sealed by one person, the custodian, before the protocol is frozen. Research and engineering
never see them. Authors and custodian are unpaid. Who should do it?
- **Volunteers outside the project write; a named volunteer outside the project seals, with a backup (Recommended).**
  Cleanest independence; no exception in the paper. Needs recruiting (about 50-70 author hours in all, about 10
  custodian hours). Research drafts an invitation for you to send.
- **Volunteers write; you are the custodian.** Faster start. You would never paste brief text into any AI session,
  and someone else would keep the listening-test answer key. The paper states the exception.
- **You write briefs too, and seal them.** Fastest, but you have seen the product's prompts, so the briefs are less
  independent. Not recommended.
- **Not yet; draft a volunteer call first.** Every week of delay moves the freeze. Fewer than 130 sealed briefs at
  the funding decision releases all the paid money.

**Question 4 (O10, needed before brief sealing).** Before sealing, the custodian checks that no new brief copies an
older prompt. Should the custodian also compare them with the protected RC1 holdout prompts? In every answer,
research and AI agents never open those prompts; only the named custodian could.
- **Yes, the custodian alone, under conditions (Recommended).** Only after the RC1 runs of record close; handed over
  directly and offline; used only by the offline audit tool; kept encrypted by the custodian; reports give counts
  only, with nothing that points to a particular prompt.
- **Yes, the custodian alone, by the tool only.** As above, but the custodian does not read the prompts; any match
  simply replaces the brief.
- **No; skip that source and state the gap.** No one handles the holdout prompts; the paper says this check was not
  done.
