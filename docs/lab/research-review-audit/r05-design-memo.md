# R05: design reconciliation memo for the 400 USD study (REV-14 arms against master plan section 7.3)

Status: research memo for the owner, sent through the PM, 2026-12-09. It closes readiness row R05 and prepares owner
decision O13 ([study400-readiness.md](study400-readiness.md), 33805182e). It registers nothing, allocates no MG id and
spends nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were not opened.

Pins: master plan section 7.3, `round8-master-plan.md` on origin/round8/refactor 73926b254 (cited "master");
`round8-plan.md` on origin/round8/integ c4b46f8aa (cited "r8plan"); REV-14 register and protocol draft
([rev14-candidate-studies.md](rev14-candidate-studies.md), [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md));
[../paper/candidate-studies.md](../paper/candidate-studies.md); S-9 clauses
([s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md), 1daa3f7c2); RC1 costs from
[../paper/v2/rp031-stage1-commands.md](../paper/v2/rp031-stage1-commands.md) (step 0 at 474afb218, stage 2 table at
50ee0f937, P011 at 1386e257b) and [../paper/v2/rp031-report.md](../paper/v2/rp031-report.md) (b73c8de7f).

## 1. The two designs side by side

| | Option R: REV-14 (CS-1 + CS-2) | Option M: master 7.3 |
|---|---|---|
| Question | When a user asks to change one part, does scoped regeneration under locks keep the rest intact and need fewer edits than whole-song regeneration? Secondary: is the benefit the locks or the scoped request? | With identical locks and the same generator, does contextual regeneration (declared adjacent notes, motif, other roles' onsets) do the requested edit better than basic lock-and-replace? |
| Arms | S (LLM scoped plan, locks applied, 1 repair); W (LLM whole-song plan, "keep everything else", no locks, 1 repair); S-nolock (S request, no locks); R0 (base unchanged); E0 (engine regenerates the scope, locks, no model); Q-S, Q-W (local Qwen) | B (native basic lock-and-replace); C (B plus declared context); A (unrestricted whole-song, technical control only); optional D (AI contextual planner under the same protections) |
| Paid arms | S, W, S-nolock | D only, if justified after A5 |
| Unit | One brief; seeds, replicates and files nested | One brief; 3 seeds nested (example 101, 307, 719) |
| Primary | P (locked-material preservation) and E (edits needed), Holm m = 2, exact Wilcoxon on W - S | Not fixed. Chosen after A5 from: (1) paired requested-edit success, (2) an independent boundary or continuity measure, (3) blinded keep/edit preference. Locks and file validity are hard gates in every arm |
| n | Target 100, range 60-150 by the final-n rule; 130 briefs written | "Around 30 briefs illustrative, not a fixed N"; example 30 x 2 arms x 3 seeds = 180 attempts, 30 units |
| Power assumption | Two-sided alpha 0.025 (Holm step 1), power 0.80, Wilcoxon efficiency 0.955: MDE d_z about 0.32 at n = 100; d_z 0.4 needs about 63; floor 60 | Not stated. For a binary primary the analysis is exact McNemar. From the MG-1047 goldens: b = 6, c = 0 gives p = 0.03125; b = 8, c = 1 gives p = 0.0390625. So a significant result needs at least 6 discordant briefs, nearly all one way. Master's own guide: under about 10% discordance a binary endpoint is likely uninformative |

Both designs share the brief as unit, fresh sealed briefs, no RC1 pooling, oracle-scored endpoints, the 400 USD hard
cap with worst-case reservation, and gates P01-P12. Two facts link them:
- **B is E0.** Master's B (existing lock-and-replace) and REV-14's E0 (engine regenerates only the scope, locks
  applied, no model) are the same 0 USD mechanism: MG-1059 scoped regeneration, also control P1 of S-10.
- **The REV-14 floor collides with "around 30".** REV-14 forbids a confirmatory design below 60 briefs. Under
  option M the primary arms cost 0 USD, so n is limited by brief authoring and custody (O03), not by money. A native
  primary at n 60-100 is affordable.

## 2. Cost per cell from RC1 (committed figures only)

RC1 had no scoped arm, no whole-song "keep everything" arm and no context arm. Its cells are whole-song MGL plans
written from a brief. They are the nearest cost analogue only. Per XR-21, a cell with no RC1 analogue says "no RC1
measure". The RP-031 report's median table (section 7) is still empty, so only stage 1 maxima are cited.

| RC1 measure (RP-031, `claude-opus-5-5`, effort medium) | USD |
|---|---|
| Arm A (one MGL plan, at most 1 repair): largest stage 1 cell | 0.164776 (2x: 0.329552) |
| Arm B (plan with read-only tools): largest stage 1 cell | 0.119724 (2x: 0.239448) |
| Arm D (10 one-shot plans, no repair): largest brief | 0.820440 (about 0.08 per plan) |
| Arm C (`aisong` route): largest brief | 0.769500 |
| Worst-case reservation, step 0: A+B, 12 cells / D, 60 cells / C, one brief | 9.351000 / 11.218800 / 46.700890 (C refused at 40.00 room) |

| Cell in the new study | Planning price used | RC1 analogue | Fit |
|---|---|---|---|
| R: W (whole-song plan) | 0.60 | Arm A, 2x max 0.33 | Planning price is conservative |
| R: S, S-nolock (scoped plan) | 0.30 | No RC1 measure | Scoped requests carry the base song as input; token size unknown |
| R totals at n = 100 | 159 planned, 239 committed (80 reserve), 161 headroom | | From protocol section 13 |
| M: B, C, A (native) | 0 USD; time and compute recorded | none needed | |
| M: D (contextual plan, 1 repair) | not set | Arm A as sensitivity: 2x max 0.33 per cell | Context adds input tokens: no RC1 measure for that |
| M: D at n = 60, 1 or 3 seeds | about 20 or 59 USD at 0.33 per cell (sensitivity only) | | Well under the cap |

## 3. Instruments each option needs (MG ids from findings-backlog.md and r8plan)

**Both options (0 USD measurement stack).** MG-1037 note tuples (FB-001); MG-1102 lock and edit-cost oracle with
goldens and mutation log (FB-002); MG-1045 product-side P, D_lock, E (FB-003); MG-1049 and MG-1050 scope checks
(FB-004); MG-1054 undefined key never "met" (FB-068); MG-1103 controls N1-N4, P1-P3 (FB-007); MG-1059 scoped
regeneration with locks (B, E0 and P1); MG-1043 and MG-1044 bench mode, seeded arm order and fidelity fields (FB-006,
FB-011); MG-1047 exact McNemar (FB-005); MG-1097 and MG-1098 qualified release and zero-send rehearsal (P07); research
R01, R02, R03, R11.

**Option R adds** the paid safety chain: MG-1078 real dry-run and `mg.auth/1` (FB-012), MG-1079 cumulative cap and
durable reserve, X06 sign-off (J01) before both. It also needs a W template and an S-nolock route that sends the S
request without applying locks. No r8plan row names that route; it must be checked at P03.

**Option M adds** MG-1060 (reject and undo), MG-1061 (read-only RegionContext: the C arm) and MG-1062 (fair two-arm
comparison registered as kit operations), all wave 3, G14. Three gaps have no row:
- an independent boundary or continuity oracle for primary candidate (2). The closed scope-check list (key, range,
  density, program, bar count) does not measure continuity, which is what C is meant to improve;
- a fidelity field for the context given to an arm (for example a context-payload hash: empty for B, declared for C).
  Without it B and C are indistinguishable to the checker;
- an arm-D planner path. MG-1078 and MG-1079 are needed only if D is paid.

## 4. Pilots: paid pilot against the free A5 pilot

They are not alternatives in time. A5 is a 0 USD native pilot on the nine-brief dev panel, before registration; it
picks the primary. The REV-14 paid pilot (10 research-written dev briefs, 30 paid cells, about 12 USD planning) runs
after P06, P07 and P08 and reads only cost, validity and refusal mechanics. So **A5 comes first in every option.**

What A5 can do for each option:
- **M:** exactly what master 7.3 asks: B and C discordance with its interval on nine briefs, failure patterns, and the
  choice among primaries (1)-(3). Needs MG-1059..MG-1062 and controls N1, N3, P1. This sits at the end of the longest
  engineering chain (MG-1037 → MG-1054 → MG-1059 → MG-1103 P1).
- **R:** A5 cannot preview S or W without a provider. It can run E0 against a native whole-song regeneration, which
  bounds how much a whole-song route loses on locked notes, and Q-S and Q-W on local Qwen (0 USD, outside the cap) as
  a mechanics check. Qwen results never stand in for Claude.

The paid pilot is needed only if a paid arm is kept (S, W, S-nolock or D).

## 5. S9-5 mechanism map

Mechanisms: M1 locked; M2 unlocked, registered whole-song template; M3 unlocked, same request as M1; M4 null; M5
offline locked; M6 loopback.

| Arm | Mechanisms | Note |
|---|---|---|
| R: S | M1 | |
| R: W | M2 | |
| R: S-nolock | M3 | |
| R: R0 | M4 | |
| R: E0 | M5 | Same as M: B |
| R: Q-S / Q-W | M6 + M1 / M6 + M2 | |
| M: B | M5 | Not M1: no provider call |
| M: C | M5 + context (no mechanism yet) | Needs a new mechanism, proposed "M7 declared context", and its fidelity field |
| M: A (native) | none fits | Needs "M8 offline unlocked whole-song". If A is a paid LLM whole-song plan, A = M2 |
| M: D (paid) | M1 + M7 | On local Qwen: M6 + M1 + M7 |
| M: controls (outside-scope, empty candidate, etc.) | M4 for the null case; others are S-10 N1-N4 | |

Option R maps fully onto M1-M6. Option M does not. S9-5's tentative line "B and C = M1, A = M2" is wrong for native
arms: B and C make no provider call, so they are M5. The fix (M7, M8 and the context field) is a P06 edit to S9-5 and
an MG-1044 field. It is not made here.

## 6. Risks

Option R:
- Ceiling: P under S is near 1 by construction, so H1 mostly measures W's loss. Master 7.3 warns against a
  deliberately weakened baseline. A reviewer may read W ("keep everything else the same", no locks) as one.
- E is zero-inflated; ties cut Wilcoxon power. E is a repair price, not editor effort.
- Depends on X06, wave 4 and the wave 5 qualified release before any data; 239 USD committed.
- S-nolock may be uninformative if the model rarely touches locked material.
- No RC1 cost measure for scoped cells.

Option M:
- The endpoint may be uninformative: B and C share locks and generator, so requested-edit success may agree on nearly
  every brief (under about 10% discordance). Then master says narrow to exploratory, not spend.
- Primary candidate (2) has no independent oracle row. Candidate (3) rests on the owner and volunteers; with n = 1
  it is the owner's paired judgments, not audience preference.
- Nine briefs cannot set a threshold; A5 gives an interval and a pattern only.
- It addresses the paper's weak claim C07 (locks) only through hard gates and controls, not by a comparison.
- C depends on MG-1061 and MG-1062, late in wave 3.

Both: the sealed brief set (O03) has the longest lead time; the custodian must exist before P05.

## 7. Recommendation

**Take option M as the frame, with REV-14's measurement stack, and run A5 first.** Concretely:
1. Primary question: native B vs C under identical locks. Locks (D_lock = 0) and file validity are hard gates in
   every arm, scored by the MG-1102 oracle. P and E stay as gate and candidate measures; "acceptable export" (E = 0)
   is primary candidate (1).
2. A5 (0 USD) on the nine-brief panel picks the primary under master's rule, before any fresh brief is opened.
3. n: at least 60 briefs (the REV-14 floor). It costs nothing in USD; it costs authoring time.
4. One paid arm at most: D, a contextual scoped plan under the same locks (the REV-14 S request plus the C context),
   sized after A5 from RC1 cost as sensitivity (about 20-59 USD at n = 60). W is kept only as master's A technical
   control, never as a preference competitor. S-nolock is dropped: with locks a hard gate in every arm it tests
   nothing the primary needs.
5. Fallback, written now: if A5 shows no informative endpoint (discordance under about 10% and no valid continuity
   oracle), the study narrows to exploratory B vs C and the owner may then pick REV-14 S vs W with E as the single
   primary, before P06.

Reasons:
- It follows the plan in force (master 7.3, owner-approved OD-R8-14) and its fair-baseline rule; it avoids the S vs W
  ceiling.
- The primary costs 0 USD, so n can reach the 60 floor that the "around 30" example misses, and most of the cap
  stays unspent unless D earns it. Master says there is no commitment to spend the full 400 USD.
- A5 is required anyway; it does real selection work only under M.
- B = E0 = P1 means the engineering stack is already the REV-14 one; only MG-1061, MG-1062 and the three gaps in
  section 3 are extra.

Effects on other owner decisions if the owner agrees: O02 (W route) and O05 (S-nolock) fall away; O04 becomes the
native n and a D budget; O11 (scope kinds) still applies; O14 (headroom) grows.

## 8. The owner question (O13)

"For the 400 USD study, which design do you choose? The free A5 native pilot runs first in every option, before
registration; a paid pilot runs only if a paid arm is kept, after P06-P08."

1. **Master 7.3 frame with the REV-14 oracle stack (Recommended).** Native B vs C primary at 0 USD, n at least 60;
   locks and validity as hard gates; one optional paid D arm sized after A5 (about 20-59 USD); W only as a technical
   control; S-nolock dropped; fallback to S vs W if A5 finds no informative endpoint.
2. **REV-14 as drafted.** Paid S vs W primary with S-nolock, n = 100 (60-150), 159 USD planned and 239 committed;
   B vs C run beside it at 0 USD as exploratory only.
3. **Both as separate families.** Native B vs C primary plus REV-14 S vs W as a second paid study with its own Holm
   family and pilot stop (about 239 USD committed); needs two brief sets or one larger set, and more custodian time.
4. **Master 7.3 strictly native.** B vs C only, no paid arm; the 400 USD stays unspent for now.
