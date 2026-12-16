# Reframing the research around the MGChart improvement loop (research proposal, 2026-12-16)

Status: proposal for the owner. It changes no registered result, no frozen record and no engineering acceptance rule.
Inputs: three Codex documents of 2026-12-16 the owner shared ("MGChart takeover programme", 42 pages, steer/codex
26144fe2e; "Offline music experiments", 14 pages; "Unattended musical review", 8 pages; cited below as TP, OX and UR
with page numbers), the paper (assertionoutline.md, manuscript.md at R), the MG-3593 free-slice ruling (0b733350a)
and research's MGChart proposal (mgchart-ai-tools-proposal.md, E1-E14).

## 1. What the new work shows, and what it does not

**Shown (process facts):**
- Claude writes usable MGChart songs: the funk and industrial 400 were written by Claude, and the frozen 20-chart
  F1 free test passed 20 of 20 (MG-3593 counted run, ruling 0b733350a).
- Codex's tools take a written chart through explicit, checked edits against a pinned parent, refuse unsafe changes,
  keep evidence and replay decisions exactly (OX: the 21-song replay, 37 choices, 7 charts above 90, 0 album changes).
- Seven funk titles (001, 002, 031, 060, 061, 073, 146) are installed above the CHART threshold of 0.90 (TP 1).
- Testing linked edits as a whole matters: on 124 each half fell from 81.024 to 79.768 and the pair reached 81.515
  (TP 5, 39).
- Volume is not progress: on 002, 200 exports gave 157 dual gains and zero strict passes (TP 38).
- Ceilings can be computed: with timing fixed, 0 of 193 open titles can pass at their current velocity spread
  (TP 3, 27).

**Not shown:**
- That a higher CHART score sounds better. No measurement links the score to sound or to a listener. The documents
  say so themselves: "A technical pass is evidence of a specific result. It is not a judgment of artistic merit"
  (UR); "Sound quality was unverified" (TP 5).
- The one sound check run (146) did **not** confirm the score: the isolated comparison gave inconsistent gains and a
  weaker transient, so the installed version was kept (TP 5, 39).
- **The recent gains come from one term.** In the private 14, the four improved versions each match one unit of
  pitched velocity spread (+0.06056935 CHART, +0.05249344 MIDI points; "All four improvements came from the same
  weighted term", TP 5, 39). The room above 90 for the other 193 titles depends on widening that same spread
  (0 at current spread, 34 at 119, 179 at 126; TP 3, 27). The programme itself says these spans are sensitivity
  checks, "never targets for setting velocity" (TP 27). Today, "crossing 90" is in large part "wider velocity range".

The owner's own sense that the funk set sounds much better is real and worth acting on, but under the standing rule
it is informal and is not evidence in any document. That gap is the heart of this proposal.

## 2. The metric problem, in plain words

The loop is now good at one thing: raising a declared number safely. The number is a hand-weighted sum of symbolic
terms (lead steps and moves, leap recovery, coverage, velocity spread and others; TP 25, F15-F16). Nobody has shown
which terms track "sounds better", and the paper's own claims warn about exactly this:
- C13: symbolic metrics are diagnostics, not quality measures; each must be checked against its construct.
- C06: a revision loop raises what its check measures; in the one adjacent study, the judge score rose while rated
  quality stayed flat or fell.
- C14: one fixed weighted sum discards distinct trade-offs; 006 is a live example (two takes with tied scores, one
  adding 17 semitone contacts and one adding none; "Scores alone cannot establish masking", TP 5).

If the AI is told "get the CHART above 90", the easiest lever is the one it will find, and that lever is now known
(velocity spread). That is Goodhart's law in this project.

## 3. A better target for the AI

Keep the 90 gate as engineering's acceptance rule (owner-approved, TP 6-14). Research does not change it. But change
what the AI is asked to aim at, and what research reports, to a **target card** per song:

1. **A musical question in words** (for example, "let the lead come through when the band returns"; UR: intent and anchors), written before scoring.
2. **One or two named terms that should move, with a direction and a minimum useful change**, chosen to fit the
   question. Not the total.
3. **Protections**: hook, accents, stops, kick-bass relation, lead identity (TP 10-11; already in the design).
4. **Guards the editor cannot see**: terms not named in the card, checked afterwards. A gain that comes only from a
   term the card did not name, or from velocity spread alone, is reported as such and earns no "better" label.
5. **A sound check when the question is about sound** (masking, attack, clarity), using the Review35 audio measures
   (UR: Review35 checks). Where the audio is unclear, keep the parent (already the design).

How the AI knows what to target: it gets (a) the per-term diagnosis of the song with the weakest passages located
(F16), (b) a map of which edit operators move which terms (section 4, RQ3), (c) the protections, and (d) the memory of
what worked or failed on similar questions (UR: decision memory). It then proposes a small set of explicit choices; the runner
decides. The AI never sees the hidden guards.

## 4. The next iteration of research: six questions

All offline unless marked. No paid API spend. Claude Code CLI runs only under the owner's existing subscription
rules, as a separate arm.

| RQ | Question | Data and method | Needs |
|---|---|---|---|
| RQ1 | Does the CHART score track sound? | For the 7 qualifiers and matched parents: Review35 audio measures (loudness-matched attack, masking windows, energy in rests) per changed passage. Report agreement, not a verdict. | Music's REAPER renders (kept in out/), no new tools |
| RQ2 | Where do crossings come from? | Per-term decomposition of every recorded gain and crossing (F16 output); recompute each title with velocity spread held at its parent value. | F15/F16 output from engineering |
| RQ3 | Which levers move which terms? | Operator-effect table: for each edit operator or profile (175 profiles, F06), the distribution of per-term deltas over the funk 200, with protections on. | F06 census output; free |
| RQ4 | Does writing with the target card beat writing then repairing? | Claude writes charts section by section with the per-term diagnosis and the operator map (design v2 F1-F8), against today's write-then-repair. First-pass F1 acceptance, per-term distance to genre bands, edits needed. | CLI arm, owner approval of a lane |
| RQ5 | Does the loop transfer? | Same loop on the industrial 200 (its own weights and bands); same reports. | Industrial weights from engineering |
| RQ6 | Does preference agree with the terms? | **Only if the owner changes the listening rule:** the owner's blind pairwise choices on about 20 parent-versus-candidate pairs, used only to check which terms predict the choice. Without it, "better sounding" stays unclaimed. | Owner decision |

## 5. What happens to the existing research

| Part | Action |
|---|---|
| RC1 exploratory record (X06 signed 2026-12-16), Linux reproduction (§257) | Finished. Kept as the paper's record. No new work. |
| Step W (Windows) and macOS reproduction | Parked, not dropped: they confirm an old build and do not help the new question. Restart on the owner's word. |
| Paper claims C01-C20 | Kept as literature grounding. The paper is reframed around the loop: C01 (plan language) becomes "MGChart as the plan Claude writes", with the 400-song F1 evidence; C05-C07 (tools, checked revision, edit contracts) become the loop's design case; C13-C17 (metrics, multi-objective, melody, timing and velocity, sections) become the target-card terms and their limits; C19-C20 (provenance, reproducibility) become decision memory and replay. C04, C08-C12 and C18 stay as written, with no new work. |
| MGChart proposal E1-E14 and design v2 F1-F8 | Continue. F1 is done and its free test passed; F2-F8 feed RQ3 and RQ4. |
| Open research items (RP-192, RP-031 second read, RP-193, listening list, cost distribution, double-send gap) | Kept open as recorded at X06. RP-192's draft passed review; its last spec items close when their records exist. |
| 152 retired RP folders, 62 kept | As ruled; no change. |

## 6. Decisions for the owner

1. Adopt the target card (section 3) as the way AI edit requests are framed, with the 90 gate unchanged.
2. Whether to allow RQ6: the owner's blind pairwise choices on about 20 pairs, used only to check the metric. This
   would change the rule that owner listening is never scored. Without it, research can say "the score rose and these
   audio measures moved", never "it sounds better".
3. Whether to run RQ4 as a CLI-only lane now or after engineering's F15-F19.

## 7. Update, 2026-12-16 evening (reported by Music)

- Music adopted the target card. Each step in Music's private-step ledger (outside the repo, in the
  MidiGenesis-tmp music-work ledger) now records every chart term value, its deltas against the parent and the
  trusted original, and the card. Steps made before about 18:30 EST hold term names only; their values can be
  recomputed from the stored source. This is the data RQ2 needs.
- RQ1 uses existing renders only: the 7 qualifiers in out-repo checkpoint 03 and their V2 parents in checkpoint 02.
  No new renders for research, and no audio in git.
- Owner rulings as relayed by Music (to be confirmed against the owner's record before research cites them): hooks
  must stay recognisable, which comes before the 90 target; semitone re-pitches of backing parts are allowed
  (decision 111); lowering velocities counts only with REAPER audibility receipts (decisions 108, 110).
- A worked case of section 2: pilot 129 reached 90.026 only by changing 63% of the lead and losing the hook, with
  velocity span as the binding term. Under the hook rule its route is closed at about 89.76. The score could be
  raised past 90 only by damaging what makes the song recognisable, so a pass is not, by itself, a better song.

## 8. What the revision lessons add (docs/lab/engineering/revise.md @ main 698bc2b1e)

revise.md holds about 70 lessons from revising the funk MIDI. It is engineering-owned; research reads it and does not
edit it. Its lessons fall into four groups, and each group has a place in this plan.

**A. Where the score is blind or misleading (these become hidden guards and target-card limits):**
- A whole gain can come from one velocity unit at the percentile edges. In *Early Postcard*, groove and hook accents
  together widened the 5th-95th range by one unit and "explained the entire gain", which "said nothing about whether
  the piano entry was easier to hear". This is section 2's problem, seen from the inside.
- Different MIDI files can share a score (*Dusty Tram*: every accent curve gave the same range).
- What the analyzer cannot see: timing and dynamics cannot change measured recurrence; a hook passed between horns
  sounds familiar while the trumpet alone rarely repeats it; automatic lead detection picked scratch guitar over the
  electric piano (*Porch Light Arithmetic*); removing one 63 ms passing note changed the chromaticism reading for a
  whole song (*Warm Shortcut*).
- Local gains can cost the hook: narrowing one leap in *Hidden Corner Store* raised the step count but cut motif
  recurrence and lost 0.51 points, while the linked phrase edit kept the call and gained 5.51 (same lesson as pilot 129).

**B. Checks before spending a comparison (these become the plan's pre-checks):**
- Compute the optimistic ceiling first, holding one measure fixed and giving the others their best values. With the
  lead's stepwise share fixed, all 193 open V2 charts are below 90; on 153, recurrence and register separation also bind.
- Recompile the unchanged chart, pin the same lead on both sides, compare unrounded values in one analyzer, check
  coverage, the ordered track names (conductor plus 27 lanes), and the order of simultaneous notes outside the edit.
- Test a call and its return together; read `primary_complete` and the attribution groups separately (a complete
  ranking can carry only a partial explanation).

**C. MGChart writing pitfalls (these become a lint list for Claude when it writes charts, RQ4):**
- Bracket simultaneous notes; put velocity marks on every line that needs them; place SWELL and BEND relative to the
  current bar; check gate lengths that carry a ghost into the next attack or tie across a bar line; use precise
  CLEAR ranges; mind section-local ticks; check the instrument range after the last key change; check drum hits sit
  exactly where editors look for them. Each is a recorded failure Claude can be told to avoid while writing, which
  is cheaper than repairing it later.

**D. Audio measurement lessons (these become the RQ1 protocol):**
- Keep peak and loudness separate (351 probes: 342 peaks above -60 dBFS, 339 measurable loudness windows).
- Repeat level-matched comparisons: *Back-Street Teacup* gained 1.44 dB on one pass and 0.22 dB on the next, so the
  reference was kept. A single pass is not a result.
- Check each key against the loaded patch (MIDI 81 effectively silent on the vocal patch; chords below 36 silent on
  lane 15), the DAW import (CC7 skipped), the first controller event of a swell, and fader trim moved into automation.
- Patch levels differ by register (about 8 dB on *Dusty Tram* at identical velocities), so match levels per window.

**Consequences for the plan:** the hidden guards in section 3 should include at least motif recurrence of the named
lead, the lead identity itself, and the velocity range as a reported (not rewarded) term. RQ3's operator map should
record, per operator, the blind spots of group A. RQ4's writing condition gives Claude group C as a checklist. RQ1
uses group D as its measurement rules and treats a non-repeating gain as no gain.

## 9. Owner decision, 2026-12-16

Owner, research session: "Use the target card". Decision 1 of section 6 is adopted: AI edit requests are framed with
the target card of section 3, with the guards of section 8. The 90 gate is unchanged. Decisions 2 (blind listening,
RQ6) and 3 (when RQ4 runs) are not taken; RQ6 stays out, and RQ4 waits for an owner word on a CLI lane. RQ1-RQ3 start
from existing data only (Music's step ledger, existing renders), read-only, with no agents while the pacing limit holds.

**Owner decision 113, as relayed by the PM (supersedes the "not taken" lines above):** (1) target card "Adopt it",
0.90 gate unchanged, engineering adds the card to the experiment request schema; (2) RQ6 "Yes, later at my pace":
about 20 blind pairs, randomized order, answer key outside the listening folder, renders from existing evidence only,
answered when convenient, used for metric validation only and never to decide or credit a title; (3) RQ4 "After
F15-F19". Reframe accepted: RC1 and Linux records kept, Step W and macOS parked.

**RQ6 pair design (draft):** about 20 pairs, each the same song as trusted parent against a scored candidate, both
already rendered in the same host and setup and loudness-matched by window. Strata: about 7 from the qualifiers
against their V2 parents; about 7 where the score rose but the gain came only from velocity range or an unnamed term;
about 6 controls (identical MIDI rendered twice, or candidate and parent with tied scores and different notes, such as
006). Order and A/B side randomized with a recorded seed; the key lives outside the listening folder and outside git;
no audio in git. Analysis: agreement between the choice and the sign of each term's delta, reported per stratum with
the control results; no title decision depends on it.
