# Red team 2: 400 USD study brief-source options (study400-brief-source-options.md rev 2026-12-09c, 70314fc8d)

Date: 2026-12-09 (EST). This is the second independent red team for research. It registers nothing, allocates no MG
id, spends nothing and edits no other file. No run output, RC1 figure or study outcome was read. No randomness
beacon or relay was contacted. out/, the holdout, its backup and MidiGenesis-out were not opened, listed or searched.

Reviewed: [study400-brief-source-options.md](study400-brief-source-options.md) ("OPT") at 70314fc8d.
Checked against: [study400-funding-triggers.md](study400-funding-triggers.md) ("SEALED", aa9786350); amendments
[001](study400-funding-triggers-amendment-001.md) (35c4038c3), [002](study400-funding-triggers-amendment-002.md)
(cee7b2dd0), [003](study400-funding-triggers-amendment-003.md) (d85fcbb1f) and
[004](study400-funding-triggers-amendment-004.md) (added in 1bda1bbfc) ("A001"-"A004"); the first red team
[study400-brief-source-options-redteam.md](study400-brief-source-options-redteam.md) ("RT1");
[study400-readiness.md](study400-readiness.md) ("READY"); [design-gap-routes.md](design-gap-routes.md) ("DGR");
[h2-h3-power-check.md](h2-h3-power-check.md) ("POWER"); [r14-brief-authoring.md](r14-brief-authoring.md) ("KIT");
[../paper/candidate-studies.md](../paper/candidate-studies.md) ("CAND"). Line numbers are at the reviewed commit.

## Summary

| Severity | Count |
|---|---|
| Blocker | 1 |
| Major | 9 |
| Minor | 12 |

Short verdict. Most rev-b fixes hold. Option (a) is now close to ready, but amendment 005 still does not list every
sealed sentence it departs from, the drand genesis time is written into the amendment unmarked, and C005 quietly
pulls two P06 items (the P08 reviewer and the T_W hash) before A5. Option (e) is honest about what it gives up, and
the sealed rule does give Release under it. But its money route is wrong as written. An owner spending decision made
after A5 and before the decision moment is a widening change that sealed section 9 forbids. Calling 005-e
"narrowing only" hides that the (e) package as a whole widens funding.

## 1. Rev-b dispositions that do not fully fix their RT1 finding

| RT1 finding | Status | Why | Here |
|---|---|---|---|
| B1 freeze point | Fixed | Freeze tied to commit C005; merges are disclosure only (OPT:526-556) | - |
| B2 grammar changeable | Fixed in rule | Closed defect list D1-D5, any other change makes T5 unknown (OPT:531-541, 650-653). In practice no fix is possible before A5 (OPT:539-541); this is stated | - |
| M1 set public before decision | Partly | Round after the decision and narrowing cut are in. The list of sealed sentences the cut departs from is incomplete | M2 |
| M2 arm bias | Partly | Claim withdrawn. "No weight is set by judgment" is not true for forms, track sets, keys, tempos and change signs | M5, m11 |
| M3 templates and grammar | Partly | Template hash in C005, but C005 needs the P08 review note and the T_W hash, both P06 items | M4 |
| M4 outside-research rule | Fixed, one slip | CAND rewording says "drawn after registration"; the draw is after the decision moment | m3 |
| M5 grinding | Partly | Chain hash and key pinned. Genesis time, period and scheme are not pinned for a hand check; void and correction rules conflict | M3, m2 |
| M6 Effect | Partly | Item 10 rewritten but omits section 6 and misplaces the "Final n" sentence | M2 |
| M7 Question 1 | Partly | Several costs of (a) and (e) still missing | M7 |
| m3 dev seed | Partly | Seed fixed by rule, but research can compute it before committing the grammar and grind it | M6 |
| m10 grammar custody | Partly | One remote is named as the backup | m12 |
| m1, m2, m4-m9, m11, m12 | Fixed | - | - |

## Blocker

### B1. Option (e)'s spending decision is inadmissible in the window it recommends

Evidence.
- SEALED:207-209: "The owner either accepts the outcome the table gives or releases the money. The owner may not fund
  more arms or a larger n than the table gives. Any other choice is a dated deviation". This route sits inside
  section 7, "The decision moment", of which "There is exactly one" (SEALED:203).
- SEALED:226-227: "A change made after A5 has started may narrow funding but never widen it." A004:18-19 repeats it.
- OPT:377-382 rests Draft 2 on the section 7 route. OPT:385-390 then asks for the owner decision "before A5, or at the
  latest before the paid pilot's first send", and says "nothing breaks if A5 has started".
- OPT:437 ("None hard"), OPT:436 ("allowed any time") and OPT:755-756 ("it only narrows the rule, so it can be made
  at any time") repeat this to the owner.
- A decision given between A5 and the decision moment is not a section 7 choice: it is not made at the decision
  moment, on the decision record. It is a standing change to what follows Release. Without it the rule gives Release
  and no paid block; with it a paid block of up to about 300 USD runs. That widens funding after A5, which section 9
  forbids.

Effect. If the owner picks (e) after A5 has started and gives a figure before the decision moment, the paid block
breaks the sealed rule. The paper tells the owner this is safe.

Fix.
- Name only two lawful routes for Draft 2:
  1. **Before A5**: Draft 2 is sealed as a widening amendment (005-e2), approved by the owner before A5, like 005.
  2. **At the decision moment**: the owner's section 7 "other choice", written in the one decision record after T1-T6
     are recorded, labelled a dated deviation and exploratory. It quotes SEALED:208 and states that it funds more
     than the table gives.
- State that no spending decision may be given between A5 start and the decision moment.
- Under route 2 the owner sees T1-T4 before choosing the figure. Say so. It is acceptable because every result is
  exploratory, but it is not "no pilot record can be said to have shaped it" (OPT:387-388).
- Correct OPT:436-437, OPT:448-450 (5A.7 first bullet) and OPT:755-756 to match.

## Majors

### M1. 005-e is narrowing only by itself; the (e) package widens, and Draft 2's departures are not listed

Evidence.
- 005-e is in effect a no-op statement: the sealed rule already gives Release with no certificate (OPT:368-371). The
  paid block lives in Draft 2, labelled "not an amendment" (OPT:408).
- Draft 2 departs from sealed sentences that are not named anywhere in OPT:
  - SEALED:28: under Release "all held money is released". Draft 2 spends it. OPT:373-374 says the money "does not
    move to any other use", then Draft 2 moves it.
  - SEALED:29: "D never runs under outcome 3." Draft 2 runs D "by its own condition" after Release (OPT:416).
  - SEALED:178: "never funds D without F2". True only if the exploratory block counts as F2; say which.
  - SEALED:81 and SEALED:161: the 100 floor of T1 and of D's condition. Draft 2 lowers the T1 floor to 60
    (OPT:416-417); D's floor is not mentioned.
  - SEALED:208: "may not fund more arms or a larger n than the table gives".
- The deviation row text (OPT:424-426) calls 005-e "narrows" and the spending decision only a "section 7 deviation".
  It never says "widens".

Is the floor change admissible? Yes, but only by one of the two routes of B1, and only as a stated widening. The
reason given (no power target for an exploratory block) is sound. Lowering it widens funding: cost cases that the
sealed T1 would release (n_fit 60-90) now fund a block.

Fix. Add a short "departures" list to Draft 2 naming the five sentences above. Mark the package "widens funding;
exploratory" in 5A.6, the deviation rows and Question 1. Say whether D's floor is also 60.

### M2. Amendment 005 item 10 still misses sealed sentences it departs from

Evidence.
- SEALED:191-195, section 6 "Forbidden (never read for this decision ...)": "any figure from the withheld set of the
  400 USD study". Item 3 (OPT:627-631) reads N_w, a count of the withheld set, and uses it to change the decision's n.
- Item 10 says no "forbidden input ... [is] changed" (OPT:669-670). With item 3 in force, that is not true.
- Item 10 quotes "Final n ... is recorded before the withheld set is opened" as section 7 (OPT:667). That sentence is
  section 5, "Final n" (SEALED:166-167). The deviation row lists "SEALED 2 (steps 4, 7), 3, 4 (T5), 7, 9" (OPT:684)
  and omits sections 5 and 6.
- Minor parts of the same gap: T5's "all three ids" (SEALED:132) becomes four (item 4); T5 "Who and when. The PM, at
  the decision moment" (SEALED:131) no longer holds for input (a), which the generator computes earlier.

Fix. In item 10 and the "Check against the sealed rule" paragraph (OPT:672-676): name section 6's forbidden withheld
figure, say item 3 reads one such figure after the decision, for the cut only, and remove "no forbidden input". Move
the "Final n" quote to section 5. Add sections 5 and 6 to the deviation row.

### M3. The drand genesis time, period and scheme are written into amendment text without a hand-check mark

Evidence.
- OPT:494-496 says research "expects" chain hash 52db9ba7...e971, genesis 1692803367 and period 3 s, and that they
  "must be checked at sealing". It does not say they were written from memory and cites no source document.
- Amendment item 1 (OPT:619-620) asks for a hand match of the chain hash and the public key only.
- Item 5 (OPT:636) and section 6 (OPT:498) hard-code "R = ceil((T - 1692803367) / 3) + 1" with no mark. Question 2
  (OPT:766-767) relies on it.
- If the true genesis is earlier than written, R names a round that fell before T, maybe before the decision record
  was pushed. Item 9 (OPT:655) then voids the cut and F2 is released. If later, the round is late but harmless.
- The signature scheme (quicknet's unchained BLS on G1, as this reviewer recalls) is not pinned. `beacon-verify`
  needs it. This reviewer's memory agrees with the three numbers, but that memory is also unverified.

Fix. In section 6 and items 1 and 5, replace the literals with symbols: [chain hash], [public key], [genesis_time],
[period], [scheme id], each "copied by hand from the `/info` page of both relays at sealing; the values in OPT
section 6 were written from memory and are not a source". Write R = ceil((T - genesis_time) / period) + 1. Add to
item 9: T5 is unknown if any pinned value differs from either relay's `/info`.

### M4. C005 before A5 pulls two P06 items forward, and no one is told

Evidence.
- C005 must hold "the P08 grammar review note" (OPT:529-530, 617-618), written by "the P08 independent reviewer"
  before the grammar hash (OPT:205-208).
- That reviewer is open owner decision O09, needed by P06 (READY:120), and P06 comes after A5 (READY:33).
- C005 also hashes T_W (OPT:528-529). DGR:456 says "T_W is a `<P06>` value".
- So (a) needs the owner to name the P08 reviewer, and the reviewer to finish a grammar review, before A5. It also
  fixes T_W's text before A5; any later P06 change becomes a dated deviation (OPT:542-543).

Fix. State both pull-forwards in 2.2, section 7 point 1 and Question 1 (owner time and a new pre-A5 step). Or allow a
named interim reviewer for the grammar note, with the P08 reviewer confirming it later; say which.

### M5. "No weight is set by judgment" is not true as written

Evidence.
- OPT:72-74: the grammar holds "form templates per genre, track sets (3-6 tracks, roles, GM programs, registers,
  engines), key and tempo ranges".
- OPT:199-204 gives mechanical rules for scope kind, genre, number and kind of checks, change size and phrasing, then
  says "No weight is set by judgment". No rule is given for forms, track sets, track count, engines, keys or tempos.
- The change-size rule gives examples ("plus or minus 2 bars", "plus or minus 25% density", OPT:202-203) but not how
  the sign is chosen.
- Defect D4 (OPT:536) can only catch weights that differ from a stated rule.

Fix. Either give a mechanical rule for each remaining choice (for example uniform over the listed templates, track
counts and keys; sign by a named sub-stream draw), or reword to "The weights listed here are set by rule; the menus
of forms, track sets, keys and tempos are research's judgment", and add that to 2.3's costs.

### M6. Research can still grind the dev seed (RT1 m3 not closed)

Evidence.
- dev seed = sha256("mg.study400.dev/1" || grammar sha256) (OPT:642).
- Research computes the golden vectors, "the stream bytes, the draws and the canonical plan text", "with a standard
  sha256 tool" (OPT:79-81).
- So before committing C005, research can try cosmetic grammar variants (a comment, a space) and see which genres,
  scope kinds and check kinds `dev/pilot` would give. The pilot drives T1 (cost), T2 and T4 (lock refusals). Check
  kind moves T4 (OPT:136-137).

Fix. Take the dev seed from a value research cannot know when it commits: for example a drand round named in C005,
at least one hour after C005 is pushed (one more owner reading), checked by the same tool. Or fix the 10 pilot slots'
scope kinds and check kinds by the slot design, so the seed can move only wording and notes. State the residual.

### M7. The owner questions still omit costs of both options

Evidence and gaps.
- (a), Question 1 (OPT:716-734) does not say:
  - research time, about 10-16 h (OPT:104-105);
  - the pre-A5 P08 reviewer and T_W fix (M4);
  - the generator must exist before the paid pilot, not only by the decision (m8);
  - the main block waits about two days after the decision for round R, about five more on an outage
    (OPT:497, 507-509);
  - a mistake in the rules cannot be fixed after the lock, except from a short defect list (OPT:531-541).
- (e), Question 1 (OPT:741-758) does not say:
  - when the dollar figure must be given (B1);
  - that the floor drops from 100 to 60 cases (M1);
  - that the 28 USD pilot is spent even if no figure is later given (m5);
  - that one listening-key holder is still needed (OPT:319);
  - research agent time, about 10-20 h (OPT:322-323).
  It also calls 005-e "only narrows ... can be made at any time" (OPT:755-756), which misleads (B1, M1).
- The opening line "Nobody on the project should be able to see or pick them" (OPT:715) is a goal that (e) fails.
  The (e) bullet should say so.
- Question 3 (OPT:774-782) says how the holdout check works "under the program design" only. It does not say how it
  works under (e).

Fix. Add each missing item in one plain line under the option it belongs to. Add one line to Question 3 for (e).

### M8. Sentences that predict outcomes

Evidence.
- OPT:452-454: "A confirmatory test will likely end 'not distinguishable at this n'." This predicts the result. It
  contradicts OPT:52-53 ("Nothing here ... predicts which case holds"). POWER's figures are under assumed central
  values (POWER:19, 55, 60); the high case gives H3 power 0.72-0.89 (POWER:66-67). The sentence argues for (e).
- OPT:163, OPT:661-662 and OPT:733: the yield "will almost always pass", "N_yield should be near 210". No grammar and
  no generator exist. With 8 sub-draws a slot fails with probability (1 - p)^8. At a per-draw pass rate p = 0.1 that
  is 0.43, so N_yield is about 120, below 130.
- OPT:460: "a precise interval". At n = 100-150 and central power 0.19-0.39 the interval is not precise.

Fix. Replace OPT:452-454 with: "Under the central assumptions, power is about 0.26 (H2) and 0.19 (H3) at n = 100. The
true values are unknown." Replace the yield sentences with "expected to pass if most draws pass inclusion; untested".
Drop "precise".

### M9. Option (e) checks inclusion on an engine that is not the study engine

Evidence.
- (e) checks inclusion rules 1-4 before the list is frozen (OPT:303-305), and the freeze is before the pilot or A5
  (OPT:306-307). That is well before P07. Round 8 is a reengineering round.
- (a) runs inclusion on the P07 engine (OPT:84-86); REV-14 inclusion is at the brief seed on the frozen engine.
- OPT:314-315 concludes "no 1.3 margin is needed". If the P07 engine realises different base notes, briefs can fail
  inclusion at run time, and base songs differ from those research checked.

Fix. Re-run inclusion on the P07 engine; drop failures in list order; keep a margin (for example 1.15). Say what
happens if fewer than n remain. Add this to 5A.1 and Draft 2.

## Minors

- **m1. Draft 2 is ambiguous on T1.** "The block runs only if T1 and T2 are met" (OPT:415) uses the sealed T1, whose
  threshold is 100 (SEALED:81); the next sentence lowers the floor to 60 (OPT:416-417). Fix: define T1e (n_fit at
  least 60) and use it in both places, and for D.
- **m2. Signature correction conflicts with the void rule.** OPT:504-506 and item 5 (OPT:637-638) let a wrong copy be
  corrected from the same round. Item 9 (OPT:655-656) voids the cut if "the signature fails `beacon-verify`". Fix:
  "the final recorded signature fails".
- **m3. Stale wording.** CAND D1 (c) rewording says "drawn after registration" (OPT:697); the draw is after the
  decision moment. Amendment 005's reason cites "rev 2026-12-09b" (OPT:614). Fix both.
- **m4. Amendment 004 SHA left blank.** Both drafts say "amendment 004 ([sha])" (OPT:397-398, 609). The file was added
  in 1bda1bbfc. Fill it after checking.
- **m5. (e) spends the pilot before the figure exists.** 005-e item 2 runs the 28 USD pilot (OPT:403-404). With no
  owner figure, "the paid money stays unspent" (OPT:421-422), yet the pilot was spent for a Release fixed in advance.
  Fix: under (e) the paid pilot runs only after an exploratory figure exists (B1 route 1), or say it may be wasted.
- **m6. (e) list order and order seed can be chosen by research.** The order seed is a hash of the list (OPT:312-313),
  and "the first 150 included ones [are] kept in list order" (OPT:314-315). Research writes the list and can compute
  both before freezing. The freeze may also come after A5 (OPT:307), after research has seen A5's brief-level data
  (READY:92). Fix: freeze before A5; state the order grinding as a limit, or take the order seed from a later public
  value.
- **m7. 5A.6 overstates.** "the same paid money" and "saves ... the widening amendment" (OPT:443-444). (a) spends up
  to 400 USD by rule; (e) spends 28 USD plus an unknown figure, and its package widens (M1).
- **m8. The generator is on the pilot's critical path.** The paid pilot's 10 briefs come from the generator
  (OPT:164-166; item 6, OPT:643-644). The Release-risk text names only the decision moment (OPT:112-114, 729-731).
  Item 6 says dev briefs "include" generator briefs, so a hand-written fallback seems allowed. Fix: say whether the
  pilot waits for the generator or falls back to hand-written briefs.
- **m9. Two ambiguities in the round rule.** "The date of the decision record" (OPT:497, 635) has no time zone; T is
  in UTC. "The first Bitcoin block whose header time is at or after T + 96 h" (OPT:508-509): header times are not
  monotonic. Fix: date in EST; "the lowest height whose header time ...".
- **m10. The cut's money and the second derivation's timing.** Item 3 lowers n after money is committed for the larger
  n (OPT:627-631); it does not say the difference is released. Item 9's "second derivation" void (OPT:658) has no
  deadline; it could fire mid-block. Fix: release the difference; require the second derivation before the first
  main-block call.
- **m11. Arm-bias examples lean one way.** Two of three examples favour W (OPT:130-134). "Direction unknown"
  (OPT:127-129) is fair for the net effect, but say "the examples lean toward W; the net direction is unknown".
- **m12. Two estimates and custody.** (e)'s 150-170 briefs in 10-20 h (OPT:322-323) is about 4-8 minutes per brief,
  against the kit's 15-20 minutes for a person (KIT:421), plus inclusion and MG-1110 fixes. Give a range or a reason.
  The grammar's only copy outside the worktree is MG-doc, and "GitHub keeps the backup" (OPT:544-545) is one remote,
  not a backup. Name a second copy.

## Answers to the five checks, in one line each

1. Rev-b fixed B1, B2 and most minors; M1, M2, M3, M5, M6, M7, m3 and m10 are only partly fixed (section 1).
2. The sealed rule does give Release under (e) (SEALED:47-49, 126, 154). A new owner decision can fund an exploratory
   block only before A5 as a widening amendment, or at the decision moment as a section 7 deviation that quotes
   SEALED:208; not in between (B1). The floor change to 60 is admissible by either route as a stated widening (M1).
   005-e alone is narrowing; the (e) package is not (M1).
3. Item 10 misses section 6's forbidden withheld figure and misplaces the section 5 "Final n" sentence (M2). The chain
   hash is marked for checking, but the genesis time and period are hard-coded in item 5 without a mark, and the
   scheme is not pinned (M3).
4. The questions read plainly and stand alone, but miss several costs of (a) and (e), and mislead on 005-e's timing
   (M7, B1).
5. OPT:452-454 predicts the result; the yield sentences predict an untested count; "precise interval" overstates
   (M8).
