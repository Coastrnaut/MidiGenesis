# Red team: 400 USD study brief-source options (study400-brief-source-options.md at 5580794ce)

Date: 2026-12-09 (EST). Independent red team for research. It registers nothing, allocates no MG id, spends nothing
and edits no other file. No run output, RC1 figure or study outcome was read. No randomness beacon was contacted.
out/, the holdout, its backup and MidiGenesis-out were not opened, listed or searched.

Reviewed: [study400-brief-source-options.md](study400-brief-source-options.md) ("OPT" below).
Checked against: [study400-funding-triggers.md](study400-funding-triggers.md) ("SEALED", aa9786350) and amendments
[001](study400-funding-triggers-amendment-001.md)-[004](study400-funding-triggers-amendment-004.md) ("A001"-"A004");
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) ("REV-14") sections 2, 3, 8, 9, 13, 14, 16,
17; [r14-audit-rules.md](r14-audit-rules.md) ("AUDIT"); [r14-brief-authoring.md](r14-brief-authoring.md) ("KIT");
[../paper/candidate-studies.md](../paper/candidate-studies.md) ("CAND"); [design-gap-routes.md](design-gap-routes.md);
[study400-readiness.md](study400-readiness.md); [study400-owner-packet-1.md](study400-owner-packet-1.md); CLAUDE.md
research rules. Line numbers are at the reviewed commit.

## Summary

| Severity | Count |
|---|---|
| Blocker | 2 |
| Major | 7 |
| Minor | 12 |

Short verdict. Option (a) is the right direction, and the rejection of (c) is sound. The draft is not ready to put to
the owner. Two things break it as written. The freeze point depends on a generator that does not exist yet and on a
judgment about Round 8 merges, so T5 would most likely be unknown and the outcome Release (B1). The grammar can still
be changed after A5 and pilot data are seen, which reopens the selection power the design claims to remove (B2). The
majors are about honesty of the stated costs: the set becomes public before the decision moment, templates can move
H2 and H3 in either direction, research wrote both the request templates and the grammar, and the "outside research"
rule is dropped without saying so.

Admissibility (question 1). A5 has not started: readiness row R06 is "Blocked by the A5 run"
(study400-readiness.md:91). So amendment 005 can still be sealed under SEALED section 9, with owner approval, if it
lands before A5. It does widen funding against the sealed text (M6). The fixes below keep it inside what section 9
allows.

## Blockers

### B1. The freeze point cannot be met as drafted, so T5 would most likely be unknown (Release)

Evidence.
- OPT:256-259 and amendment item 4 (OPT:329-333) put the freeze point "before the next merge, into round8/integ or
  main, of any Round 8 feature that changes the prompt kit, the scoped request builder, ... the MGL plan path, or the
  lock and editing path".
- Item 1 (i) (OPT:317-318) needs the sha256 of the **generator source** committed before that point. Item 5
  (OPT:335-336) makes T5 unknown if it is later.
- The generator does not exist. It is a new Round 8 id, after MG-1111, 4-6 h, and needs MG-1110 (OPT:85-88).
- Round 8 is a reengineering round that is merging into round8/integ now (CLAUDE.md "Freeze transition": Round 8 on
  round8/* branches; the round8/integ and feature branches exist). A merge that touches "the MGL plan path" or "the
  lock and editing path" is likely long before the generator is written.
- Whether a given merge "changes the MGL plan path" is a judgment. Under item 5 the PM would make it at the decision
  moment, with funding at stake. SEALED section 1 says the outcome follows "by arithmetic. Nobody chooses them by
  judgment" (SEALED:30).

Effect. Either T5 is unknown and the outcome is Release, or someone rules after the fact that a merge did not count.
Both defeat the design.

Fix.
- Tie the freeze to a fixed event, not to merges: the grammar file's sha256 and a **generator specification** sha256
  are committed in the same commit as amendment 005, before A5. The specification fixes the derivation algorithm,
  stream names, sub-draw rule, canonical output and golden vectors on planted grammars.
- The generator source is hashed at P07. Its pass record must show the spec's golden vectors byte for byte.
- Drop "the commit of item 1 (i) is later than the freeze point" from item 5. Keep the merge list only as a
  disclosure rule for the paper (OPT:277-280), not as a funding input.

### B2. The grammar can still be changed after A5 and pilot data are seen

Evidence.
- OPT:270-272: "A fault found before the value exists is fixed by a dated deviation." There is no limit on what a
  fault is, who decides, or what has been seen by then.
- The value comes after registration and P07 (OPT:332-333). By then research has run its A5 analysis, which is
  brief-level (readiness R06, study400-readiness.md:91: "brief-level discordance and its interval; choice of the F1
  primary"). Research also writes the dev briefs and their expected values (R03, R04).
- Item 6 (OPT:338-339) lets pilot dev briefs come from the same generator. So A5 and pilot data are data on the
  grammar's own distribution.
- Item 5 (OPT:334-337) does not make T5 unknown when the grammar changes after its hash.
- OPT:104-106 and OPT:289-290 claim "No person, research included, can see or choose a brief before registration".
  That holds per brief. It does not hold for the distribution, which research can then reshape after seeing data.

Effect. The volunteer design took the brief mix out of research's hands. This design hands it back, and lets it be
changed after data are seen, with only a self-reported deviation as a guard.

Fix.
- The grammar hash is committed before A5 (with B1's commit).
- After that, a grammar change is allowed only for a defect the validator reports from a closed list (for example a
  slot class that can never pass inclusion), only before any A5 or pilot cell has run, and with the diff published.
- Any other change after the hash makes T5 unknown, or the study is labelled exploratory. Write this into item 5.
- Remove OPT:270-272's open "fixed by a dated deviation" sentence.

## Majors

### M1. The "withheld" set is public before the decision moment

Evidence.
- T5 reads N_sealed from the derivation record at the decision moment (item 2, OPT:323-326). So the value must be
  public before the decision moment.
- By then the generator and the full grammar are public (OPT:263-264, 332). Anyone can derive every brief.
- SEALED:41 orders "Only then is the withheld brief set opened". Item 7 (OPT:340-343) redefines "opened" as "a person
  first reads brief text". That is an honour rule over a set anyone can compute.
- F1 is native and costs 0 USD. Anyone could run it on the real set before the decision. SEALED:211 says "nothing F1
  shows on fresh briefs may change it".

Fix.
- Name a round whose publication time is after the decision moment and before the first main-block call.
- Replace T5 input (a) with a pre-value yield test: the generator at a mechanical dev seed (see m3) reports how many
  of 210 slots pass. Met if at least 130.
- Add a narrowing-only post-value rule now, in amendment 005: if the derived set has fewer included briefs than 1.3 x
  n, n is cut to the largest multiple of 10 at or below N / 1.3. If that is below 100, F2 is Release. Cutting n after
  A5 is allowed by SEALED section 9 because it can only narrow.

### M2. Templates can move H2 and H3 in either direction; the "does not favour one arm" claim is wrong

Evidence.
- OPT:293-294: "does not favour one arm: every arm gets the same base song and request". Same input does not mean
  same effect. The arms use the input differently.
- S gets the scope as a structured payload under locks. W gets only the words: "W's request is S's request with the
  `scope` member removed" (REV-14:120-125). A template request always names the scope exactly (OPT:61-63, 92-94). So W
  gets in words almost all that S gets in structure. Real requests are vaguer. This likely shrinks H2 toward zero.
- Template plans are regular and canonical (OPT:95-97). A whole-song plan that is simple is easier for W to echo back
  unchanged, which lowers W's D_lock. This also favours W.
- The grammar sets the mix of check kinds and the size of each required change (OPT:61-63: parameters "that fail on
  the base by construction"). A key-and-mode check invites W to transpose the whole song; a density check does not.
  So the grammar's weights set the size of the S - W gap. Research expects S to win (REV-14:59).
- H3 too: a precise scope makes the model less likely to touch locked notes, so fewer lock refusals. That moves T4
  (SEALED:114-122) and H3.
- OPT:90-107 lists only narrow generalisation. It does not name an arm-specific bias.

Fix.
- Delete OPT:293-294's claim. State: "Templated requests and plans can change the S - W and S - S-nolock gaps. The
  direction is unknown. Explicit scope wording and simple plans probably help W more than real requests would."
- Fix every free weight in the grammar by a mechanical rule (uniform over the closed check list and scope kinds, as
  AUDIT 4.2 already does for genre). Write the change size for each check by a rule, not by judgment.
- The P08 independent reviewer reviews the grammar for arm-favouring features before its hash.
- Pre-register descriptive S - W results per scope kind and per check kind.

### M3. The freeze point does not hold against research, which wrote both the request templates and the grammar

Evidence.
- OPT:258-259: "Features merged before that hash cannot have been fitted to a grammar that did not exist."
- Research wrote the request templates T_S and T_D and the S-nolock route (design-gap-routes.md:1-7, 53-125, 255).
  Research wrote the closed check list, scope kinds, genre labels and slot design (REV-14:223-226; AUDIT 4.1-4.2).
  The grammar is mostly a function of these. So the template space existed in research's design before any hash.
- Point 4 (OPT:265-266) only stops new research proposals not already in the Round 8 plan. MG-1109's templates are
  already in it.
- OPT:274-275 admits research knows the grammar but frames the risk as engineering seeing it.

Fix.
- Delete OPT:258-259's sentence.
- Commit the sha256 of the T_S, T_W and S-nolock template text (MG-1109's registered templates) in the same commit as
  the grammar hash. After that neither changes without a dated deviation and the stated limitation.
- State plainly: "The same research session wrote the request templates and the brief grammar." The P08 reviewer
  checks the grammar against T_S and T_W for wording fitted to them.

### M4. The rule "written and sealed outside engineering and research" is dropped without saying so

Evidence.
- CAND:53-54: "Fresh briefs, written and sealed outside engineering and research." REV-14:338-341: authors and
  custodian outside engineering and research; "Developers and research never see brief text".
- Under (a) research writes the grammar, which decides every brief's form, tracks, checks and request wording.
- Bounded novelty D1 (c) is "fresh briefs sealed outside engineering, under a registered protocol" (CAND:761). The
  SeraEdit contrast is that its tasks are "author-written development tasks" (CAND:762-763). Research-written
  templates sit closer to that weakness than the draft admits.
- OPT:292 says (a) "breaks no project rule ... and keeps 'fresh'". It does not mention this rule.

Fix. Name the departure in OPT 2.3 and in Question 1. Reword D1 (c) to "briefs drawn after registration from a
committed generator and a public random value; the generator's grammar was written by research". Add a line in OPT 10
for CAND sections 1 and 9.

### M5. The fallback and the engine build give a second draw (grinding)

Evidence.
- OPT:245-246: "if that round cannot be verified within 7 days", use the Bitcoin hash. "Cannot be verified" is not
  defined, and the person who reads it decides.
- Once the drand value is public, the generator and grammar are public too (OPT:263-264), so anyone can derive the
  set at once. A person who dislikes it could declare the round "unverifiable". That gives two candidate sets.
- The Bitcoin height may already be mined when the fallback is invoked, so both values are known at the choice.
- The owner cannot check a BLS signature by hand. Item 5 checks only that a signature is recorded ("has no recorded
  signature or proof", OPT:335), not that it is valid.
- The inclusion rules run on the frozen engine (OPT:67-69). If P07 is re-qualified after the value is known, the set
  changes. Nothing fixes the engine build before the value.
- OPT:242-243 says grinding is blocked "in every source". This is not true with an open fallback.

Fix.
- Pin the drand quicknet chain hash and group public key in amendment 005. `mg_evidence` verifies the signature
  offline (no network), against that key. An invalid signature is a typing error to correct from the same public
  round, not a reason to fall back.
- Fall back only if the network did not publish the round: no value for it at T + 24 h on two named public relays,
  recorded before anyone derives a set.
- Name a Bitcoin height expected at least 3 days after the fallback deadline. Or use a combined seed fixed in advance
  (sha256 of both values), with no choice.
- The derivation record names the P07 SHA, committed before the value. A later release never re-derives the set.

### M6. Amendment 005's "Effect" understates what it changes

Evidence.
- Item 9 (OPT:346-349): "No threshold, formula, decision-table step, allowed or forbidden input ... is changed."
- It widens funding: without it T5 is unknown and the outcome is Release (SEALED:133, P6 at SEALED:242). OPT:297-299
  says so, but item 9 does not.
- It makes T5's brief half inert. 210 slots with up to 8 sub-draws each give N_sealed near 210 (OPT:114-115). The
  cap is then 210 / 1.3 = 161, above the 150 ceiling. So the 130 threshold and the cap no longer bind in practice.
- Items 6, 7 and 8 change what counts as a research-written dev brief, what "opened" means, and add an allowed input
  (SEALED:52-53). That contradicts "no allowed ... input changed".
- SEALED:226: "A change after sealing is a dated deviation." Item 9 says section 9 "requires" pre-A5 sealing for a
  widening change. It does not; it forbids widening after A5.
- Item 3 adds a required pass id. That is a new route to Release, a narrowing, also not stated.

Fix. Rewrite item 9: "This amendment is a dated deviation under sealed section 9. It widens funding against the sealed
text, which would give Release with no custodian. It is valid only if the owner approves it before A5 starts. Its
brief-count test (T5 (a)) will in practice almost always pass, and the cap will not bind. Items 6-8 change three
definitions. Item 3 adds one required pass record." Add a row to the deviation log.

### M7. Question 1 does not give the owner a fair, complete picture

Evidence.
- OPT:370-371: "nobody can see or choose a brief in advance". Research chooses the distribution (B2, M3).
- The stated cost (OPT:372-373) is generalisation only. It omits the possible arm bias (M2), the loss of the
  outside-research rule (M4), the set becoming public before the decision (M1), the inert T5 count (M6), and the new
  failure route through a new required id (m11).
- It bundles a reversal of the owner's own O10 answer (OPT:373-374) into the recommended choice (m6).
- Jargon a non-specialist will not follow: "template grammar", "fixed by hash", "Round 8 id", "O10", "sealed
  amendment (005)" (see m12).

Fix. Rewrite the recommended choice in plain words with all costs, for example: "Research writes the rules the
generator uses, so research still decides what kinds of request are tested, though not which ones. Clear,
template-like requests may make whole-song editing look better or worse than it would with real users; we cannot
tell which. The briefs are no longer written outside the research team." Ask O10 as its own question.

## Minors

- **m1. Amendment 003 does mention T5.** OPT:155 says none of 001-004 mentions T5. A003:19 (amendment-003 file,
  line 19) says "T1-T5 are read from the S, W, S-nolock and retest cells". Under 005, T5 reads the derivation record.
  Fix: item 2 of 005 should say it governs over A003's line for T5.
- **m2. Question 2 comes too late.** OPT:382 says "needed before registration". OPT:232 and item 1 (ii) put the
  source and round in amendment 005, which is sealed before A5. Fix: Question 2 is needed before A5, with Question 1.
- **m3. The dev seed is chosen by research.** Item 6 (OPT:338-339) lets research name the dev seed. Pilot briefs
  drive T1 (cost), T2 and T4. Trying many dev seeds offline and picking cheap or lock-heavy ones would steer funding.
  Fix: dev seed = sha256 of a fixed label and the grammar hash, written in 005. The A5 panel, if generated, uses the
  same rule on a separate stream.
- **m4. The listening key still needs a named holder and rules.** OPT:131-133 removes the custodian (REV-14:695-696)
  but leaves a key holder unnamed. Whoever builds the listening folders knows the key. "Revealed after the last
  rating" lets the holder pick when rating ends. Fix: name the holder and the folder builder (the same non-rater);
  fix a closing date and rater count in the protocol; the holder never collects ratings; after reveal, a check
  re-derives every folder from the revealed seed and compares hashes. Question 1's "no custodian" should say "no
  brief custodian; one listening-key holder".
- **m5. The corpus rejection is right but partly overstated.** OPT:174-175 and 292 say (b) "breaks" the project
  rule. CLAUDE.md's "No copied music/corpora" sits in the research-records rule, and the owner already allowed a
  private-fingerprint use (REV-14:376-386). The decisive reasons are genre coverage (OPT:180-182), training-data
  exposure (OPT:183-186) and a new licence use (OPT:176-179). Fix: say "needs an owner exception, as the fingerprint
  use did", and lead with the decisive reasons.
- **m6. O10 handling.** The owner answered O10 "Custodian, with conditions" (OPT:10-11). The recommendation to treat
  it as moot (OPT:125-127) reverses that answer inside Question 1. The "kept and counted" variant (OPT:129-130)
  conflicts with REV-14 inclusion rule 5 (REV-14:286-287). Fix: ask O10 again as its own question; if kept, amend
  rule 5 in REV-14 for holdout flags only.
- **m7. The estimand population changes and should be stated.** Sub-draws keep only draws that pass feasibility and
  inclusion on the frozen engine (OPT:67-69). The population is "grammar draws that pass inclusion on the P07
  engine", not the grammar. M4 diversity (AUDIT 2.5) is dropped (OPT:136); that is fine for independent draws, but
  say so. Fix: one line each in OPT 2.4 and REV-14 section 5.
- **m8. Feasibility seed mismatch.** OPT:68 runs "the kit's pre-seal feasibility step ... at the brief seed". KIT:387
  says feasibility uses "a fixed check seed (0), never a brief seed", and inclusion runs at the brief seed. Fix: pick
  one and say which.
- **m9. Item 5 misses order checks.** Item 4 requires the round after P07 and the full grammar before the value
  (OPT:331-333). Item 5 checks only "published before the registration commit". Fix: add both to item 5.
- **m10. Grammar custody.** The grammar is kept "outside the repo" (OPT:260) with no named location or backup. If it
  is lost, the hash cannot be opened and T5 fails. Fix: name a private, backed-up location and the person who holds
  it.
- **m11. Engineering estimate and the new failure route.** 4-6 h (OPT:85-88) covers a grammar reader, seeded
  derivation, engine compile and inclusion at each brief seed, MG-1110 checks, canonical JSON, a validator, goldens
  and Windows/Linux byte identity. That looks low. Item 3 makes this id a funding condition. Fix: give a range with
  the dependencies, and state in Question 1 that a late generator means Release.
- **m12. Plain language in the owner questions.** Question 1 uses "template grammar", "fixed by hash", "Round 8 id",
  "O10", "sealed amendment (005)". Question 2 uses "signature" and "proof" with no gloss, and says the owner reads the
  value "with its proof" though the owner cannot check it (M5). Fix: one plain gloss each ("a fingerprint of the file,
  so it cannot be changed unseen"; "a code anyone can check with a free tool"), and say who checks the proof.

## Answers to the eight questions, in one line each

1. Amendment 005 changes no number, but it widens funding, makes T5's count inert and changes three definitions
   (M6). It is admissible only if the owner approves it before A5, which has not started.
2. Per brief, no one can pick. Per distribution, research can, and can still change the grammar after A5 and pilot
   data (B2, M3, m3).
3. drand is sound for unpredictability and public checking. The open fallback, unchecked signatures and an unfixed
   engine build give a second draw (M5).
4. No. The freeze point cannot be met as worded (B1) and does not separate the grammar from research's own request
   templates (M3).
5. Not fully. Arm-specific bias in H2 and H3 is missing, and the "does not favour one arm" claim is wrong (M2). The
   outside-research rule loss is not stated (M4).
6. Rejecting (b) is right. "Breaks a project rule" is overstated; the decisive reasons are coverage, training exposure
   and licence use (m5).
7. It can work, but a named key holder, a folder builder, a closing rule and a re-derivation check are needed (m4).
8. Not yet. Question 1 overstates the seal and omits costs (M7); both questions need plain glosses and Question 2 is
   needed before A5, not registration (m2, m12).
