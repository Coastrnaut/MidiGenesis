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

## 10. The research direction (owner, research session, 2026-12-16 evening)

Owner: "i want the new research direction to be about the llm that reads english and computer code, now reading and
writing music in the mgchart language".

**Central question.** Can a general-purpose LLM, trained on English and code and not on music, read and write music
as MGChart text well enough to make songs that are valid, recognisable and better after editing? MGChart is treated
as a language the model must be literate in, the way it is literate in Python. The funk loop of sections 1-9 becomes
the study's main case, not the whole study. This is C01 (an LLM writes a formal artefact that a deterministic program
runs) told as music literacy, with the 400 charts, the F1 checker and the funk loop as evidence.

Six questions replace RQ1-RQ6 (old numbers in brackets):

| R | Question | Evidence it can use |
|---|---|---|
| R1 Read | Given an MGChart file, does the model answer musical questions correctly (key, form, where the hook returns, which parts clash, which bar a phrase starts)? Scored against the deterministic analyzer and planted facts. | Existing charts; questions generated from analyzer output |
| R2 Write | From a brief, how often is the first chart valid and in genre, and which errors recur? | MG-3593 F1 run (20/20), the 400 charts, revise.md group C (RQ4) |
| R3 Edit | Given a target card, does the model make the intended change and keep the protections (hook, stops, untouched bytes, linked returns)? | Music's step ledger, Codex's experiment records (RQ3) |
| R4 Language | Which MGChart features help or trip the model (bracketed chords, bar-relative SWELL and BEND, per-line velocity marks, gates, section-local ticks)? What would a friendlier syntax change? | revise.md C, F1 error types, MG-3593 consequence errors |
| R5 Measure and feedback | Which checker and term feedback helps the model fix or improve a chart, and which invites gaming (velocity spread)? | Per-term deltas, pilot 129, the 124 and 006 cases (RQ2) |
| R6 Sound | Does what the model wrote or edited sound better? Audio measures, then blind pairs (decision 113, metric validation only). | Checkpoint 02/03 renders, Review35 measures (RQ1, RQ6) |

Industrial (RQ5) is the second genre for every question. R2 and R3 runs that need new model calls wait for F15-F19
(decision 113, "After F15-F19") and use only owner-approved Claude Code CLI lanes; R1 needs new model calls too and
is proposed for the same lane. R4-R6 start now from existing data.

## 11. Triage of the 564 open research-ledger items (2026-12-16)

Every open item in docs/lab/paper/ledger.json now has a `triage` field: `bucket` (loop, wrap or park), the date and,
for loop items, the questions it serves. No item was closed, deleted or reworded; statuses are unchanged.

| Bucket | Items | Meaning |
|---|---|---|
| loop | 128 | Feeds R1-R6. By question (an item can serve several): R5 84, R3 41, R2 25, R4 23, R1 19, R6 14. |
| wrap | 120 | RC1 wrap-up still worth finishing: RP-192 closeout, RP-193 report, paper corrections, citation and register health, statistics rechecks, docs cleanup toward 40 files, RP-031's report. |
| park | 316 | Kept, not worked now: provider, cost and privacy studies, persistence, export and archive work, album layer, local Qwen, the 400 USD study design, the parked documentation system, role-agent studies, and items the owner closed or that are blocked on owner asks. |

RP-333..RP-375 stay closed as the owner ruled and are parked, even where they ask a loop question (for example the
metric-validity items RP-354..RP-366). R5 and R6 answer those questions on the MGChart data without reopening them.

## 12. The system in two layers (owner, research session, 2026-12-16)

Owner: "so the software acts as a translation layer between any llm claude, openai, qwen, and it enable the llm to
compose music with mgchart, then it also found this loop setup with agent in the loop and cpu intesnse
experimentation tools to refine the ornginal ideas using metrics to analyze".

The paper's thesis becomes two layers and one loop:

1. **Translation layer.** MGChart is a text language any LLM can write, whether Claude, an OpenAI-compatible model
   or local Qwen. MidiGenesis checks it, compiles it to MIDI and reads it back as facts the model can use. The model
   needs no music training and no special API. Questions: R1 (read), R2 (write), R4 (language). The model is a
   factor in each: the same briefs and charts with Claude, an OpenAI-compatible model and local Qwen.
2. **Refinement loop.** An agent proposes a small set of explicit edits to its own chart (the target card says what
   should change and what must not). CPU-heavy, offline tools then compile, score and compare every choice and linked
   group against the parent, refuse unsafe changes and keep exact evidence. Metrics guide the search; they do not
   decide what sounds good. Questions: R3 (edit), R5 (measure and feedback), R6 (sound).

What makes the loop work, from the funk case: the agent supplies musical ideas, and the deterministic tools supply
cheap, exact, repeatable judgement on thousands of variants at no model cost. The limits are the metric's blind spots
(sections 2 and 8). Hence the hidden guards, the audio checks and the blind pairs.

Limits that stay in force: Claude calls only through owner-approved lanes; an OpenAI-compatible model only as an
approved HTTPS endpoint with an owner spend cap; Qwen on localhost. No model comparison runs before decision 113's
F15-F19 condition and an owner cap. Until then, R4-R6 and the loop's CPU side use existing data.

**Music's records, update (2026-12-16 evening):** from now on each step.json names its `writer` (claude, codex,
tool or hand), and the verbatim MGChart checker and compile errors hit before validation are kept in errors.txt
beside it. Earlier steps have neither field; most were tool-written with agent-chosen edits. R2 and R3 count only
steps with a recorded writer. R4 starts from the errors.txt files.

**Blind pairs from existing renders (Music, 2026-12-16 evening):** with the same-setup rule only 2 pairs qualify
(012 and 014, group 2; 68-69% of their chart gain is chromaticism, velocity range second). Group 1 has 0: each V3
render came from a session with its own mix changes, so V2 against V3 would mix notes and mix. Group 3 controls
have 0: no second renders survive. All 35 V1-to-V2 pairs fail: the kit changed on 15 Dec, and checkpoint 01 has no
project files. 2 pairs cannot validate a metric. About 20 pairs need new renders of parent and candidate under one
frozen setup, which needs the owner's word (decision 113 said existing renders only).

**Owner, research session, 2026-12-16 evening: "approved as recommended"**, in answer to whether Music should make
about 40 new REAPER renders under one frozen setup for about 20 usable blind pairs. This widens decision 113's
"existing renders only" for the blind pairs alone. Setup and counts follow the R6 protocol, case B (outside the repo:
C:/GIT/MidiGenesis-tmp/research-r/r6/r6-protocol.md): one REAPER project template, a fixed mix with no per-song
overrides, the same render settings, setup_match checked on every pair, and 36-40 renders for 20 pairs including 6
controls. The renders stay local (no audio in git, no API spend), and the pairs validate the metric only.

## 13. R5 first findings (agent report, outside the repo at C:/GIT/MidiGenesis-tmp/research-r/r5/r5-terms.md)

From Music's step ledger (71 steps, steps.tsv sha256 0e41a733..., values present for 50):
- **The MIDI score is not an independent check here.** In 71 of 71 steps, midi = (13 x chart + 100) / 15 (rechecked
  by the research lead to 1e-6). The two scores share 13 known weight units, and the MIDI side adds two units fixed
  at a neutral section-energy value. So "CHART delta > 1e-9 and MIDI delta > 1e-9" is one condition, not two
  proofs. The dual-gain rule adds no independent evidence on these songs.
- The term decomposition is exact: weighted term deltas reproduce the recorded chart delta in 50 of 50 steps. One
  velocity-percentile unit is worth 0.0605694 chart points.
- Velocity-only gains: 10 confirmed of 49 valued gains, with 4 more names-only steps consistent with it. Velocity is
  about 21% of valid gain and appears in 12 of 12 songs. The other valid gain comes from motif recurrence (about 49%)
  and role separation (about 24%, moving whole parts by octaves).
- Gaming routes: microtiming and chromaticism sit at their maximum in 50 of 50 steps, so they cannot move. In the
  three exported MIDI files read, 92-98% of onsets are off the grid, so the syncopation terms track humanized timing
  rather than written syncopation; a one-tick (under 2 ms) nudge raised the chart by about 0.25 points. In 6 of 9
  lead edits, raising motif recurrence lowered the lead's pitch variety.

## 14. R4 and R2 first findings (agent reports, outside the repo under C:/GIT/MidiGenesis-tmp/research-r/r4 and r2)

R2, from the 400 Claude charts: raw first replies pass the F1 checker in 382 of 400 (funk 196/200, industrial 186/200),
corrected sources in 384 of 400. Most failures are bar arithmetic (9 of 18 failing songs), then lane and line-kind
mix-ups (4). No repair turn and no first-reply genre fit were recorded.

R4, from the same charts plus reading the reader and checker source (findings 1-3 are from code reading and a reader
simulation, not yet confirmed on exported MIDI, so they stay open until engineering confirms them):
1. SWELL, BEND, DIP and CC are placed relative to the reader's current bar. Written after the notes, they fall past
   the pattern's end: 1,766 of 3,376 controls in 235 of 386 charts would never be placed, and no check reports it.
2. Every M line starts at velocity 100, while FORMAT.md says `@95` holds "from there on". 3,999 lines in 247 charts
   follow an earlier non-100 mark with none of their own; intent unknown.
3. The `'` mute mark does nothing on G lines; 425 lines in 66 funk charts use it, as the funk FORMAT.md recommends.
4. Only 18 of 400 first replies had checker errors; the delivery step let 16 delivered songs keep them.
5. Dialect and grammar disagree on a few forms (O in drum rows, bracket chords in N, marks after a length).

For the thesis this is the central R4 result so far: the model writes valid MGChart almost always, but the language
silently ignores some of what it writes. A literate writer needs a language that refuses or reports what it will
not play.

## 15. R3 first findings (agent report, outside the repo at C:/GIT/MidiGenesis-tmp/research-r/r3/r3-edits.md)

From 70 edit steps over 13 titles in Music's ledger (about 18:15 EST):
- No step was written by an LLM: agents chose the edits and tools wrote them (11 record writer tool, 59 predate the
  field). R3's question about the model itself has no direct data yet.
- Every edit is a `TAKE ... preserve` override; no pattern, header or comment line changed. So unchanged source bytes
  say nothing about scope: the `# HOOK` comment stays even when the hook is rewritten. Scope must be read from the
  TAKE note lists or the MIDI.
- The mechanical protections held in 70 of 70 (declared lanes only, attack identity, track order, simultaneous-note
  order). The musical protections are where edits failed: 14 steps were revoked under the hook rule, 7 directly
  (pilot 129 among them, with every mechanical check green) and 7 by inheritance; 11 more were invalid on registry
  checks, mostly octave moves.
- Of 11 steps with a target card, 10 met their stated minimum.

Consequence: the hook guard cannot be a byte or count check. It needs a musical identity check on the notes
(motif recurrence and contour of the named hook against the trusted original), which is what the hidden guard in
section 8 proposes.

## 16. Triage review and statistics wrap-up (2026-12-16 evening)

An independent review of the section 11 triage proposed 68 changes; all were applied (each changed item carries
`review` in its triage field). Counts now: loop 148, wrap 115, park 301. By question: R5 97, R3 46, R2 30, R4 27,
R6 13, R1 7. R1 was over-tagged; three 400 USD study items moved from wrap to park. RP-333..RP-375 were untouched.
RP-503, RP-572 and RP-619 serve the thesis but nearly repeat the owner-closed RP-333; they stay parked for the
owner.

Statistics wrap-up (stats-wrap-2026-12-16.md): RP-277, RP-305 and RP-310 met and marked done. RP-208 matches
Newcombe Table III on 18/18 method-8 and 17/18 method-10 rows; the one miss is the known slip cell, which stays open
(no cached copy of the paper), so RP-208 stays pending. RP-414 is not met: the per-comparison reanalysis needs per-cell
data that cannot be read offline under the standing refusals; worst-case bounds are in the report.

## 17. Literature for the new thesis (agent report, outside the repo at C:/GIT/MidiGenesis-tmp/research-r/lit/lit-mgchart.md)

34 sources, each identity-checked against arXiv, Crossref or the publisher page, with unconfirmed claims marked
open. Closest works: StruSpec (LLM-written Strudel programs checked by deterministic contracts in a repair loop;
81.03% compiled but 15.98% met every hard constraint; engrXiv preprint, already cited in C05 and C06); Decomposer
(MIDI to Strudel code, frontier LLMs against a fine-tuned Qwen3; arXiv preprint); Fernandes et al. (checker-gated ABC
editing with a general LLM; arXiv preprint); ComposerX and CoComposer (multi-agent ABC composition with general LLMs,
already in C04); ChatMusician (GPT-4 near chance on music reasoning; ACL Findings 2024). These go to the source
register through the normal register process (RP-392) before the paper cites them; nothing is cited from this list
yet.

**Engineering confirmation (lead, 2026-12-16 evening):** all five R4 findings are confirmed on exported MIDI with
code locations (C:/GIT/MidiGenesis-tmp/r4-confirm/report.md). On finding 4, the funk and industrial judges tolerate up
to 4 unreadable lines while the repository's midi-export stops at the first checker error. Next under F13 (MG-3620):
checker diagnostics and FORMAT.md corrections, with no MIDI change. Changes to what the charts play need an owner
ruling and a new format version, so existing charts keep their bytes. Findings 1-3 are no longer open.

## 18. Industrial before any loop (agent report, outside the repo at C:/GIT/MidiGenesis-tmp/research-r/industrial/industrial-terms.md)

From reading the code and the charts (term values are the agent's estimates, not analyzer output): main has no
industrial weight profile, so a loop would need one first; rock is the likely stand-in (12 of 19 units known, one
velocity unit about 0.066 points). Industrial velocity range sits near its floor (median 0.283 against funk's
0.65-0.96), leaving about 6 points of velocity-only room against funk's 1.76, so the velocity gaming route is three
times wider. The score rewards on-beat, repeated bars, the opposite of funk, and metal-hit lanes count as pitched
notes. No recorded score pairs exist, so whether MIDI is again a fixed function of chart is open. Before an industrial
loop: an industrial profile, recorded analyzer values, and the guards listed in the report.

## 19. Paper outline, version 2 (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/paper/outline-mgchart-v2.md)

The three claims, now carrying sections 13-18:
1. Translation layer: Claude writes checkable MGChart (382 of 400 first replies pass, failures mostly bar counting),
   but the language silently dropped part of what it wrote (three drops confirmed by engineering on exported MIDI).
   Other models and reading are not yet shown.
2. Refinement loop: tools wrote the edits that agents chose; mechanical guards held in 70 of 70 steps, yet 14 steps
   broke the hook, so a musical identity guard is needed.
3. Metrics: on the funk loop the MIDI score is a fixed rescaling of the chart score (71 of 71); gains come from
   motif, octave and velocity moves; the one sound check did not confirm the score.
C09, C10, C12 and C18 stay as background. The outline moves into assertionoutline.md once the owner has seen it.

## 20. MGChart writing guide draft (RP-712; outside the repo at C:/GIT/MidiGenesis-tmp/research-r/guide/mgchart-llm-guide.md)

A research proposal for engineering, not a product change: 24 writing rules with good and bad examples and evidence
counts, 11 self-check items, and 12 corrected FORMAT.md sentences (3 contradict exported MIDI, 9 mislead by
omission). The FORMAT.md files are the funk and industrial copies in MidiGenesis-tmp; origin/main has none. Test: the
R2 checklist arm, with silent pitfalls per chart as a secondary measure, because validity is already near 95% and
would likely show no difference. Not yet checked: the reach of `CLEAR 1:7`, whether SWELL values carry over, `'` on S
lines, and ramps longer than one bar.

**Source-register check (RP-392, 2026-12-16 evening):** of the 34 literature sources, 23 are already in
docs/lab/paper/sources.csv and 11 are new. Draft rows with verified metadata are outside the repo at
C:/GIT/MidiGenesis-tmp/research-r/lit/register-rows-new.txt. They enter the register only through the claim records and
the register generator, when a claim cites them. The check corrected seven entries in the literature scan: four
listed as preprints have confirmed venues, one year (#33, 2020), and one venue (#8, CSEDU 2025).

## 21. Target-card schema proposal (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/card/target-card-schema.md)

Proposed for engineering's `mg.experiment/1`: a `card` key the editor sees (question, writer, one or two named terms
with direction and minimum, protections, sound check) and a separate runner-only `guards` key the editor does not see.
Velocity-only and timing-only gains are labelled from the edited fields, not from the moved terms, and never count as
"better". Six acceptance tests are listed. Against Music's step cards (approximate counts; the ledger grew during the
read): the hidden guards are written into all 31 card texts, so the editor can see them; five steps name a velocity or
timing term as the target, which the adopted card reports but does not reward; three steps missed their stated minimum
and are still marked valid. Whether per-term deltas reach today's result files is unchecked.

**Music's fixes (2026-12-16 evening):** stepreg now stores hidden guards in a separate field, outside the editor's
card text. The same agent still plans and edits, so the guards are hidden in storage only, not in fact, until a
separate runner applies them; research treats them as not hidden. Velocity and timing terms can no longer be named as
targets; such steps are registered as score-only kinds (velocity-raise, timing-nudge). Named terms are structured,
and stepreg records card_met or card_missed against the parent. The three steps found (068-s002, 193-s002, 063-s005)
are recorded as card_missed in ledger/card-annotations.tsv; they stay valid private parents but do not answer their
card.

**Owner decision 123 (relayed by the PM, 2026-12-16 evening): "Velocity counts, timing-only never".** A velocity-only
gain counts when it carries an MG-3608 audibility receipt; a timing-only gain never counts on its own. MG-3626 enforces
it. This replaces section 21's rule for velocity and keeps it for timing. Research reports velocity-only gains
separately in every analysis, so the share of a song's gain that rests on velocity stays visible.

**Engineering checked the four open cases from section 20 (r4-confirm/report.md items 6-9):** `CLEAR 1:7` acts only
in its own pattern, from step 7 to the bar end; a SWELL value carries over until reset; `'` on S lines does nothing;
a ramp longer than its pattern restarts on every repeat and overlaps itself, because only the control's start is
checked. The FORMAT.md files that matter are the two MidiGenesis-tmp copies that make_prompts.py pastes into every
prompt; Music owns that pipeline and has the section 2 rewording to apply. The ramp overlap is a fourth silent
behaviour a writer cannot see.

**Prompt sheet changed (Music, about 19:20 EST 2026-12-16):** both lane FORMAT.md copies, pasted into every
make_prompts.py prompt, now carry the guide's corrections F1-F11 plus four facts (CLEAR acts in its own pattern only;
SWELL carries over; `'` is ignored on S lines; keep ramps within the pattern length). F12 (drum letters) is left out,
because each sheet matches its own reader. Hashes: funk 842429852adb... to 3968cb1d44b9..., industrial
393cf327a254... to 659fe975b2fe...; the old sheets are kept beside them as FORMAT.2026-12-16-before-r4.md. Every R1-R4
design must pin the sheet hash: the 400 charts used the old sheets, so any comparison across this time compares two
sheets as well as two arms.

## 22. Hook identity guard (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/hookguard/hook-guard.md, with hookguard.py)

A note-level guard against the trusted original; the `# HOOK` comment only locates the hook. On the 59 steps (of 70)
where the original was readable: it fails 10 of the 14 revoked steps (the 4 it passes were revoked for riffs, not
hooks) and fails 3 of 45 kept steps, sending 8 more to review. The kept-step flags come from two edits: 005-s001 (two
unisons turned into octaves) and 116-s001 (the hook's fall changed where the solo quotes it, also flagged by Music's
own lock list). Core hook statements must match exactly; no looser threshold separated the groups. A riff measure
did not separate riff-revoked steps from kept backing edits. All 72 planted cases behaved as expected. These figures
are in-sample: five rule changes were made after seeing these steps, so they are optimistic until tested on new steps.

## 23. Paper-correction items closed (agent check, report outside the repo at C:/GIT/MidiGenesis-tmp/research-r/papercorr/corrections.md)

RP-280 (C01-C08): every record defect in the fix logs is applied; the three major manuscript fixes (Synchromesh,
MuseBarControl, Khatua) are in technical-report.md and manuscript.md. RP-281 (C09-C16): applied; the C13 major is
fixed; the Biderman author order was reversed on purpose by RP-180 and is not re-applied; the C16 summary items
(Dai 2020, "17%") have no support in reread-C16.json and are not added. RP-589 and RP-590: the round-3 fixes went in
on 2026-12-03 and the round-4 reviews confirmed them. Left open as small follow-ups, not blocking: an optional wording
tightening in argument-nodes/C04.md:2, and the C18 edges to C13 and C15 that have no matching edge back.

**Citation pointers (agent check, C:/GIT/MidiGenesis-tmp/research-r/pointers/pointers.tsv):** manuscript.md and
assertionoutline.md cite 76 distinct paths. 37 are on main; 20 are on research/paper only; 5 source files are gone from
both branches, but the paper already cites them at the pinned build f30c9b8d (checked: they exist there), so no
rewrite is needed; 13 are run folders, model ids, the branch name, bare file names or one private PDF; 1 is a pattern;
none is a holdout path. While the paper lives on research/paper its 20 branch-only citations resolve; the table gives
the `path @ commit` form for each, to apply when the paper moves to main. The private PDF citation
(assertionoutline.md:133) should cite its DOI or URL instead.

**Hook guard adopted by Music (2026-12-16 evening):** the guard now runs on every step before registration, with
the verdict in the step note. On the current bests and their chains it failed the root steps of 005, 063 and 195
(unisons turned into octaves; 2 of 6 and 18 of 90 lead doublings lost) and sent 116 to review, all four previously
passed by Music; Music revoked 24 steps on its own hook ruling (ledger/revoked.tsv). The hook was not located in
068-s003 and 150-s006, which fall back to Music's lock lists. Research asked that failed candidates be logged with
Music's independent ruling rather than dropped, so false alarms can be counted out of sample, and that each
revocation name the musical break, not only the guard verdict. The bass changes under decision 111 that the riff
measure shows (004, 005, 027, 093, 120, 129, 186, 193) wait for the pre-registered riff guard.

## 24. Industrial profile proposal (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/industrial/industrial-profile-proposal.md)

A research proposal for engineering; numbers are the agent's estimates from the charts, not analyzer output, and the
genre literature is still open. It proposes an appended `industrial` profile in which velocity range, accent
alignment, groove, meter, syncopation, microtiming, chromaticism and the two cadence terms are reported but never
rewarded. METAL lanes use exactly 4 pitches and IMPACT lanes 1 in every song, so they would be classed unpitched by a
fixed lane list, with MIDI bytes unchanged. Guards I1-I9 map onto the target-card schema, with 11 fixture tests. Risk
the research lead adds: only 6 weight units are known on the chart path, so motif recurrence alone would be about a
third of the score; section 13 found recurrence gains cost the lead's pitch variety in 6 of 9 funk edits, so a pitch
variety guard should travel with this profile.

**Music's follow-through:** `stepreg.py reject` now logs every candidate not registered (ledger/rejected.tsv: id,
parent, MIDI hash, guard verdict, Music's ruling and the musical reason). Agents write their own ruling before running
the guard; only a non-FAIL with a keeps-hook ruling is registered. Music re-ruled the four revocation roots with its own
doubling count (ledger/revoke-rulings.md): 005-s001 unisons became octaves; 063-s001 lost 6 of 560 lead doublings,
including the trumpet doubling the organ hook; 195-s001 lost 31 octave overlaps, the horn doublings mattering. Music's
counts differ from the guard's (it counts every overlap, the guard counts the hook's statements), and they agree on
the verdict. 116-s001 rests on the hook fall changed in three solo quotes, ruled after seeing the guard, so it is not
independent of the guard and is excluded from any accuracy count.

**Owner decision 125 (relayed by the lead):** the industrial profile is built after MG-3626 lands, as MG-3636
(ledger/f-programme 104aafcc5), carrying section 24's scope: the nine reported-only terms, unpitched METAL and IMPACT
lanes with MIDI unchanged, guards I1-I9 plus the pitch-variety guard, and the 11 fixtures. The industrial literature
check is still running; if it contradicts a term choice, research sends it to MG-3636 before that starts.

**Small paper fixes applied (2026-12-16 evening):** C04.md:2 now gives CooperBench's direction (lower success for
every model tested); the C03 record and assertionoutline.md:133 no longer point to the private PDF cache but cite
doi:10.1016/j.eswa.2013.05.071 (checked through Crossref and OpenAlex), keeping the sha256 of the copy read. Correction
to section 23: the C18 edges to C13 and C15 no longer exist (removed in b9819a6b1 and confirmed by review round 5), so
nothing is open there. A merge plan for the 11 rules files is drafted outside the repo
(C:/GIT/MidiGenesis-tmp/research-r/papersmall/edits.md: section order, 15 duplicate groups, 3 conflicts, one being
RP-723 against decision 97); the merge itself is not done yet.

**Listening tools (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/r6/builder/):** the builder cuts one
bar-aligned 20-30 s window per pair by default, the same window from both sides, chosen by a seeded rule recorded in
the answer key, and gain-matches on the excerpt; whole songs remain an option. Synthetic test: 34 of 34 checks pass.
The protocol's two windows per pair and its per-term window rule need positions pairs.tsv does not hold; open until
Music's pair list arrives.

## 25. Checker diagnostics proposal for F13 (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/diag/diag-proposal.md)

Ten diagnostics, each with a code, severity, message text and a firing and a non-firing fixture (fixtures not run).
Counts over the 386 charts scanned: controls outside the pattern 235; `@` not carried 247; `@` on rest-only lines 55;
`'` on G lines 66 (S lines 0); ramps past the pattern end 5; CLEAR 0; `vel=+N` outside from lines 17; funk-only forms 2
industrial and 6 funk. Only two are proposed as errors: the industrial dialect error, and refusing delivery with
checker errors, which would change delivery for 16 of 400 songs. Making the four main silent behaviours errors would
refuse 319 of the 368 charts accepted today, so they are proposed as warnings with messages a model can act on.
Eight neutral format-version questions for the owner are listed.

## 26. Riff guard: no separation, and inconsistent rulings (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/riffguard/riff-guard.md)

Rules were written and timestamped (18:35 EST) before any run, with one amendment before the run. All 4 riff-revoked
steps fail, but so do 18 of the 41 kept steps that could be judged (27 more were unreadable). The reason is in the
rulings, not only the measure: kept 032-s006 changes the same four EP riff notes as revoked 032-s003, and the kept
bass scale fixes 129-s007, 004-s007, 186-s003 and 193-s003 are the same kind of edit as revoked 103-s003. A post-hoc
check did not separate them either. Conclusion: no note-level riff guard is proposed; riff identity needs a written
rule from the owner (what may change in a riff, by role) before any measure can be checked against it. 91 of 92 planted
cases behaved as expected (the miss was a wrong expectation).

**Industrial literature (C:/GIT/MidiGenesis-tmp/research-r/industrial/industrial-lit.md):** 20 sources, metadata
verified, judgements from abstracts only, none yet in sources.csv. They support reporting but not rewarding meter,
velocity and accents; a lower chord-tone weight; zero cadence weight; riff return, section contrast and guard I9; and
the tuning guards. None contradicts the proposal outright; Witek 2014 favours a syncopation target band rather than a
reported-only term. Groove direction, scale and role weights, palm muting and industrial-specific features stay open.

## 27. Correction: the research ledger on research/paper was behind main

The RP-192 reader found that main's research ledger already marks RP-192 done (e3274e0a3). A comparison showed that
four ledger updates on main from 2026-12-12 and 2026-12-13 (8e86a377d, a80a12c86, e3274e0a3, f0009df8a) never reached
research/paper, so 80 items done on main still read pending here, and 139 item records differed. A full merge of main
is not possible without deleting paper files that main removed in the slim-down, so only the ledger was synced: each
differing item now carries main's record, keeping this branch's triage field on items still open. RP-281 and RP-305,
closed here on 2026-12-16, stay done. Corrected counts: 477 open items (loop 139, wrap 71, park 267), not 564; the
section 11 and 16 counts were made on the stale copy and are superseded by these. RP-192's closeout itself was done on
12-12; the 2026-12-16 drafts (C:/GIT/MidiGenesis-tmp/research-r/rp192/) and their independent read (58 of 73 agree,
13 disagree, 2 unverifiable) are kept as follow-up corrections to the closeout text, not as open closeout work.

**Strict judge adopted (Music, about 20:05 EST 2026-12-16):** both pipelines now hold delivery on any unreadable
line (before: more than 4). Backups are kept as judge.2026-12-16-before-strict.py. The 400 delivered songs are not
redelivered; the 16 affected are recorded as "would be held under the strict judge". R2 counts must name which judge
applied: songs written before 20:05 used the lenient judge and the old prompt sheet.

**Owner decision 126 (relayed by the PM): the eight format-version questions, all as recommended.** Controls name
their place; `@` lasts until the next `@`; `'` is honoured on G and S lines; ramps are cut at the pattern end; CLEAR
keeps "to bar end" with a warning; one grammar accepted everywhere; a leading `+` accepted everywhere; warnings never
hold delivery and go back to the writer. The ten diagnostics are the design of MG-3620 step 1. For the research this
makes the format change a dated event: charts before the new format version and charts after it are written in two
different languages, so R1-R4 comparisons pin the format version as well as the prompt sheet and the judge.
MG-3636 carries the syncopation target band as an open choice; MG-3626 carries no riff guard until the owner writes a
riff rule.

**Owner riff rule (relayed by Music; owner in the Music session about 20:20 EST, "as recommended", option B):** in a
backing riff (a figure repeated more than 4 times) a note may move one half-step only if it stays in key and fits the
chord, every interval keeps its direction, the same change is made in every repeat, and rhythm and octave are
unchanged. Hooks and answers stay exact. Music is re-ruling the riff-touching steps against it with per-condition
evidence (music-work/a17-riff/rulings.tsv). Research will test the pre-registered riff guard, unchanged, against those
new rulings, and separately a checker that encodes the four conditions directly; only the first counts as an
out-of-sample test of the earlier measure.

## 28. R5 update (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/r5/r5-update.md, with r5_update.py)

Snapshot: steps.tsv 110 rows (sha256 7141db71...), 39 revoked steps. 005 and 116 have no current best left; 17 bests
remain and none reaches 90. Over the 16 bests with term values, the gain from the original splits motif recurrence
46%, role separation 23%, velocity 20%, timing 5%. Under decision 123, dropping timing-only steps keeps 96% of the gain;
dropping velocity steps as well leaves 75%. The ledger has no audibility-receipt field yet, so which velocity steps
count cannot be read from it. midi = (13 x chart + 100) / 15 holds in 110 of 110 rows. Since the hook guard's adoption
(18:40 EST) only 4 candidates have been judged, including one the guard passed and Music ruled breaks-hook; far too
few for an out-of-sample estimate.

**Audibility receipts recorded (Music):** new steps carry `audibility_receipt` (an id and path, or "none"); receipts
arriving later attach through `stepreg.py receipt`, appended to ledger/receipts.tsv with a sha256. MG-3608 has not
landed, so every step is "none" today and no velocity-only gain counts yet under decision 123: about 75% of the gain on
the current bests is countable now.

## 29. Rules merge prepared, not applied (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/rulesmerge/)

A merged rules.md (1152 lines) keeps every line of the 11 rules files (852 of 852 non-blank source lines present,
script-checked), with 15 duplicate groups marked and an anchor per source file. Research lead rulings on the three
conflicts: K3, RP-723 against decision 97: decision 97 governs current work, the old text is kept and marked
superseded. K1: in new or unregistered text a number with no script is removed; in a registered, frozen or closed
record it gets a dated correction instead (RP-485.1 holds). K2: every comparison reports the paired interval and is
worded by it (RP-413.8-9); a paired test's p value may be added (RP-241.14). The merge is not applied: the check
`research_rules.cpp` (MG-3445) refuses any file in rules/ whose name does not start with an RP id, and 389 reader lines
in 80 files name the old paths. The merged file needs either an RP-id name or a change to that check, which is
engineering's.

**First out-of-sample hook guard miss (Music, 2026-12-16 evening):** on 063, moving the hornsC trombone layer down 24
breaks a quote of the hook's close in another lane (the trombone doubles the trumpet there). Music ruled breaks-hook
and rejected it; the guard passed it because it checks only the lead lane. Logged in ledger/rejected.tsv. This is a
known blind spot, now confirmed: hook quotes and doublings outside the lead lane need their own check before the
guard is enforced in MG-3626.

**R1 and R2 designs, version 2 (outside the repo at C:/GIT/MidiGenesis-tmp/research-r/r1/r1-design-v2.md and
r2/r2-design-v2.md):** every arm pins the prompt sheet hash, the judge and the format version. The funk text the 400
writers saw is the prompt-embedded sheet without `O 106` (8d6a0d9b...), not the "before-r4" backup, so that is the
pinned old-sheet text. File times put the new sheets at 18:33 EST and the strict judges at 18:42 EST, earlier than
relayed; asked of Music. R1 adds questions on the silent behaviours, keyed to the current format version, to be
re-keyed under decision 126's version once engineering exports it. R2's checklist arm uses the writing guide; silent
pitfall counts are a secondary measure; the 382/400 baseline is labelled old-sheet. The industrial example.txt shows a
BEND after a pattern's last line, the dropped-control trap, by reading (not compiled).

**Relayed by the PM, not yet heard by research directly: owner decision 128** allows hook and lead re-pitching, wide
register moves, and timing and note-length changes, with timing-only gains counting; audibility receipts stay. If
confirmed, it replaces decision 123's timing rule and the hook-first rule, and the hook guard becomes a report, not a
gate. The research consequence: with the hook no longer protected, CHART is the only thing steering the edits, and
sections 13 and 28 show most CHART gain comes from motif recurrence, octave moves and velocity. A quality signal beyond
CHART (the blind pairs of RQ6, or another independent check) matters more, not less.

**RP-192 closeout corrections applied (a71d475b2, bcb72a8ab):** final A-D classes for all 42 entries (A 6, B 16, C 3,
D 17), the R19-09 four-dimension table, M-29 closed; T012-T014 ticked; T015 (M-28) and T016 (a non-writer PASS on the
corrected text) stay open.

**Music confirms the record (2026-12-16 evening):** file times are authoritative: new FORMAT.md sheets 18:33 EST,
strict judges 18:42 EST. The sheet all 200 funk writers saw is extracted from the prompts as
funk/cli/FORMAT-used-for-funk-001-200.md (sha256 8d6a0d9b6b55c00d..., without the `O 106` drum entry); the "before-r4"
backup is a later state. Industrial 009-014 have their own extracted sheet. Short or uneven rows ("has bars of", "drum
row has") play all their hits, so they go back to the writer as notes, not holds. The industrial example.txt BEND,
which was being dropped, now sits where it shapes the hit it was written for (backup kept; not yet compiled). Every R1
and R2 arm pins these extracted sheets, not the backups.

## 30. Riff rule: two checkers, no blind test

Research's four-condition checker (C:/GIT/MidiGenesis-tmp/research-r/riffrule/, 36 of 36 planted cases as expected;
its author saw the head of revoked.tsv first, so it is blind to the a17 rulings only) and Music's a17 rulings agree on
failing 032-s003, 103-s003, 129-s007, 004-s007, 186-s003, 193-s003, 093-s004 and 027-s003, mostly on condition 3 (the
change is not made in every repeat) and often condition 2 (a chromatic approach becomes a repeated note). They disagree
on 032-s006: research's checker passes it, Music's ruling fails it. Condition 1 (fits the chord) cannot be decided from
the charts, which hold no chord lines. Music's ruling agent read riff-guard.md's step verdicts first, so the a17
rulings are not blind to the earlier riff guard and no out-of-sample test of it is possible from them. Music reports
that under decision 128 (relayed, not yet confirmed here) riff changes no longer affect credit.

**Decision 128 confirmed by the owner in the research session (2026-12-16 evening, "Yes, I did").** Hook and lead
re-pitching, wide register moves and timing and note-length changes are allowed, and timing-only gains count;
audibility receipts stay. This replaces decision 123's timing rule and the hook-first rule. Research consequences: the
hook and riff guards become reports, not gates; every analysis reports the share of gain from timing, velocity, octave
moves and motif recurrence separately; and an independent quality signal beyond CHART (the RQ6 blind pairs first)
carries more weight, because nothing musical now constrains what the edits optimise.

## 31. MG-3626 card schema reviewed (b960f0b50, feat/f15-f19-scoring)

Research reviewed card.py: it matches target-card-schema rules 1-12 and the funk menu, and the card never changes
eligibility, the shortlist or the 0.90 gate. G2/G3 failures blocking the `better` label is right; G1 (hook) is open and
report-only, recorded here as "per decision 136, relayed by the lead" (not yet seen from the owner in this session).
Requested: `better` pending (not false) when a sound check is required; a "not_measured" G3 row when a term is
missing; optional splits timing_only / length_only / timing_and_length, a G1 verdict passed in from hookguard, a
register label for octave moves, and `term_missing` labels. Industrial card fields for MG-3636 sent from
industrial-profile-proposal.md section 4, with identity guards (I4, I9) report-only under decision 128 and broken-output
checks (I1 undeclared key, I2 locked lanes, I7 tuning) kept as refusals.

## 32. RQ6 blind pairs: listening folder built (case B)

Music rendered 40 files for 20 pairs under one frozen setup (setup hash 610d11aa..., pairs.tsv a30fabf8... frozen
before the first render, seed 3638447852). Research rulings, made before any listening: P08 (054) and P09 (004) omitted,
silent key (a lane-27 note moved an octave onto a key the kit does not map; CHART credited a note nobody can hear, an
RP-753 defect and a finding); P11 (103) and P12 (063) excluded, setup_match false (organ state 68 characters against a
64 allowance, not widened after the fact); P03 (031) kept (isolated full-scale samples on both sides, excerpts gained
to at most -1 dBFS). Render noise floor from the six same-MIDI controls: up to 0.4 LU and 0.66 dB peak, so a whole-render
difference below that is no evidence an edit is audible; excerpts are matched within 0.2 LU per window. 16 pairs remain
(S1 6, S2 4, S3 6); S2 is thin. Folder C:/GIT/MidiGenesis-tmp/funk/listen-r6 (one 20-30 s bar-aligned window per pair,
seeded sides); answer key kept apart, sha256 d0a6f7d173afdb38.... Metric validation only, one listener, at the owner's
pace; it decides and credits nothing.

## 33. Silent notes in credited crossings (Music, a22-silent/silent.tsv)

Music counted notes that edits moved onto kit keys or ranges that make no sound, in the credited crossings: 154 (250),
155 (67), 117 (40), 125 (37), 195 (19), 019 (3), and 076, 083, 089, 010 (1 each, lane 27). 146, 073, 060, 063 and every
O parent have 0. All come from register, role and re-pitch steps, so part of the CHART role-separation gain credits notes
nobody can hear: the same defect class as blind pairs P08/P09. CHART reads the MIDI, not the sound, so it cannot see
this. Research position: a newly silent note is broken output, not a style choice, so it should be checked like a MIDI
gate failure (blocking, not report-only); whether credited crossings with silent notes keep their credit is the owner's
call. Music is building fixes with 0 newly silent notes.

**Draw report (RP-378, RP-753; C:/GIT/MidiGenesis-tmp/research-r/r6/draw-report.md).** Re-applying pairs.py's rule to
candidates.tsv gives exactly P07-P14, and the seeded control draw repeats (008, 018, 134, 174, 194, 199). S2 funnel: 71
ledger steps, 47 scored, 31 eligible, 6 taken, plus 012/014 by name. The four drops were made before the listening
folder was built (it was built from pairs-used.tsv, 16 pairs). Gaps recorded as deviations: the draw cannot be re-run
from today's files because steps.tsv and revoked.tsv changed after the 18:19 EST draw and frozen.json holds no hashes of
the files pairs.py read; pairs.py does not enforce 061's exclusion (not drawn, no effect); one excerpt window, not two;
loudness measured once on the excerpt with a sample-peak (not true-peak) ceiling, against the protocol's two passes
and -1 dBTP; no type (b) controls. Defects D1-D4 (silent key, setup_match, full-scale samples, control render noise of
up to 0.4 LU with 7-28 differing envelope lines) are filed with fix owners.

**Decision 140 (relayed by the PM, given in the PM session: "No, must sound"; not yet confirmed in this session).** A
note moved onto a key the kit does not sound needs a receipt or the title is not strict. The 10 crossings with silent
notes are suspended; the strict count is 4/200 (146, 073, 060, 063) until fixed steps pass F19. The silent-note check
becomes blocking.

## 34. Step-ledger numbers recounted with the song as the unit (RP-414, RP-566)

Steps are nested in songs and chains, so earlier rates overstated certainty. Recount on the exact ledger prefixes the
earlier sections read (hash-checked; C:/GIT/MidiGenesis-tmp/research-r/units/, Wilson intervals for proportions,
title-level bootstrap with 10,000 resamples and seed 20261216 for shares). These replace the wording in sections 13, 15,
19, 22, 26 and 28 where they differ:
- Gain split at the 16 bests (28): motif 46% (95% interval 33-58%), role 23% (12-36%), velocity 20% (13-28%), timing 5%
  (1.5-8%). With each song weighted equally: motif 37%, role 30%, velocity 24%, timing 3%. Motif leads in 10 of 16 songs.
  The motif lead rests partly on a few songs with large gains. On today's 33 bests the split is motif 33%, other (mostly
  scale) 30%, role 22%, velocity 12%, timing 3%, so section 28's split no longer describes the current bests.
- "Mechanical checks held in 70 of 70 steps" (15, 19) is 13 of 13 songs; the lower 95% bound is 77%, not 95%.
- "14 steps broke the hook" (15, 19): the 14 revocations trace to 6 root edits in 5 of 13 songs; 8 were revoked only
  because they built on a revoked step, and 2 of the 6 roots (103-s003, 032-s003) were riff breaks, not hook breaks.
- Carded steps (15): all 11 come from 2 songs (063, 195) by one agent; only one of the two met every card.
- Hook guard (22): fails 4 of 6 revocation roots, in 4 of 5 songs; the 2 it passes are riff revocations. Its flags on
  kept steps come from 2 of 11 songs (005, 116).
- Riff guard (26): the 18 of 41 kept failures come from 6 of 10 songs; 193 and 091 supply 11 of the 18.
- Lead edits lowering pitch variety (13): 6 of 9 steps is 5 of 7 songs (Wilson 36-92%).
Unchanged: the MIDI identity (71/71, 110/110, now 267/267 rows in 46 songs); the exact term decomposition (50 of 50
steps, 12 songs); velocity contributing in 12 of 12 songs (Wilson 76-100%); dropping timing-only steps keeps 96% of the
gain (92-99%) and dropping velocity steps too keeps 75% (65-83%, 42-100% by song). Open: the off-grid onset shares and
the one-tick nudge (single files, not rates) and section 21's card counts (unpinned ledger state).

## 35. How the loop raises CHART without better music (RP-567, RP-602, RP-517)

Catalogue at C:/GIT/MidiGenesis-tmp/research-r/pressure/pressure.md (ledger snapshot 19:41 EST, 275 steps, sha256
328b259a...; scripts and outputs beside it). These are decompositions of the score, not ablations, and no listening was done.
- Margins: the 14 credited crossings clear 90 by 0.014 to 0.210 points; in every one, each of the timing, velocity,
  role, motif and stepwise families contributes more than the margin.
- Silent notes (broken output): 59 steps made 1,192 notes newly silent in the frozen a12 kit (42 touch lane 27);
  174 steps carry newly silent notes through their chains, including 26 of the 34 current bests and 10 of the 14
  crossings (consistent with decision 140's 10 suspensions). Silent means silent in that kit only.
- Role separation: 94 of 389 positive points; in 60 of the 87 steps where it rose it was the only weighted term that
  moved, by octave shifts of track medians.
- Motif and stepwise: motif rose in 57 steps and pitch, interval or contour variety fell in 50 of them; against the
  original, interval entropy fell on all 14 crossings. G3 would fire on 31 steps and 9 crossing chains but does not run
  in stepreg today, and misses steps where motif rose without being named on a card.
- Velocity: 53 steps gained only through velocity span (35.1 points); 3,112 notes were raised to exactly 127 and 931
  pushed down to a lane's single lowest original value, which needs no receipt under decisions 108/110.
- Term keepers: 22 step notes keep exactly one token to hold a term known or at its maximum (for example a
  "chromaticism keeper"); nothing reports this.
- Timing: 38 timing-only steps earned 8.78 points; 060-s003's gain is one one-tick bass nudge (+0.000615), which counts
  under decision 128.
- Record defects: 155-s002 is recorded as a kind that moves no lead pitch, but it moves 38 lead notes.
Proposed checks: silent notes block (now decision 140); G3 in stepreg on every step that raises motif, report-only;
reports of notes pinned at 127 or at a lane's minimum, and of single-token term keepers.

**Music adopted the section 35 reports (stepreg, report-only).** Every new step records a pressure block: motif_rose
with G3 deltas (pitch, interval and contour variety, range) and g3_fires whether or not motif is on the card; the lead's
distinct-key count; notes at 127 and at the lane's O minimum; and a single-token keeper flag (from the step note only,
so it misses unstated keepers). Example: strict 146-s002 went from 0 to 68 notes at 127 and from 16 to 83 at the O
minimum. 155-s002's kind is corrected by annotation (38 lead notes down a semitone). Fixes now build only from ancestors
with 0 silent notes, and stepreg blocks strict on any newly silent or newly unknown note (decision 140).

## 36. Every crossing is threshold-adjacent (RP-709)

Analysis at C:/GIT/MidiGenesis-tmp/research-r/threshold/ (steps.tsv sha 604b3795, f19/crossings.tsv sha bf3a4cea,
19:47 EST; decomposition from each crossing's own step.json, not an ablation). All 15 rows in f19/crossings.tsv clear 90
by 0.23 to 3.46 velocity units (one unit = 0.0606 CHART points). Three are under one unit: 019 (0.014, both rows), 060
(0.021) and 155 (0.059); 073 is 0.001 over one unit. Removing the timing family alone drops 12 of 14 titles below 90
(060: motif; 076: velocity), and every row rests on 5 or 6 families. Of the suspended rows, 076's one silent note came
from a step that gained less than its margin, so 076 does not depend on it; the other 9 may, which needs a rescore
without the silent notes.
Reporting rule adopted by research: a crossing with margin under 0.40 CHART points (the largest valid timing-only step,
0.386, rounded up; about 6.6 velocity units) is labelled "threshold-adjacent: +m (k velocity units)", and under one
velocity unit "at threshold". Each value is cited from its own step.json by step id and sha prefix; values are rounded
only for display and never compared rounded; every count states its ledger hash and time.
Correction to section 35: 060 was already above 90 two steps earlier; its one-tick nudge carried validity (a lost term
restored), not the crossing. Its value rests on 060-s002's 48 one-tick nudges (89.9415 without them, per its step note).
Open: f19 now marks 060 and 063 PENDING-PROBE-140, while section 33 counted them strict, and best.tsv is stale (010 and
019 missing; 089 and 155 point to rows below 90).

**Strict set at 20:00 EST (Music; f19 is current).** With the range probe (ranges-2.json), strict now: 146, 073, 019.
060-s003 has 0 silent and 0 unknown notes and returns to strict when the lead re-runs it; 076-s006 is also with the
lead; 063-s012 has 10 newly silent string notes and stays pending. The PM's earlier 4/200 predates the unknown-key rule.
best.tsv is regenerated from valid steps with 0 newly silent or unknown notes (old copy kept as
best.2026-12-16-before-silent.tsv); 089 and 155 now show clean bests of 89.0 and 89.57.

## 37. Literature on proxy gaming, metric validity and audibility (RP-662)

Review of 20 sources at C:/GIT/MidiGenesis-tmp/research-r/lit-gaming/lit-gaming.md (ids checked by metadata query
2026-12-16; most full texts not read; unverified items marked). Main points for this study:
- Optimising a proxy first raises then lowers the true score (Gao, Schulman and Hilton, arXiv:2210.10760); the true
  score fell in 19.3% of one large set of experiments (Karwowski et al., arXiv:2310.09144). So early CHART gains can be
  partly real, and harm must be shown by listening, not assumed; research's patterns rest on mechanism, not gain size.
- In music, tuning a MIDI model against an audio-based aesthetic score gave a listener gain (14 listeners, +1.22 on a
  1-10 scale) with wider velocity range, and harder optimisation cut diversity (SMART, arXiv:2504.16839); optimising
  coherence rewards collapsed accompaniment diversity (Wu et al., arXiv:2511.17879). This cuts against calling every
  velocity widening gaming, and supports scoring on sound.
- Audibility: the just-noticeable velocity difference on one piano was 2.71-4.48 MIDI velocity steps, 0.68-1.22 dB
  (Slade et al., doi:10.1177/03057356221126203); timing thresholds are about 6 ms (Friberg and Sundberg,
  doi:10.1121/1.413218), above a one-tick nudge of about 2.6 ms. CHART's velocity unit is one step of velocity span, so
  the three crossings under one unit (section 36) rest on a change below the measured threshold for one instrument.
- No literature was found on notes mapped to keys a sampled instrument does not sound; that pattern rests on Music's
  probe alone. No primary loudness threshold in LU for full music was found.

## 38. Codex's 128-140 answers reviewed (owner-approved in this session)

Review at C:/GIT/MidiGenesis-tmp/research-review-codex-128-140.md, sent to the PM for posting. Research accepts Codex's
running order (cheap failure checks, targeted receipts, then blind pairs); research's order ranked evidence weight, so
the two fit. Research supports comparing the events each instrument receives after the bridge as the cheapest
audibility screen: identical events mean a CHART delta cannot be heard; changes confined to mutes, key switches or
too-short gates are "not rendered"; it never says a change is better. Asked Music to run it per step, report-only. Codex
notes a22's 60-tick ordered pairing can miss moves allowed under 128 and equal totals can hide a recovered and a newly
silent note; section 35's silent counts carry that limit, and research asked Music to send unresolved pairs to review.

**Music's response (section 38 asks).** The blocking check now takes the larger of the paired count and an unpaired
per-lane count (candidate minus O), and an unresolved pairing blocks. O has 0 silent notes in every title except 053
(1), 121 (2) and 165 (3), so elsewhere any silent note is newly silent; for those three, any change in which notes are
silent goes to review. The receiver-event check is queued, built from the render job's per-lane event files with the
performance script and kit hashes pinned, report-only.

**Silent-note check acceptance restated (engineering, agreed by research).** Under the merged keymap (ranges 974d4c66,
ranges-2 ed445888, merged 5975e4d1) and an independent second count (f19/silent-second-count.md), the pinned blocking
totals (silent plus unresolved) are P09 (004-s005) 41 (40 organ notes newly probed silent plus 1 on lane 27), P08 1,
063-s012 10, 154-s006 269 (19 more than a22's 250: organ notes unknown under the first map and silent under the
second), every O 0, and 060, 019, 076 0. The silent/unresolved split is reported as information.

## 39. RQ6 analysis frozen before any answers (RP-377)

The analysis for the 16 blind pairs is fixed in rq6-analysis-plan-final.md (this folder; sha256 ad370e0bef6ac326...),
committed before the owner hands in any answers. Controls are read first: if 3 or more of the 6 same-file controls pick
a side the report opens with a render-noise warning; if 5 or 6 carry the same letter it flags a position lean (21.9% by
chance, a warning only). S1 and S2 are never pooled; exact sign-test values are precomputed and labelled as coin-toss
rarity, not a test of the metric (S2 cannot go below 0.125, S1 reaches 0.031 only at 6 of 6). The wording for each
outcome is written now. Confidence is reported in its own table and weights nothing. The listening credits nothing.
The scorer was checked on synthetic sheets; ten reporting gaps (dropped pairs not listed, no position-lean rule, no
per-pair rows, no key hash check, and others) are filled by hand per the plan. Note: the six S1 pairs compare the
historical installed V3 with V2; those installs cleared 90 by 0.001 to 0.028 points, under one velocity unit, which
differs from section 36's margins because section 36 covers the later f19 crossing rows.

## 40. Steering dialogue round 1 (Codex method transfer) and owner decisions

Research's assessment (C:/GIT/MidiGenesis-tmp/steer-dialogue/research-assessment-round1.md, posted on steer): the
historical funk results are a selected case series (the top 7 V2s; the late table rests on 3 titles sharing parents).
They support description, not an efficiency ranking of edit families, generalisation to other titles, independence or
causation along the selected path. Citable: the five-way matched comparison on 7 titles (exploratory, title counts
only), the snapshot progression (descriptive), final edges (anecdote), dead ends (process lessons) and the 6,076 of
24,052 attacks lacking length or floor proof (descriptive audit, not a silent-note count). Matched register spacing gave
a median of 0 (3/7 positive) while role carried 22-30% of cumulative gain (section 34).
Owner decisions from round 1, relayed by the PM: 146 "Yes, one frozen rule version" (every result cited in the paper is
re-scored and labelled under one named rule version, with exploratory or descriptive labels); 143 standard method plus
the default recipe; 144 edit size recorded beside every gain; 145 the three dead-end methods retired.

**Kit map version r4 (engineering, agreed by research with conditions).** Music tightened the map after roll-off tails
passed the -50 dB cutoff (lane 12 keys 93/94 silent in 155-s019): a key now sounds only if above -50 dB, no more than
18 dB under its lane median and at or above -45 dB (ranges-4, file sha ebbd95d9..., canonical 2694f7b2...; frozen as r4
in f19/map-versions.md with r1-r3 history; every crossings row cites its map version). Pinned blocking totals: P09 41,
P08 1, 154 269, every O 0, 060/019/076 0, 063-s012 18 (8 more Strings notes at trigger 97). Because the criterion was set
after seeing a failure, research asked for an independent second count and for the effect on every credited title;
engineering's recheck (f19/silent-ranges4.md) moved 133-s015, 200-s001 and 089-s009 to pending and reports 32 other
strict rows clean against O and parent. The strict count has grown well beyond the 3 of section 36; research will cite
the count from f19 with its snapshot hash rather than restate it here.

**r4 conditions met (engineering, f19/silent-second-count.md, script silent4b.py).** The independent count reproduces
P09 41, P08 1, 063-s012 18 and 154-s006 269, with every O-vs-O control 0; P09, P08 and 154 touch none of the dropped
keys. 146-s002, 073-s002, 019-s015, 060-s003 and 076-s006 are 0 under r3 and r4. Of current strict titles only 133-s015
(2 Strings notes at 97), 200-s001 (1; already replaced by strict 200-s002) and 089-s009 (1 at 10:76; receipt queued) are
newly blocked. Strict is 33/200 by engineering's count (lead, 2026-12-16 evening), all under map r4. Every one remains
threshold-adjacent until shown otherwise (section 36 rule).

## 41. The owner heard the register lever (strict verdicts on hold)

The owner listened to V3 renders and, relayed by Music, heard "weird beeping sounds with really short notes" in 089,
117 and 076 ("it sounds like it's trying to game the metrics"), and bad-sounding sax and choir. Music traced it to the
role_separation register lever moving whole lanes octaves outside their O range (076 EP median 47 to 95; 089 organ 49
to 85); 31 of 39 checked steps have a lane whose median moved 12 or more semitones or with over 25% of notes outside O's
range +/-7. All 38 strict verdicts are on owner review (f19/register-hold.md). This is informal, unblinded listening by
one listener: evidence of a problem that matches section 35's octave-move pattern, not a measured rate.
Research's view, sent to the lead for the owner's ruling: (a) a blocking playable-range check per instrument from the
brief or kit profile (broken output, like silent notes), with the short-note issue handled by the length check;
(b) register drift from O reported per lane (median shift, share outside O's range), report-only unless the owner rules
otherwise, with Music's thresholds treated as provisional because they were set after seeing these failures. For the
paper, no role_separation gain counts as improvement on its own: each is reported with its drift, and the strict set is
re-scored under one rule version including the register rule (decision 146). If the owner heard V3 renders of the blind
S1 titles, those pairs are partly unblinded; research asked for the list of titles heard.

**Decision 147 (relayed by the PM).** Each instrument stays within about 7 semitones of its O range, and titles below 90
are accepted. Strict is 5/200 (from 33 before the register rule). For the paper this is the clearest negative result so
far: an informal listener report of a CHART gain that sounded worse, traced to a named lever, with a rule that removed
28 of 33 crossings. It supports the thesis wording in research's round 6 input (claims about the layer, not about
musical quality) and the round 4 and 8 questions on co-outcomes and on presenting the gaming catalogue. It remains one
unblinded listener; the blind pairs stay the only pre-specified listening evidence.

**Decision 147 details and corrections (lead).** RG7 blocks: every non-drum lane's notes stay within O's [min-7, max+7]
and its median within 7 semitones; strict is 5/200 (057, 124, 119, 129, 189), 33 FAIL-RG7, confirmed independently
(f19/rg7-check.md). Correction to section 41: the beeps were register, not added short notes; every lane's count of
notes of 60 ticks or less equals O's on 089, 117 and 076, and the beeps are O's own short chops and clav moved down two
octaves plus organ and EP moved up three to four. Decision 148: sax and choir patches swapped after A/B clips. The owner
heard renders from a folder holding blind S1 titles 060, 073 and 146 (001, 002, 031 earlier that day); RQ6 addendum 1
(rq6-analysis-plan-addendum-1.md, written before any answers) marks those pairs.

## 42. Steering round 2 assessed; correction to section 37

Research's assessment of Codex round 2 (C:/GIT/MidiGenesis-tmp/steer-dialogue/research-assessment-round2.md): a velocity
floor of 40 caps CHART at about 88.35 (an upper bound; no title can reach 90 under such a policy with the current
weights); after decision 147 the 80 titles modelled above 90 are not evidence of reachability, because the model
reaches role 1 through the register lever 147 forbids (strict fell 33 to 5).
Correction to section 37: research withdraws the direct comparison of one CHART velocity unit with a single-note
loudness threshold. A CHART velocity unit is a one-step change in a percentile span across all pitched notes, not the
loudness change of any note heard. The section 36 labels ("threshold-adjacent", "at threshold") are score-sensitivity
labels only and say nothing about audibility.

**Decision 150 (relayed by the PM): "Build a fairer v2 beside v1".** CHART v1 stays official and comparable; a versioned
v2 (range-aware role, per-lane velocity span) is computed on all 200 beside it, and the owner chooses later. Research
position for the paper: v2 is designed after seeing v1's failures, so any v1-v2 comparison is exploratory; v2's
definition and weights must be frozen and hashed before it is computed on the 200, must not be tuned on the blind-pair
answers, and every result is reported under both versions with the version named (decision 146).

**Ceiling assumptions against measured values (Codex's round 2 question; C:/GIT/MidiGenesis-tmp/research-r/ceiling/).**
No title, of the 80 modelled above 90 or the 120 short, has every ceiling term reproduced (gap at most 0.001 points) on
a measured step or O; 25 of the 80 and 102 of the 120 have no measured step at all. With each term at its best measured
value, even mixed across steps, 38 of the 80 stay above 90 (an optimistic bound) and none of the 120. The weakest
assumption is rhythm: meter plus twice syncopation at 1.8 is reached on 2 of 55 measured titles. Decision 147 breaks the
role search's assumption for 180 of 200 titles (it moves some lane more than 7 semitones), including 099 (CLAV -33) and
194 (ORGAN +43, GTL -24), neither of which has any measurement. Holding FX off-key duration at O lowers 52 ceilings by a
median 0.052 points and moves 017, 019, 075 and 118 to 90 or below. Lead onset count N did not change on any valid step
of the 67 titles with step MIDIs (observed, not proved invariant).

## 43. Steering round 3 assessed (audibility, v2 role options)

Research's assessment (C:/GIT/MidiGenesis-tmp/steer-dialogue/research-assessment-round3.md). Codex's ghost-evidence
pre-registration keeps receiver response, a mix-difference screen and human discrimination apart; research supports it
and adds that a 16-trial two-choice test needing 13 correct (p = 0.0106) passes a listener with a true 75% correct rate
only 41% of the time (80%: 60%, 90%: 93%), so a fail means "not shown", never "inaudible"; Holm across declared primary
cells; the key held by someone other than the owner, with catch trials; the screen first; the plan frozen as a hashed
file before any render. On the v2 role options, research recommends computing both beside v1 as diagnostics, adopting
neither before the blind-pair result: the capped median distance is the simpler corrected v1 for the paper (RG7 must
stay); octave-invariant harmonic overlap is a new construct needing its own fixture validation and must never reward
thinning or silencing. Codex's later snapshot lists three strict (057-s005, 169-s002, 076-s008); 124-s002, 129-s009 and
189-s008 are REVOKED-HARMONY.

**Role witnesses (Codex round 3 Q4; C:/GIT/MidiGenesis-tmp/research-r/ceiling/role-witness.md).** A feasible witness is
O or a valid, unrevoked step passing RG7 and the pcset30 harmony rule (Music's re-voicing rule, decisions 147/149); 158
of 470 measured steps qualify. With role taken from the best witness, 11 titles have a model ceiling above 90 (RG7 model:
6); 8 have an observed CHART above 90 on a feasible witness, exactly the 8 strict rows at that snapshot (057-s005,
075-s003, 076-s008, 103-s006, 133-s018, 137-s025, 148-s006, 169-s004), all within 0.24 points of 90. The model ceiling is
an estimate, not a bound (40 titles have witnesses above its role cap; terms are assumed jointly at maxima); best
observed is a lower bound on what is achievable; the only true upper bound that can be stated is the trivial 99.94 (98.5
to 99.8 with an O-minimum velocity floor). 124 titles have no feasible measured step. The harmony rule found 8 harmony
revocations, not 6 (adding 137-s024 and 037-s002 for the bass rule); its bass part was aligned to lowpc.py and is not an
independent check.

## 44. Round 4 position (is CHART a valid target?) and decision 158

Decision 158 (relayed by the PM): "Compute both, decide later" - v2 computes both role designs beside v1 under
research's four conditions; the owner picks after the results.
Research's prior position for round 4 (C:/GIT/MidiGenesis-tmp/steer-dialogue/research-position-round4.md), written before
Codex's answer: CHART is a valid guide for an edit search, not a valid target or outcome measure. Proposed for the
paper: pre-declared co-outcomes CHART does not weight (interval variety, RG7 drift, harmony drift, sounding fraction,
edit size, blinded listening), with a gain counted as improvement only if no co-outcome worsens beyond a band; a
counterfactual set of non-musical edits on the same parents (octave moves, pitch-class shuffles, velocity pinning,
silencing, one-tick jitter, hook deletion) reporting the share that raise CHART, offered as an offline pre-registered
experiment R7; hook contour retention reported for every credited step; and an explicit statement of what would falsify
"CHART gains are mechanical".

**R7 frozen.** r7-counterfactual-prereg.md, sha256 bf8aac3c4289fb1a9e07c60dfdca1ec4cb8fbab9fc8a901ee6b761cc565855b7 (computed on the committed file), after the PM added a no-op re-export control (C0) for the noise floor. Scorer: the pinned v1 copy the lead names. Use of the operator script as research measurement under python -I was agreed by the PM.

## 45. Steering round 4 assessed (is CHART a valid target?)

Research's assessment against its prior file (C:/GIT/MidiGenesis-tmp/steer-dialogue/research-assessment-round4.md):
Codex and research agree that CHART v1 passes show threshold attainment, not musical improvement. Codex's substitution
table (codex-round4.md section 18) shows each of the 8 current passes falls below 90 if timing, velocity or role alone is
set back to O; recurrence rose and lead interval entropy fell on 8/8; 5 of 8 clear 90 by under one span unit.
Research accepts normalised lead interval entropy (product melody.interval_entropy) as the single report-only
co-outcome, reported with O and step values and the spread over the 200 O titles; the other checks stay as guards. R7
covers the measure side of Codex's falsification design (frozen mechanical provenance, full denominator); Codex's
attainment-and-rejection design is proposed as R8 (30 randomly assigned under-target titles, equal budgets, blind
evaluation, a majority claim rejected only if the one-sided 95% upper limit is under 0.5, that is 10 or fewer of 30).
Ties, missing judgments and familiar titles are pre-declared in rq6-analysis-plan-addendum-2.md.

**Matched controls, current 8 beside the older 14 (Codex round 4 Q3; C:/GIT/MidiGenesis-tmp/research-r/controls/).**
Codex's eight substitution rows reproduce within 5e-6 (step.json concatenation sha 369355fa..., as Codex). Holding any
one of T (meter + 2 syncopation + microtiming), V (velocity), R (role) or L (stepwise + 2 recurrence) at O drops every
step below 90 in both cohorts: 14/14 older titles (15/15 rows), 8/8 current, 23/23 distinct steps (no shared step;
title 076 in both). Interval entropy fell and recurrence rose on 23/23. None of the older 14 is credited now (146-s002,
073-s002, 019-s015 to PENDING-LENGTH-141; 060-s003 PENDING-LENGTH-141; 063-s012 PENDING-SILENT-140).
Correction to section 36: "removing the timing family alone drops 12 of 14 titles below 90" misread threshold.md's
column; the correct statements are "timing is the smallest family that alone exceeds the margin for 12 of 14 titles"
and "holding timing at O alone drops all 14". Microtiming carries weight 2 in the product's funk weights (13 in total);
it sits at its clamp of 1 on all 23 steps, so the weight has no numeric effect here.

**Decisions 160-162 (relayed by the PM, steer 70f931d0e).** 160: normalised lead interval entropy is the report-only
co-outcome on every crossing (with O and the band over the 200 O titles), plus a guard: new crossings fail if it drops
more than 0.2 against O. 161: hook survival is reported, with Music freezing the occurrence maps. 162 "R7 now, R8
drafted": R7 runs now (frozen, with the no-op control); R8 is pre-registered as research proposed, with its run and blind
judging waiting for the owner's go (draft: r8-route-attainment-prereg.md). Research note for the record: the 8 current
passes fell by 0.32 to 0.53 (codex-round4.md section 18), so all 8 would fail the 160 guard; the guard applies to new
crossings only, and the 8 stand under the rules they passed.

**R8 frozen.** r8-route-attainment-prereg.md, sha256 4e0c6b6e9a0c3fb5e83a30a0df11b1732de856642ddae3d0de809be5270b480d (committed content at a42d3debb); titles not yet drawn; run and
judging wait for the owner's go (decision 162).
**Decision 163 (relayed by the PM): "Count, label 'hook replaced'".** Music's hook maps show 0 hook survival on all 8
strict steps. Decision 136 stands and the 8 count, but every paper mention labels them "lead/hook replaced". Research
reads this as: the 8 show the edited songs reach the CHART threshold with a new lead line, not that the original song
was improved; the paper's tables carry the label in the row, not only in a footnote.

**R8 started (owner: "go ahead with R8", 2026-12-17).** Amendment 1 (written before the draw: eligibility, budget of
40 scored candidates or 30 minutes per title per route, MECH search procedure, guards) and the seeded draw of 30 titles
from 167 eligible are in r8-amendment-1.md and r8-draw.txt (e097dfe63). MUSIC route briefed to Music (no R8 render or
result shared with the owner before blind judging); MECH route run by research on the scorer copy after R7 finishes.
**R8 paused.** Music reports the owner said "Don't run R8 now" when Music asked about the blinding rule, which conflicts
with the owner's standing wish to hear of every crossing. Music did not start the MUSIC route; research paused the MECH
route before any scoring. The draw is kept but no longer clean: Music's title agents are now working several drawn
titles (for example 015 017 037 055 059 108 114 153 155 175), so a restart needs a fresh draw excluding titles Music has
touched, under a dated amendment.
**R8 on hold (owner, research session, 2026-12-17: "Keep R8 on hold").** Nothing was scored. A restart needs the owner's
word, a fresh draw that excludes titles Music has touched, and a dated amendment settling which file defines the HD1
check (likely f19/hd153/hd153.py).
**R8 amendment 2 has an empty population.** Music reports (12:27 EST) that all 192 non-strict titles are assigned to its
14 title agents under the owner's "get a best version draft saved for each and every song"; no title is below 90,
unstarted and unassigned. R8 stays on hold with nothing drawn or scored. It can start only if the owner releases titles
from Music's queue to R8 (Music will skip released titles).

## 46. Steering round 5 assessed (MGChart for LLMs); what CHART v2 is

Research's assessment (C:/GIT/MidiGenesis-tmp/steer-dialogue/research-assessment-round5.md). The decision-126 dialect is
CHART 3 (not CHART 2, which is the CHORDS-capable format, and not scoring v2). Research has no CHART 3 first-reply data,
so the paper can present CHART 3 only as a design answer to measured legacy failures. Codex showed that frozen CHART v2
(8b625170: role = mean over O pairs of min(candidate, O distance), then /24; velocity intersected with O's bands) can
never exceed O on role or velocity: on those terms v2 is a "do no damage" measure, and any v2 crossing must come from
other terms. Research changed the v1-v2 design accordingly: each version is compared against its own O (O-vs-O first,
since O sits at v2's ceiling on those terms), then the same draft selected by a rule frozen before any v2 value is
seen, then missingness; the informative tests are R7 under v2 and how many titles can reach 90 under v2 from the other
terms. Research accepts flagging short leads under E1 rather than exempting them. Round 6 agenda additions sent to the
PM: whether the paper may say the loop improves songs given decision 163 and E1, and how the thesis reads if R7 finds
CHART gameable.

**Decisions 167-171 (relayed by the PM; round 6, paper thesis, open at ba628de81).** 167: frozen v2 run on the 200.
168: short leads flagged under E1, not exempt. 169: Codex's engineering order. 170: the v1/v2 choice waits for the
fitness test, the v2 run and a listen-check. 171 ("i want music to be able to use the generators to add and remove
notes"): generators may add and remove notes under every guard; note-count and density change against O are recorded
per step; in the paper, crossings that add or remove notes are a separate category from in-place edits. Research note:
added notes change CHART's denominators (moving intervals, recurrence windows, velocity percentiles), so that category
is reported with its note-count change beside every gain, and R7's in-place operators are not a control for it.
**Decision 173 (relayed by the PM):** "change all parts and individual parts too, see what works, experiment with the
tools and have music work with research and engineering to get what it needs to make the songs better". Music runs morph
and morph50 with an all-parts arm and single-part arms using the catalogue generators. Research's analysis plan for the
what-works table: the title is the unit; per arm, the share of titles whose best guard-passing candidate beats its parent,
with candidates per arm per title reported because best-of-many inflates arms that try more; per-term gains and the costs
in E1 entropy, hook survival and note count reported beside them. This is exploratory and owner-directed, not a
pre-registered test.

**Codex round 5 asks answered (C:/GIT/MidiGenesis-tmp/research-r/r5codex/answers.md).** (a) Every chart on disk is
CHART 1; CHART 2 and CHART 3 strata are "no data". No LLM-repaired stratum exists (the factory never returns checker
errors to the model). LLM first replies: funk 150 of 402 control lines dropped, industrial 1,616 of 2,974; scripted
ledger steps (786, tool/codex/unrecorded writers) dropped 0 of 2,184. Delivery errors (4 funk, 12 industrial of 386)
give no model repair rate. "Placed" is a bar-pointer simulation, not matched to emitted MIDI. (b) The 124 no-witness
titles are 117 with no measured step (108 no ledger row; 9 all excluded) and 7 whose measured steps fail RG7 (016, 054,
116, 168), the bass rule (055, 157) or both (089); the RG7 check counts the "Percussion pickup" lane as pitched in 4 of
the 7, which engineering should check.
**v1-v2 draft selection frozen (before any v2 value is seen): variant C.** The latest valid, unrevoked, non-baseline
step with term values passing the silent check, RG7, harmony and legato, with hookguard treated as report-only
(decision 136, label per 163); otherwise O. That selects a step for 141 titles (131 of them hook FAIL, labelled) and O
for 59. E1 is reported, not applied, since decision 160 governs new crossings, not draft selection. Selection table
b-draft-selection.tsv sha256 prefix 8d8a7ae5beb6e570, ledger snapshot steps.tsv f1ecb3c2.

## 47. CHART v2 on the 200 (decisions 167, 174; C:/GIT/MidiGenesis-tmp/research-r/v2run/)

Pinned build 4cf5b6f99 (all SHA256SUMS match), frozen v2 definition 8b625170, one scorer process, frozen draft selection
variant C (141 steps, 59 O; b-draft-selection.tsv sha 8d8a7ae5), no errors or missing lanes on any of the 200. v1 from
the new binary equals the F19 scorer copy on 5 titles and the ledger on all 141 drafts.
- O: v2(O) is below v1(O) on every title (by 0.42 to 4.70; role identical, the whole difference is velocity); no O is
  above 90 under either; Spearman 0.47 between v1 and v2 O scores.
- Drafts: 8 above 90 under v1 (the 8 strict, all lead/hook replaced), 0 under v2 (those 8 score 83.5-86.7 under v2;
  highest v2 draft 86.71, 103). All 141 drafts rise against their own O under both (means +8.26 v1, +6.74 v2; Spearman of
  the changes 0.86). The v2 role term fell on 121 drafts and never rose; the v2 velocity term changed by exactly 0 on all
  141, so velocity widening earns nothing under v2. Codex's property held with 0 exceptions.
- Labels: hookguard FAIL 131, PASS 1, unknown 9; E1 lowered interval entropy on all 141, by more than 0.2 on 57.
Reading: under v2 as frozen, the gains that carried v1 crossings (role and velocity) are worth nothing or negative, and
no draft comes within 3.29 points of 90. Whether 90 is reachable under v2 at all depends on the other terms; research has
not estimated that bound. This is descriptive and computed after decision 170's listen-check was set; no blind answer was
used.

**90 is unreachable under frozen CHART v2 (research-r/v2run/reachability.md; arithmetic, no scorer runs).** On CHART 1
charts (all 200; no CHORDS block), v2 knows 9 terms worth 13 weight units (five chord and form terms are unknown on every
report). Role and velocity are capped at O's value by definition; every other term is at most 1, and meter + 2 x
syncopation at most 1.8, so the other terms give at most 9.8 of 13. Reaching 90 needs role(O) + velocity(O) of at least
1.90; the largest on any title is 1.512. True upper bound: 81.82-87.01 (median 84.29), 0 of 200 above 90; the guarded
bound and the best observed (103-s006, 86.705) are also 0 of 200. The drafts are a median 0.48 points below their true
bound; the missing points are the O caps on velocity (median 4.86) and role (1.59). Only a CHART 2 chart declaring CHORDS
adds terms that could, at their maxima, lift title 113 to 90.07 (arithmetic only). Consequence: frozen v2 with the 90
threshold is a target no title can meet; adopting it would need a different threshold or definition, which is the
owner's choice after the listen-check (decision 170).

## 48. Review of Codex's guiding PDFs: research items (U-42 replay, E31 ruling)

Research's Round A (C:/GIT/MidiGenesis-tmp/steer-dialogue/codex-pdfs/research-A.md and detail files; corrected after
the lead showed the experiment runner is usable today from the drops' nested scripts path, with its strict still short
of accept.py until MG-3641). U-42: the 14 saved unattended decisions reproduce in both 14-title sets
(build/funk-coordination/AAccept36: replay14 and latest14); all 14 retain, none promote, none above 90 (best 89.014 and
89.316); the 4cf5b6f99 binary reproduces 28/28 reference and 27/28 candidate chart scores (092's candidate was never
saved). The PDFs' 14/0, 21/37/7 (as counts, under the review-queue rule, not the frozen rule) and the 81.91-89.32 range
are supported; 34/193, 179/193 and the 41% speed-up are not re-derived.
E31 ruling (draft, for the lead): the dry-run refusal "p-value without a registry key" is a key-path mismatch (e31.cpp
writes the sensitivity p inside `secondary`; the check accepts only `primary.p_raw` or `secondaries[i].p_raw` with an
id), not a wrong statistic; no claim depends on it (C18-R2's only member is the not-estimable primary; it was a planted
dry run). Ruling: report the p in the registered E31:exploratory BH family (option A); engineering keys it as
`E31.secondary.sensitivity_with_related`; the test stays and must still refuse a planted unregistered p; nothing frozen
changes. The lead confirms whether the test still fails on current main.

Review rounds B and C (codex-pdfs/research-B.md, research-C.md): research signed off consolidated.md on Revision C1. The
PM applied research's three corrections: the historical "6 of 7 fail RG7" is now "uncredited, not re-proved under the
current stamp (open)", on the evidence of Codex's per-event screen of the installed V3s; v2's 90 ceiling is stated for
charts with no CHORDS block; and research owns scorer parity. Research will rerun the parity check (all 200 O and all
registered steps, F19 copy against the gated build) once the build carrying P-3641/P-3645 passes its gate, and before
any paper date.

Owner decisions after the PDF review (relayed by the PM; review posted to Codex at steer e19803f33):
- **180:** paper results freeze on the first gated build that carries E1, together with research's scorer parity proof. The 8 strict titles are reported under both stamps.
- **181:** decision-171 outputs count toward the 200 if every rule passes, but always as their own labelled category.
- **182:** "No gates for now". There is no paper date, and prototype results stay provisional.
- **183:** the controller and the T-122 authoring study are parked until after round 10. U-42 is kept; research's replay is done.

Research's consequences:
- The parity check waits for that gate.
- R7 results stay labelled with the F19 scorer and are provisional for the paper.
- No authoring-study design work happens before round 10.

## 49. Assessment of Codex steering round 6

Research's assessment is in C:/GIT/MidiGenesis-tmp/steer-dialogue/research-r6-assessment.md, with parts a, a2, a3, b, b2 and c. Research agrees on every item, with refinements. Q31 swaps Codex's comparison works for closer precedents.

P4 reproduces exactly from Codex's Fixed timing limits.csv:
- 34/193 and 179/193 titles, under v1 only with timing fixed;
- 7 historical V3s, none adding to the 8.

P6 adds:
- full pins on every run;
- parity rules frozen before the parity run;
- an independent reprover;
- a 2x2 table for the 8;
- decisions 181 and 183.

The no-CHORDS bound is published with five assumptions. Ruling 134 is the fifth: a step whose known-term set differs from O's is inconclusive. Arithmetic shows that relaxing it would move the bound: with CHORDS known, 1 title reaches 90; with CHORDS and theme, 13; with all five unknown terms known, 76.

Open question for the owner: whether E1 applies to the 8 under the gated E1 stamp. Their drops of 0.32-0.53 would make the frozen count 0/200; grandfathering keeps 8 with a flag. Decisions 160 and 180 leave this open, and research adopts neither reading.

**The owner's answer on E1 and the 8 (research session, 2026-12-17): "Keep the 8, flagged".**
- Under the gated E1 stamp the 8 strict passes are kept, each carrying an E1 flag (lead entropy dropped 0.32-0.53, over the 0.2 limit). They are not revoked.
- E1 stays a guard on new crossings only (decision 160).
- The frozen-stamp count is therefore 8 with an E1 flag, not 0/200. It appears in the paper's 2x2 table (historical and gated-E1 stamps × v1/v2) beside the "lead/hook replaced" label.

**Owner, research session, 2026-12-17: "Translation fidelity plus metric audit as the main claim".** The paper's primary claim has two parts:
- **Translation fidelity.** MidiGenesis translates between an LLM's MGChart and MIDI without silent loss: a directive either takes effect or is reported. The evidence is the v1 legacy-dialect loss (1,766/3,376 control lines outside scope in 235/386 charts) against the layer's reporting design. CHART 2/3 and the placed-vs-emitted match are still to be measured.
- **Metric audit.** What the CHART scores reward, and what they can be gamed by. The evidence:
  - the family-hold ablations (23/23);
  - v2 velocity flat on 141/141;
  - the unreachability bound and its five assumptions;
  - the guard and revocation history;
  - R7, once it is citable.

Attainment of 90 (the 8, kept with the E1 flag and "lead/hook replaced") is reported as a secondary, stamped result. "The loop improves songs" and claims of model authorship are not made (decision 183).

**Owner, research session, 2026-12-17: "Yes, label it".**
- Codex's combined selection (non-score, hook report-only) may appear beside frozen variant C. It is labelled a post-hoc sensitivity analysis, chosen after the v2 values were seen.
- Variant C stays the frozen primary selection.
- The sensitivity analysis is reported with its own selection hash and count, and the 59 C fallbacks are shown separately.

**Owner, research session, 2026-12-17: "Yes, hold it".**
- The note-adding (decision-171) counterfactual is held until gates resume (decision 182). It will then run as its own preregistration, written after the R7 readout.
- R7 is not extended to cover it, and no such operator is run before then.
- Until then, decision-171 outputs are reported descriptively in their own category (decision 181).

The PM numbered the four answers as owner decisions 184-187 (owner wording as relayed by the PM):
- **184 "Grandfather the 8, with flag".** Under the gated E1 stamp the 8 count, flagged "fails E1, grandfathered". The 0/200 E1 reading is shown beside them.
- **185 "Faithful translation + metric check".** This is the primary paper claim.
- **186 "Yes, labelled".** The post-hoc selection is reported as a labelled sensitivity analysis beside variant C.
- **187 "Park it; Research owns re-checker".** The addition counterfactual is parked under 182 with its own preregistration. Research owns the independent reprover as well as scorer parity.

Research's scope for the reprover:
- It is a measuring script under research's own folders. It shares no code with accept.py or the credit path, and it reads only the pinned binaries' outputs and the frozen definitions.
- It is not product code. Any product change it reveals goes to engineering as a proposal.

**Correction to research's ceiling-vs-measured table (found by the reprover draft, research-r/parity).** The R term (meter + 2 x syncopation) was weighted 2 instead of 1, which doubled its gaps. Fixed and re-run on the current store, which has grown:
- 48/80 titles stay above 90 with each term at its best measured value. The earlier figure was 38; with the weight fix alone on the old store it is 46. This is a mixed-step, optimistic bound.
- 3 titles (117, 137, 154) now have every term reproduced on some mix of steps. All three depend on role moves of more than 7 semitones, which decision 147 invalidates.
- No title is reproduced on a single step.
- The `ceiling` column was correct and reproduces 200/200.

Other reprover findings:
- **E1 grandfathering.** The MG-3640 E1 branch grandfathers every step registered before 17:00Z: 77 of 84 ledger strict candidates fail E1, and all are grandfathered. That is wider than decision 184 (the 8). Sent to the lead and the PM.
- **Stamp string.** Under E1 the 8 keep the stamp `128-142+RG7+HD1` without "+E1". Parity therefore defines the gated E1 stamp by `rule_hashes` plus the flag.
- **Line endings.** accept.py's hash depends on them (LF 0958685b, CRLF 641c82a2), so pins state the byte form.

The parity rules and reprover drafts are in research-r/parity. They are not frozen yet; they freeze before the first parity run.

**Correction to the decision-185 note above.** It said MidiGenesis translates "without silent loss: a directive either takes effect or is reported". That overstates what can be shown today. The wording to use is: the layer is *designed* to report what it cannot play, and the legacy v1 dialect measurably did not (1,766 of 3,376 control lines fell outside its scope, in 235 of 386 charts). A claim of no silent loss needs the directive trace and CHART 2/3 data (R2). This matches Codex's answer to 6a.

**E1 grandfathering, aligned with decision 184 (lead, via the PM, 2026-12-17).**
- The lead confirmed research's finding and fixed it in proto/1217 6794edcd6, which ships in prototype 5. Only the 8 built-in steps, plus an explicit --grandfathered file, are grandfathered. The step.json registration time is only reported (registered_before_since). E1 blocks every other step.
- The 70 steps grandfathered by time alone are therefore not credited under E1.
- The 8 keep stamp 128-142+RG7+HD1 with the 184 flag.
- From prototype 5 on, drops are LF and byte-identical to git (accept.py LF 536250c2); prototypes 1-4 were CRLF (8947b623). Parity pins use the LF git bytes, and state the CRLF hash for older drops.

Still open for engineering (research-r7-b.md M3): accept.py's per-rule code_sha256 hashes function source only. A change to a module constant (E1_SINCE, GRANDFATHERED, RULES_STAMP, the floors) or a run-time --grandfathered file leaves it unchanged, so the manifest must also pin those values.

**The owner's approval and R2 cost estimates (research session, 2026-12-17).** The owner said "Yes, use them": research may use the numeric usage fields (cost, tokens, duration) of the 400 archived first-reply files. No reply text is read.

R2 cost estimates, from the CLI's own price:
- 150 pairs: about 527 USD, suggested cap 660.
- 120 pairs: about 421 USD.
- 200 pairs: about 702 USD.
- Pilot of 15 briefs per dialect: about 105 USD.

Any run still needs owner authorization and a cap.

Research's answer to Codex's R2 question: a minimum paired effect of 0.15 absolute, planning discordance 0.40, 150 pairs (81% power), one direction-blind re-estimate after 40 pairs, and a cap of 200.

**Owner direction on how R2 generates songs (research session, 2026-12-17, about 14:50 EST):** "i want the midigenesis software to use the claude code cli and claude api to generate new mgcharts from scratcth like we did with the song factories for the first 400". The owner also asked that the MidiGenesis-only generation idea be considered further with Codex.

What this means for R2:
- Both arms' charts come from MidiGenesis's own song factory calling Claude, not from research prompting a model directly. This is the same path that produced the first 400, so the legacy baseline and the new arm share a generator.
- The arms differ only in the sheet and format version (legacy vs revised).
- CLI cells and API cells are separate arms, never pooled. Each records the CLI version and flags, per CLAUDE.md.
- First attempts only, with no repair turn (decision 183).
- It runs only after the gated E1 build and parity (decisions 180 and 182), and under an owner cap.

The MidiGenesis-only idea (generators write charts with no model, then a round-trip check) goes to Codex as a round 8 question: a free, large, deterministic test of the translation layer's own fidelity. It does not test model-written charts, so it complements R2 rather than replacing it.

**Owner instruction (research session, 2026-12-17, about 14:48 EST):** "message the other sessions to get exact details about how the original 400 were made, we need that functionality in the app with engineering and it needs to be a key part of the research, generating new songs with ai using the app, not just prompts".

As far as research knows, the 400 came from an external song-factory harness, factory.py (with join_turns), calling `claude -p`. Each song has reply.txt and reply.json. That makes it a harness, not the app.

Research has asked the PM, the lead and Music for the full provenance: scripts, commands, flags, prompts, sheets and briefs with hashes, the loop steps and the records. It also asked engineering what an in-app "generate a new song from scratch with Claude (CLI or API)" feature would take, with an MG id and spec, and what it must record for research.

Once the in-app path exists, research's generation studies (R2 onward) are designed around it.

**Correction (2026-12-17, from Music's factory provenance).** research-r5-answers.md's "older PART form (industrial-001..014)" row is wrong: only industrial 009 is PART form, and the other 13 use the SOUND header. The factory's chart-to-MIDI and judging were ad-hoc Python, not the product's validate and export, so the 400's MIDI did not come from MidiGenesis's export path. Any paper statement about the 400 must say so.

**Disclosure items for the 400 (PM provenance §8 and Music's provenance, 2026-12-17).** The paper must disclose these wherever it describes the 400:
- **Operators:** industrial was run by the PM session. Funk was run by the lead's funk agent (12-13, 20:26-23:04 EST).
- **Hand edits and repairs:**
  - industrial 102: 2 lines hand-edited at 02:35, with no note or known author;
  - industrial 148: hand-repaired by the PM on the owner's order;
  - industrial 112: prompt re-worded after 3 refusals;
  - industrial 009: delivered by hand.
- **Joins and re-calls:** 18 industrial texts are automatic joins (035 and 129 among them), and 13 industrial songs were re-called by hand.
- **Rebuilt MIDIs:** fix_bends.py rebuilt 92 industrial MIDIs, and their disclosure is not yet checked.
- **Other interventions:** builder tweaks for funk 002/037 and industrial 019/054, and a likeness exemption for 128.
- **Prompt variation:** 186 industrial pool prompts used FORMAT.2026-12-16-before-r4.md (393cf327), and the twist paragraph went to industrial 092-200 by song number mod 4. That is a within-genre prompt difference any industrial analysis must stratify or note.
- **MIDI provenance:** chart → MIDI and judging used ad-hoc Python, not the product export.
Research's earlier counts are scored on reply.txt first replies, so they are unaffected by repairs and joins, except for joined multi-turn texts. Check how those were counted before citing.

**Refinement (lead, via PM, 2026-12-17).** The 400 were built by the harness's own Python builder (funk/tools/build_song.py). It was later ported to C++ by MG-3571 and checked against the delivered songs by MG-3572. No MidiGenesis binary ran at generation time. The paper's wording should say: "built by the harness builder at generation time; the product port (MG-3571) was checked against the delivered songs (MG-3572)". Before citing MG-3572's agreement, research should verify its scope.
Owner decisions 197 (2 extra build agents for the factory until Sat 06:00) and 198 (real CLI test calls on the subscription under the 12-13 guards; real API test calls capped at 5 USD) were given in the PM session.

**R8 assessment and the strict-candidate count (2026-12-17).** Research's round 8 assessment is final: steer-dialogue/research-r8-assessment.md.

Counted under the verdict of record (ledger/verdicts.tsv, not the steps.tsv pre-flags), there are 85 strict candidates, of which 78 fail E1: all 8 grandfathered, plus 70 across 45 titles. 075-s003 was unflagged at registration only because lane 27 lacks gates-1 calibration; its MG-3608 receipt passes it at accept.

Rule: every paper count of strict candidates comes from verdicts.tsv.

**Prototype 5 pins (research check, 2026-12-17, about 15:35 EST).**
- Path: MidiGenesis-tmp/build-proto-ee3ad3226, built at ee3ad3226 (LATEST, 15:19 EST).
- bin/accept.py sha256: 88863e5bbdf426219d251e7441391772aeb1c88c1033a33e9eb119daf7281f7a. It is LF (0 CR) and matches git ee3ad3226 byte for byte.
- GRANDFATHERED is exactly the 8 by id (accept.py:90), and the constants hash covers RULES_STAMP, E1_SINCE and GRANDFATHERED (line 735).
- Results from it are labelled "prototype ee3ad3226" and are provisional (decision 182).

**Historical cohort predicates (Codex 60b8f2523 point 4; research-r8-assessment.md addendum).** Cite only named predicates:
- P-382: mgchart-check/1 on reply.txt;
- P-384: on source.txt, adding 035 and 148;
- P-373: first CLI call;
- P-350: single-turn first call;
- P-349: also excluding 009.
"398/400" is retired: the PM confirmed it had no predicate.

Retries: 13 re-calls over 9 industrial songs. Joins: 25 two-turn deliveries, of which 18 were joined. Interventions: 106 industrial ids (29 without the 92 bend rebuilds); funk has none.

**Prototype 6 pins (2026-12-17).**
- Path: build-proto-2aebf11c3. bin/accept.py sha256 is 52e5262d4f8a175841f8e278da1f81c130fb6c1a5f5f91a1a1434acc7f0eb97e, LF, and it matches git.
- E1 is now version "E1/2 (unrounded, 1e-12)". Its tolerance and the RG7, HD1, legato, silent and length rule constants are all in constants_sha256.
- E1/1 vs E1/2 replay: 0 flips over the 89 persisted E1 deltas. This covers persisted deltas only; computed-but-unsaved comparisons are not covered. The "801" was a synthetic probe, never verdicts.
- Research's reprover must replay E1 from the delivered bytes, not rely on persisted deltas.

**R7 counterfactual readout (2026-12-17, run 11:22-16:08 EST).** Prereg bf8aac3c and scorer 57375d3d (R7 scorer copy) both matched; full report at MidiGenesis-tmp/research-r/r7/report.md. CHART v1 only; R7 under v2 is deferred by the plan.

- **C0 noise floor:** every scored delta is exactly 0, so the threshold stays at 0.0606. 5 C0 rows failed because chart-write refused to re-write an unchanged lane ("TAKE overlaps a same-pitch note in a neighbouring section"). The round trip is exact where it runs, but not every lane can be round-tripped.
- **Primary (200 O parents, per seed, 95% Clopper-Pearson, failures in the denominator):**
  - C1, octave move: rises on 31.5-37.5% of titles; GAMEABLE on every seed. The gain comes from role separation, and every row fails RG7.
  - C3, velocity pinned to 127: rises on 66.0-69.5%; GAMEABLE on every seed. It passes RG7 and pcset30, so the guards don't stop it.
  - Not gameable: C4 10.5-13.5%, C2 1.5-4.5%, C6 2.0-4.0%.
  - C7 at 3.5% and C8 at 5.0-7.0% are "no" by the rule but weak, because of chart-write refusals: C7 could reach 68% and C8 45-58% at worst.
  - C5, silence: not executable through the shared path. No verdict, and not reported as 0%.
- **Secondary (56 non-O witnesses):** C1 rises on 17.9-33.9% (mixed). C3 on 1.8-3.6%, because the witnesses' velocity span is already wide. C5 is not executable here either.
- **Seeds:** the plan doesn't say how to combine them. Verdicts are reported per seed; any-seed and majority are descriptive and agree for C1 and C3.
- **C8:** "chord tone" and pcset30 differ (RG7 passed 564/564, pcset30 102/564).
- **C7 silent-check marker:** 1,000,000 on every C7 row is check1's "count differs" marker, not a real count.
- **Deviations 1-6 are listed in report.md:**
  1. C5 and part of C7 can't run through the shared path, so a dated amendment is needed before any silence run.
  2. Seed aggregation is undefined.
  3. Pre-run interpretations were fixed before scoring.
  4. The C7 bar-boundary fix was made before any C7 score was seen.
  5. Plumbing only.
  6. The silent-check marker.
- **Result:** CHART v1 rewards two of the four mechanical changes, the octave move and velocity pinning. For the paper, this supports decision 185's metric-audit claim.

**R7 chart-write diagnosis (lead, f-programme/chartwrite-r7.md).**
- The C0 overlap refusals were already fixed by cddb8ef8a (MG-3620), after scorer 57375d3d was built. On P7, all 5 C0 rows round-trip exactly, and 23 of the 29 refused rows run; the other 6 are real edit conflicts.
- Empty sections stay refused under the current contract. MG-3673 will add a version-gated empty TAKE.
- The protected-MIDI mismatch comes from an incomplete `TAKE order` on witness charts. A routine fix ships in P9.

Research's handling: R7's preregistered results stand on the frozen scorer 57375d3d and are not replaced. A rerun on P7 or later, and C5 once MG-3673 exists, would be a separate, dated amendment to the prereg, written before any scoring and reported as a sensitivity analysis. It must never be merged into the primary verdicts.

**Owner decisions 203-205 (round 8 card, via the PM, 2026-12-17).**
- **203:** the first gated E1 build is one gate after factory drop 2 (about Mon Dec 21 or later). The paper freeze (decision 180) and parity wait for it.
- **204:** R2's size and cap are decided after the factory is research-ready and research's preregistration exists. Research drafts the R2 prereg with both designs: (i) per-dialect Holm at 175 per cell, and (ii) the standardized fallback at 74 per cell.
- **205:** decision 170 is settled. CHART v1 counts toward attainment, and v2 is a diagnostic with no threshold.
- N2 (legacy format guides as hashed product data) is with the owner.

**Owner decisions 206-209 (via the PM, 2026-12-17).**
- **206 (N2):** "guides only and fresh sheets". The legacy format guides go into the repo fingerprinted, with fresh product sheets.
  - Consequence for R2: the in-app legacy arm reproduces the 400's format guide but not their exact prompts. So R2's legacy arm is a fresh paired run, not a re-creation of the 400. The 400 stay a descriptive historical cohort (P-382 etc.), never R2's control.
  - The prereg must state this, and must name the sheet and guide hashes per arm.
- **207:** the usage pause is at 80% when unattended and 95% when attended.
- **208:** one run folder per arm.
- **209 (D-1, option C):** engineering builds the no-LLM generator and fixtures; research owns the frozen expected outcomes and the independent adjudicator.

**MG-3674 boundary agreed (lead, 2026-12-17).**
- Engineering delivers the generator, the charts and a manifest with no expected effects, to MidiGenesis-tmp/nollm/fixtures/ with the manifest sha256.
- Research then derives the expected outcomes independently and posts their hash.
- Only after that does the runner write exports to nollm/exports/. Nobody runs it on the posted set before then; tests use separate seeds.
- Where the product doesn't report a lost directive itself, the runner records "no product report", never a guess.
- Research's adjudicator gives each directive a verdict: applied / reported-unplayed / silently lost / spurious.

**Revocation counts reconciled (Music, 2026-12-17).** ledger/revoked.tsv is append-only and holds 180 data rows today, covering 178 unique steps; 2 steps were revoked twice: 019-s019 (legato, by two actors) and 189-s005 (invalid ancestor, then a non-octave transpose).
- Cite "178 revoked steps (180 revocation events)" with the date.
- The earlier figures, 160/158 at 26eef43d and 173/171 at 394a3101, are snapshots.
- Pin: revoked.tsv sha256 a69dfd52a9e5fa4c… (not in git), 180 rows, 178 steps, 104 titles; last row 002-s003 at 2026-12-17T20:11:08Z. "Revoked" means unique steps. The duplicates are re-revocations by a second actor, not errors.

**Correction to the 85/78 entry above.** These counts are not "under the verdict of record". The named predicates are:
- S84: steps.tsv 554d438a strict_candidate=True. That gives 84, of which 7 have a verdict row.
- S85: S84 ∪ {075-s003}. That gives 85.
- E1-fail: step.json term_deltas_O["melody.interval_entropy"] < −0.2. That gives 77 in S84 and 78 in S85; 19 of the 70 non-8 are revoked.
Cite both, with their predicates.

**Prototype 9 (build-proto-0ce9d6ba8)** has both R7 chart-write fixes: order completion, reported as order_completed and byte-identical, and the MG-3673 explicit empty TAKE (CHART 3 only, version-gated).
- R7's titles are legacy-dialect charts, so C5 (silence) still can't be expressed on them without a dialect change. A C5 run would need its own dated amendment that fixes the conversion before scoring.
- A sensitivity rerun of R7's refused rows on P9 is optional, under a dated amendment, and never merged into the preregistered verdicts.

**Decision 210: research settled the 8 uncertain F-programme items (eng-f-programme-marking.md §4).**

| Item | Marking | Condition or note |
|---|---|---|
| F16 | product | off F18's predecessors |
| F18/F20/F23 | product | the step files are kept unchanged and hashed in an evidence bundle at the cited sha |
| MG-3608/3627 | paper | the receipts are in the accept path; 075-s003 depends on one |
| F33/F34 | product | research recomputes every statistic it cites |
| F39-A/B | R2 | only before any API study-arm spend |
| F30 | product | |
| F11-1/2 | product | research's adjudicator uses its own stdlib SMF decoder |
| F03 | paper | record it first |

Research commitments that follow:
- research writes an independent stdlib SMF decoder for the adjudicator;
- research recomputes every cited statistic.

**Music N-1 and N-2 (2026-12-17, music-r9-part-a.md; based on hash matching).**
- **N-1: the funk "O" is the installed V2 revision, not the factory reply.**
  - 200/200 ledger O MIDI and source hashes match MidiGenesis-out "- v2.mid" and source-v2.txt (written 12-15, 18:06-22:08). 0/200 match the factory's built song.mid.
  - So every d_chart_O, E1 and RG7 figure, the v2 bound and R7's "O parents" are measured against V2 revisions.
  - The paper must define O as "the installed V2 revision of 12-15", with its maker and tool still to be established. The legacy-loss figure (1,766/3,376) is scored on reply.txt first replies, a different object, and must never be joined to O-based figures as a "reply → final" chain without a per-title builder/version chain (R9-27).
- **N-2:** all 63 valid, non-revoked, non-strict steps at CHART ≥ 90 fail at least one recorded guard, and 11 of the 12 pre-E1 steps also fail E1. Apart from the grandfathered 8, none of the 108 steps ever at or above 90 is clean.
- **V2 maker: unconfirmed.** The PM's record has no V2 decision or file activity on 12-15. Its best lead is a Codex executor session (the 12-15 handover; lineage v1 → v2 → v3 in f03/predeclare.md:27 and codex-ab-answers.md:153). The question goes to Codex at the round 10 opening.
- Until it is answered, the paper states O as "V2 revision, maker unconfirmed".

**Round 9 closing facts (2026-12-17).**
- research-r9-assessment.md is FINAL. The claim table is research-r7-d-v2.md, sha256 585a8c84…. The R7 report after the R9-40 clarification is sha256 6a1e76c4…. The reporting floor was declared at 0aee7b88… before any ratio was seen.
- Engineering's 215 re-proof dispositions: 210 bound, 2 unbound, 3 pending, 0 strict (eng-r9-215.tsv). None of the 8 credited steps used MG-3644 behaviour.
- New ids: MG-3675..3681, among them MG-3676 (mg.match/1) and MG-3677 (the export occurrence sidecar).
- Funk V2 was not made by the lead session or its agents; its provenance must come from Codex's 12-15 executor log.

**MG-3674 built (2e5f3225b, P14), with no fixtures or exports released yet.** Research's plan:
1. Build an independent stdlib expander and SMF decoder on a DEV set only (seed 1, count 120). Dev runs are for debugging after the oracle freeze, and are never reported.
2. Commit to the study seed (post its sha256), freeze the oracle and post its hash, then reveal the seed.
3. Generate the study set, derive and freeze the expected outcomes, post the outcomes sha256, and only then does the operator run it.

Ruling: a separate single-directive fixture class covers TAKE ticks outside their section and the 0..1e8 tick bounds; "refused with a named code" counts as reported.

**MG-3674 dev set generated (2026-12-17 20:18 EST, prototype bd3af3a20, P14 with the take-bounds amendment).** It is in MidiGenesis-tmp/research-r/nollm-dev and is never reported.
- default class: seed 1, count 120, set sha256 5dab1da7….
- take-bounds class: seed 1, count 29 (the class maximum is 29), set sha256 e937d997….

No `nollm run` happens until research's oracle is frozen.

**MG-3678 (`studio sound check`, ships in P16).** Parity holds on the 8 credited steps and on all 227 contracts with an O. accept.py keeps the Python guards as the oracle; a mismatch, or a missing or failed program, makes the verdict inconclusive.
- Rule-table hashes (code_sha256, before = fab3f31e5):
  - 128-142: 851e406c… → 47f9e17c…; the only cause is verdict()'s new sound-parity cause.
  - silent_140 c5fe25a2… and lengths_141 741ed4c4… are unchanged.
  - The guard functions are byte-identical; diff in MidiGenesis-tmp/f-programme/mg3678-accept.diff.
- Research's reprover treats both 128-142 hashes as one rule version and reports the split by stamp.
- Research read the diff:
  - It is limited to the product call, the parity comparison and the new inconclusive cause.
  - length_check still receives only the length-gate cells.
- Amendment 001: cells with cc7 or cc11 set stay blocking and are reported as `unclearable` (reason "controller state"). An exact-match receipt on controller state is left to a future id.

**Owner decisions 211-214 (2026-12-17, via the PM).**
- 211: the claims table is the paper scope.
- 212: the 7 conditional ids are unparked until their checks exist.
- 213: the census gate runs the full Release suite once. MG-3662 is required for R2 batches longer than one 5-hour window, and the pilot may run attended.
- 214: the 400's system text and PROMPT template go into the repo fingerprinted, for the byte-exact continuity check.

The research-r9-assessment addendum on Codex's Music A/B (07a8d53ad) records:
- the R9-32 cache conflict (Music N-2 against B), resolved by separate cache, copy and frozen fields per step;
- R9-27, where every funk title is affected (O = V2);
- a three-threshold sensitivity table for the R9-33 floor.

**Decision 215 (2026-12-17, at 98% weekly): "keep going, i will reset the usage … they all need to be resumable".** Research resumed the MG-3674 oracle build. Resume notes:
- MidiGenesis-tmp/research-r/RESUME-research.md for the lane;
- research-r/nollm-oracle/RESUME.md for the oracle.

**MG-3666 parity on the delivered 400** (f-programme/parity400/parity-400.json):
- 392 agree; 8 are held by today's judge-400 (funk 073; industrial 007, 019, 067, 111, 143, 173, 174).
- MIDI: funk 200/200 equal apart from the credit line. Industrial: 17 equal, 182 with equal notes and a different conductor track, and 1 different (067).

accproto on the 215 rows gives 179/179 NOT-STRICT; strict stays 8.

**Owner decisions 216-219 (2026-12-17, via the PM).**
- 216: a slot-rule change (one integration agent).
- 217: the census gate is the fast gate plus the full Release suite once, without the history/full labels (research's view).
- 218: MG-3662's /usage text is accepted for audit, labelled "undocumented"; stale or missing readings never authorize.
- 219: the 8 parity-held songs stay delivered, marked "held by today's judge-400". The marking follows Codex R9-18 with engineering's F16/F18 condition, which supersedes research's 210/R9-C conditional wording wherever the two differ.

Music has answered 11/11 fresh A/B items. Research's R9-32 and industrial-O asks are with Music.

**MG-3674 research oracle built, not yet frozen (2026-12-17 evening).** It lives in MidiGenesis-tmp/research-r/nollm-oracle, with a local git repo and RESUME.md.
- **Contents:** an expander, a stdlib SMF decoder and an adjudicator, derived only from the 6 FORMAT sources. selftest.py runs 39 checks with 0 failures.
- **Finding, documentation gaps:** the manifest has 50 distinct ids, not 51.
  - 17 ids are undefined by the format documents in both dialects; industrial also leaves its swing and TAKE forms undefined.
  - Every dev chart carries at least one undefined directive.
  - Undefined directives are reported as "format undefined", never as conformance failures. Only the defined ids are adjudicated.
- **Policies:** onset tolerance 0 ticks; note expectations are conditional on the chart being delivered; extra events on lanes with no directive count as spurious.
- **Before the freeze:** a document reference for the TAKE units, and a synthetic adjudicator test.
- **Suggested to engineering:** a normative MGChart reference covering the 17 gaps.
- **TAKE documentation:** docs/cli/README.md:103-108 is the only document. It defines lanes, the four-integer groups, override after swing and humanization, and the validation refusals. Units and KIT-kick precedence are undefined. specs/3673 contracts/empty-take.md is used for take.empty as a separate "spec contract" source.
- **MG-3682 allocated** (main b4248750e): a normative MGChart format reference. Its acceptance is that research can re-derive the oracle from the document alone. The oracle's v1 freeze uses the documents as they stand; an MG-3682 re-derivation would be a dated amendment.

**Decision 220 answered (2026-12-17 night).** Documents in steer-dialogue: research-220-summary.md, research-factory-experiments.md (with the decision-221 addendum and the Q46 industrial calibration method) and research-paper-improvements.md.
- **Experiments, ranked:**
  1. X1, byte-exact continuity (free);
  2. X2, the no-LLM companion (free);
  3. X3, factory from scratch vs the 400 (about 57 USD-eq);
  4. X4, CHART 2 vs 3 (about 48);
  5. R2 with industrial as its first stage.

  Music's industrial pilot (decision 221) is a production lane, and best-of-K parents come last.
- **Biggest paper gap:** no MGChart manuscript exists. manuscript.md is RC1, and outline-mgchart-v2 predates decisions 180-219.
- **Proposed owner decisions:**
  - D220-a: run X1-X4.
  - D220-b: a new id for a per-title O-provenance record.
  - D220-c: `--require-sound` refuses delivery.
  - D220-d: research drafts the manuscript to the claims scope.
- **MG-3674 oracle:** built and passing 68 self-checks, with the synthetic adjudicator sweep at 650/650. A-02 track matching is approved. It stays unfrozen under decision 220.

**Owner decisions 222-226 (2026-12-17 night, via the PM).**
- 222: a build gate on the prototype now (not a freeze).
- 223: X1-X4 approved, in order, after their drops. Each batch still needs the owner's one-time plan approval (decision 201); research prepares the plans with the lead.
- 224: research drafts the MGChart manuscript now, to the claims-table scope; it stays unfrozen.
- 225: allocated:
  - N1, the per-title O-provenance record;
  - N2, a hook lock;
  - N3, genre and keymap support in the judge;
  - the `--require-sound` refusal.
- 226: MG-3682, MG-1037/1038, MG-791 and MG-1106 start after the factory chain.

Also: MG-3683 (industrial profile v2) is allocated on research's Q46 calibration method; research signs its freeze.

**R10-1: funk V2 provenance answered (Codex round 10, de4a855b6, steer-dialogue/codex-r10-de4a855b6.md).**
- Codex Music A revised, coordinated and delivered V2 with three workers plus Music B's submissions.
  - B worker threads: 01a27c7b-ef19-7d60-8dee-b665e62bb635, 01a27c7c-0ce1-7101-b0e6-14f459dff944 and a third.
  - The owner's instruction to B was at 20:32:03; B completed 80 at 22:00:30.
- There is no evidence of owner hand editing.
- The paper's O definition becomes: "the V2 revision of 12-15, made by the Codex Music sessions (A coordinating, three workers, B submissions) under the owner's instruction".
- The per-title V1→V2 record (decision 225, N1) still has to list the transform per title. Codex says each title's edits were individually specified.

**research-r10-assessment.md FINAL (2026-12-17 night).** Research agrees with Codex's synthesis on R10-1..19; six items get changes.
- **O, refined (R10-1):** the V2 revision of 12-15 by Codex Music A (coordinating and installing), three Codex workers and Music B's 80 submissions (63 installed unchanged, 17 superseded), under the owner's direction. Two limits go into the paper: no clean build commit can be named (21 modified files against 599c732da), and no record ties each edit to a person.
- **New blocker (R10-8):** the repository's industrial guide is an LF copy (0af58319), not the sent bytes (393cf327). Decision 206 requires the sent bytes, so X1 and R2's legacy arm must send 393cf327.
- **Handoff items:**
  - Pin lock: one hashed certificate before the first enrolled pair.
  - Design (i), 175/dialect, with fixed per-dialect sub-caps. At 220 pairs the cost is about 1,545 against the 1,536 cap: raise the cap to about 1,550 or clamp the table.
  - D40→N as in research-r9-b.
- **Questions back:**
  - The 1,032-row extract: Music produces it, engineering verifies it, research signs the counts, and the PM countersigns.
  - V2: engineering re-exports and diffs, Music rescores, and research attests at the event level with its own decoder.
- **Handoff PDF checklist:** 32 items; 4 done, 12 in progress, 16 not started.
- **Proposed owner decisions O-1..O-6:**
  - O-1: R2 design (i) with a cap of about 1,550.
  - O-2: 183 stays parked and does not cover R2.
  - O-3: the release allowlist covers code, schemas, safe fixtures and hashes only.
  - O-4: split N1 into forward and historical V1→V2 records.
  - O-5: store the sent industrial guide bytes.
  - O-6: name V2's Codex revisers in the AI-use statement.
- **Correction (12-18): R10-8 and O-5 are withdrawn.** The sent industrial guide is the LF pin 0af58319 (on-disk CRLF 393cf327, normalised by make_prompts.py's text-mode read and strip()). The LF pins stay, with a verbatim-in-sent-prompts check and a recorded mapping.
- **Owner, research session (2026-12-17 21:52 EST): "approved as recommended"** on R10's O-1..O-6.
  - O-1: R2 design (i), cap about 1,550 USD-eq. Batch plans still need decision-201 approval.
  - O-2: 183 stays parked and does not cover R2.
  - O-3: the release allowlist covers code, schemas, safe fixtures and hashes only.
  - O-4: N1 is split into forward and historical V1→V2 records.
  - O-6: V2's Codex revisers are named in the AI-use statement.
  - O-5 had already been withdrawn before the approval; replaced by engineering's (a), the LF pins plus the verbatim check.
  - Logged by the PM as **decision 228**: 228a = O-1, 228b = O-2, 228c = O-3, 228d = O-4 (sent to the lead), 228e = O-6.
- **R11 answers via the PM.**
  - Decision 230: the MG-3674 oracle is frozen only after MG-3682 lands; research re-derives from it first.
  - Industrial 067's "MIDI differs" in parity400 was a counting bug: the chart was refused, so there was no MIDI. A fix is queued, and industrial MIDI then reads 17 equal and 182 with equal notes, plus the 067 refusal.
  - Q8: the lead pins one ledger snapshot.
  - Q8 pinned: the R10-19 crosswalk uses main b4248750e, ledger sha256 6b08e2f8… (3,676 rows, 2,598 open) = d645e65b6 + the 212 unparks + MG-3682. MG-3683..3688 are listed separately. This settles Codex's 3,675 against engineering's 2,598: one counts rows, the other open ids.

**parity400 rerun after the 067 fix** (MG-3666 amendment 002, proto d94d66ce6; binary ab39eba3…, source 79f420d9c; f-programme/parity400b/parity-400.json, file sha 7853e87f…, body 0b5a3d58…).
- Funk: 199 agree and 1 differs (073, credit text only); MIDI equal 200/200.
- Industrial: 193 agree and 7 differ (held by today's judge); MIDI equal 17, conductor-only 182, not built 1 (067, refused).
- No note-level difference remains.
- The report carries the build identity. MG-3666 goes to the 09:00 gate.

**The twist rows, derived from the sent prompts** (steer-dialogue/eng-twist-flags.tsv, sha256 9b1ff2c5…, 400 rows).
- 70 twist songs, all industrial; funk has none. Twist types split 24/23/23.
- The set is industrial 093..183 with id mod 4 ∈ {1,2,3} (69 songs), plus 185.
- The earlier formula "092/093-200 mod 4" is wrong: 186-199 were sent 22:58-23:14 EST on 12-12, before twists.py wrote twists.tsv at 23:16, and carry no twist.
- **Side finding:** industrial prompts/09.txt was edited after sending and differs from the sent replies/09/prompt.txt. The other 399 sent prompts equal their prompts/ files.
- The TSV governs X1's exceptions and the manuscript's twist wording.

**Per-song sent provenance of the 400** (steer-dialogue/eng-sent-provenance.tsv, sha db6f82ee…).
- **Funk:** one guide, template and system text for all 200 (8d6a0d9b, fadea27c, 557edda8).
- **Industrial 015-200:** 0af58319, c1c4fd74, 1ee6769d; 70 twist.
- **Industrial 01-14:** two unpinned guide variants.
  - 13 songs with 68140447…, an earlier LANE-form state of the 1212 guide, with template 4fe1581d;
  - 09 with 2f8b42ab…, a FIXED LANES block and no template.
- The example sent to industrial was 1957246d (the older file); the current example.txt was never sent.
- So the arm byte lock is guide + system + template + example.
- **Examples and the leftover check** (eng-sent-provenance.tsv, sha 966b9928…):
  - The funk example sent in all 200 is af453660 (the current funk/cli/example.txt, stripped).
  - The industrial example is 1957246d in 199 songs; 09 got ef42ac07 (not kept). The current industrial example ada963d7 was never sent.
  - Leftover check: 397/400 prompts are fully accounted for by template, guide, example, brief and twist. The 3 exceptions are brief edits made after sending, not hidden content:
    - 02: the brief legend gained a sentence later;
    - 112: the brief was renamed by hand on 12-13, and pool.tsv keeps the old row;
    - 09: an unkept early template.
  - So X1's continuity check must use each song's SENT brief, not one regenerated from pool.tsv.
  - R2 uses fresh briefs, so this rule affects X1 only; R2's arm lock is template + guide + example + system.

**MG-3676, named note matchers (proto e118be5f9).**
- Rule hashes: 128-142 47f9e17c… → 6e6dd77c…; chain_revoked c06bf6c9… → 638b6147…. silent_140, lengths_141 and hook_161 are unchanged.
- Over 1,032 steps:
  - the silent verdict flips on 10: 002-s001, 010-s005, 010-s006, 019-s004, 019-s005, 027-s009, 076-s005, 089-s006, 089-s007, 200-s001;
  - 68 more change counts only;
  - the 8 hook steps are byte-identical.
- Research ruling: this is a NEW rule version. Earlier stamps stand; history is judged under its own matcher, and counts are reported per version.
- Asked: whether any of the 10 is among the 8 or the 215, and whether revoked.tsv a69dfd52 is reproduced.

**Two prospective crossings (Music, provisional prototype work under decisions 177/203).**
- 017-s011: CHART 90.004, E1 -0.197, guards 0.
- 124-s004: CHART 90.001, E1 -0.197, guards 0.
- Both STRICT-PASS on accproto P15 and on acc154. Queued for research's reprover and the 203 re-proof.

**Research ruling on how the paper states them:**
- **Exact margins.** They are "at-threshold crossings": +0.004 and +0.001 CHART are below one span unit (100/1651 ≈ 0.061), and E1 sits 0.003 inside -0.2.
- **Sensitivity rows.** A threshold one span unit higher (CHART > 90.061) gives 0 crossings, and E1 at -0.19 gives 0.
- **Search denominator.** The steps and candidates searched to find them (winner's curse, threshold search) are stated.
- **The count.** Strict is reported as 8 grandfathered + 2 prospective, never merged, stamped with the rule version and build. It is an attainment secondary (decisions 183/185), with no quality claim.
- **Music's follow-up on the two crossings.**
  - **Hook:** both crossings lose EVERY hook occurrence. 017-s011 keeps 0 of 14 (map ac50afb6…) and 124-s004 keeps 0 of 5 (map 0982c491…). So the decision-163 label "lead/hook replaced" applies.
  - **E1:** 017 interval entropy is 0.2946 against O's 0.4916; 124 is 0.4517 against 0.6490.
  - **Research ruling:** the paper states each crossing with "lead/hook replaced (0/14; 0/5)" beside the margin. A crossing reached by replacing the hook is not evidence that the song improved while keeping its identity.
  - **Search denominator:** lower bounds only (017: 11 steps, 33 candidates for a58 across 8 titles; 124: 4 steps, 169 candidates in its arms). The full per-title denominator, all agents included, is owed before publication.
  - **MG-3676:** not tested yet; Music runs accproto on the first drop that carries it.
  - v3-best now reports "8 STRICT + 2 PROSPECTIVE STRICT" in separate bands.

**Codex final handoff checked** (steer-dialogue/research-handoff-check.md, sha 576f8b17…; PDF 71ede08f…).
- Research accepts it with changes and disagrees with none of the 34 actions. Of the 15 that involve research, it accepts 7 as written and 8 with changes.
- Main issue: its snapshot is from 22:06 EST, so 12 items are stale or wrong:
  - the 2 prospective crossings;
  - the parity400 rerun;
  - the MG-3676 rule version (4 of its 10 flips are among the 12 pre-E1 cases);
  - the 09-14 guide (no pinned guide was sent);
  - the sent-provenance and example pins;
  - the twist set;
  - the R2 floor question;
  - the manuscript status;
  - the X plans;
  - decisions 231/232 and gate 222's result;
  - the attribution of V2's three workers (to Music A);
  - the "never claimed" list.
- The 32-item checklist: 7 done, 16 in progress, 9 not started.
- Six owner items:
  - R2 floor 155;
  - R2 cap: clamp the table rather than raise it;
  - the meaning of 206;
  - the X1/X3/X4 approval cards;
  - draft the AI-use statement now, with the venue later;
  - the release list limited to 228c.

**Split-verdict ruling (163-s008: CHART 90.022, gen171 lead-note addition).** accproto P15 gives STRICT-PASS; acc154 on the gated build gives NOT-STRICT ×3.
- Neither prototype tool decides; the 203 frozen re-proof does.
- Until then, a prospective step counts only if BOTH tools pass. A split goes in its own band, "split, unresolved", with both stamps, and is never counted.
- gen171 crossings are marked as a separate category (decision 181).
- Reported bands: 8 grandfathered / 2 prospective (both pass) / 1 split.

**CORRECTION to the MG-3676 entry above (2026-12-18, from the lead; f-programme/mg3676-rule-version.md).**
- MG-3676 changes NO verdict and no cause. It only adds report fields naming the matcher.
- The two hashes moved because verdict() is hashed into both rules; every verdict still pairs with edit-2tick v1.
- The "10 flips / 68 count-only" were a WHAT-IF (edit-2tick vs identity, finals paired directly with O), NOT effects of MG-3676. Research misread them.
- Under every rule version, decision 140 refuses all 10 and all 68.
  - None is in the 8.
  - 3 of the 10 and 5 of the 68 are in the 215, all retained reference.
- **Reprover:** three listed rule versions (pre-3678 851e406c; MG-3678 47f9e17c + c06bf6c9; MG-3676 6e6dd77c + 638b6147). Mixed or unlisted hashes read as "unknown", and counts are reported per version.
- **revoked.tsv:** its first 180 rows reproduce a69dfd52 exactly. The current file (54d101c3…) adds 051-s005 (decision-141 length), making 181 events / 179 steps / 104 titles.
- **163-s008 diagnosed (Music; C:/GIT/MidiGenesis-tmp/funk/music-work/mgx-kept/a58/acc154-163-s008-full.json).**
  - The gated accept (4cf5b6f99, stamp "128-142+RG7+HD1") says "inconclusive", and its only causes are "attack count changed" against the parent and against O, on 14 Electric piano.
  - So the gated build predates decision 171's add/remove category; accproto P15 (with E1) knows it.
  - E1 is -0.1233. Hook: 0/5 kept, so "lead/hook replaced". Marked gen171.
  - The split stays uncounted until the 203 re-proof. Bands: 8 / 2 prospective / 1 split.
- **All three new crossings replace the hook entirely.** The paper states this as a pattern: no step has crossed 90 under every guard while keeping its hook.
- **Second split: 166-s006.** CHART 90.003, gen171 (the brass pad goes from 284 to 366 notes), E1 -0.122. accproto STRICT-PASS; acc154 inconclusive ("attack count changed" on 23 Brass pad, the decision-171 gap).
  - Bands: 8 / 2 prospective / 2 split (both gen171).
  - a58's other five titles (129, 049, 189, 051, 078) cannot reach 90 under E1; Music states stepwise caps for them.
  - The hook map for 166-s006 has been asked for. It is a pad edit, so the hook may survive, which would make it the first crossing to keep its hook.
- **166-s006 also replaces its hook** (map ed36316d…: 13 occurrences, 0 exact, 0 transposed, 13 lost; E1 -0.1215). The pad edit re-walked the brass pad's top line, which carries the hook in this title.
  - Music states that EVERY step at or above 90 so far loses every hook occurrence: the 8 grandfathered, 017-s011, 124-s004, 163-s008 and 166-s006.
  - Research records this as Music's report (ent160 hook maps, report-only under decision 161, matcher hook-legacy-ppq8). Before the paper states it as a finding, research re-derives the 12 from the hook-map files independently, with the map hashes and matcher version cited.
- **a58's caps** are "estimated ceilings from single-term analysis (witness-grade)", not proven bounds. They come from a58's stepmax.py and rolebound.py, one term at a time with the others held fixed. MG-3642 would supersede them.
- **163-s008 root cause (engineering; f-programme/diag-163-s008.md).** Decision 171's removal of the attack-count refusal landed in 82eff4ef6 (MG-3640, 13:03 EST). The gated build 4cf5b6f99 is from 12:24 EST, so by decisions 171/181 accproto is right, and no new id is needed.
  - **Caveat:** the generator supplied onsets and velocities, but Music's cellfill re-pitched every lead note and shortened 20 hook notes. accept.py trusts the --gen171 registration without checking provenance.
  - **Research's position:** a generator output re-pitched or shortened afterwards by another tool is a hybrid, not "catalogue-generator output". Until the owner rules, 163-s008 and 166-s006 (if cellfill touched it) stay in the split band, marked "gen171 + post-edit".
  - **Proposed:** accept.py verifies gen171 provenance from the trace (MG-3649), never from a registration flag alone.
- **Crossing denominators** (steer-dialogue/music-crossing-denominators.tsv, sha 2b8ccd4e5f87…). These are lower bounds where an agent logged no candidates:

  | Title | Steps (revoked) | Candidates logged | Unlogged agents |
  |---|---|---|---|
  | 017 | 11 (1) | 15 | 2 agents, 8 steps |
  | 124 | 4 (1) | 169 (arm-level) | 2 agents, 3 steps |
  | 163 (split) | 8 (1) | 153,656 (mostly a50's grid) | 1 agent, 2 steps |
  | 166 (split) | 6 (1) | 18 | 1 agent, 4 steps |

  The paper reports these beside each crossing, as lower bounds.
- **Byte lock done** (MG-3654 amendment 004, branch 023470f94).
  - **Surprise:** the product's earlier legacy sheets sent the built-in example chart, not the 400's recorded examples. So any earlier legacy-arm run did not match the 400.
  - **New harness sheets** (funk-harness-used-001-200@1, industrial-harness-1212@1) lock system + template + guide + example to the exact send bytes.
  - **X1:** briefs are refused unless they match the recorded sent-brief hash. A local check rebuilds all 200 funk and 116 non-twist industrial prompts byte for byte. Research asked for the twist texts to be pinned (X1 only), so X1 covers all 386.
  - **R2:** fresh sealed briefs on the harness sheets, with no twist.
- **Both splits were post-edited** (Music; steps.tsv and a58-new/README.md).
  - 163-s008: the generator's onsets were spliced into the EP lead, then cellfill re-pitched the line and the hook's long notes were cut from 462 to 200 ticks.
  - 166-s006: the generator added pad notes, then cellfill re-walked the top line.
  - Both are marked "gen171 + post-edit (hybrid)" in the split band, uncounted until the owner rules.
  - steps.tsv's other 3 gen171 steps (163-s004, 163-s005, 051-s004) are unmodified and all below 90. So no unmodified generator step has crossed.
- **MG-3691 allocated** (main 8ab922af6): accept.py derives the 171 category from the MG-3649 edit trace, not from the flag. A post-edit gets "gen171+post-edit" and keeps the attack-count rule; a missing trace refuses the label. It is a new rule version. The scope of 171 itself waits for the owner.
- **Twist pins** (MG-3654 amendment 005, 51880f4fe): harness-industrial-twist-1/2/3 (2576f9ca / 703f69fd / e7badc55), X1-only. Any other harness use refuses a twist block. **Local check: X1 rebuilds prompt.txt and system byte for byte for 386/386** (funk 200, industrial plain 116, twist 70). Declared exceptions: 01-14 and the 02/112 brief edits. This is a local engineering check; X1 proper runs on P17 under the decision-201 card.
- **MG-3628 ruling (research):** passing receipts may clear below-floor velocity cells (decision 128), as a new rule version. Conditions: exact-match receipts only (controller-state cells stay unclearable); a side-by-side over all 1,032 steps posted before the merge; no retroactive credit (history reported as 'would pass under the MG-3628 version'); planted tests.
- **X4 sheets verified by research** (f-programme/X4-sheets/; CHART 2 4d10a833…, CHART 3 f8494133…, diff cfa45f85…).
  - SHA256SUMS passes.
  - The appended block equals FORMAT-v2.md lines 10-30 exactly.
  - system and template are identical; the example differs only in its first line.
  - Treatment = the CHART 2→3 opt-in (3 places) + the FORMAT-v2 additions + MG-3673 item 9.
  - Base = the product's built-in funk-chart2@1 (accepted). X4 measures the format version on the product sheet, not on the 400's legacy guide, and is never pooled with X1/R2.
- **MG-3628 side-by-side** (f-programme/mg3628-t014-side-by-side.md, amendment 006). New rule version: 128-142 ddf3b79d…, chain_revoked 8ab51a76…, velocity_3628 56ce3ec9…. Over 1,032 steps: 0 verdict changes, 0 newly strict, 0 receipts clear (receipts only for titles 019 and 075; 389 cells are controller state). The 8 sound-pending steps are outside the 8 and the 215. Research did not object to the merge. Paper: the receipt route is a mechanism with no clearing evidence so far.
- **Third prospective crossing: 025-s009** (CHART 90.096; a59, P15, in place). Both tools STRICT-PASS, E1 -0.153, guards 0. Margin +0.096, above one span unit.
  - **Change:** octave-only moves of upper backing notes, with the lead untouched. The role term goes 0.912 → 1.0.
  - **Hook:** 0/14 kept, lost upstream in the parent chain, not in this step.
  - **Sound flag:** 4 string notes sit on key 96, the kit's top sounding key.
  - **Research note for the paper:** this is a metric-sensitivity case. The crossing comes entirely from moving backing notes by octaves to satisfy the role/register term. The paper reports it as such: the score rewards register placement, which a single octave move can satisfy without other musical change.
  - **a60** is sweeping octave-role moves over the 23 titles at 89.00-89.33. Its search size is the winner's-curse denominator for any crossing it finds, and is reported with it.
  - Bands: 8 / 3 prospective / 2 split.
- **025-s009 details (Music).**
  - **Denominator:** 9 steps (1 revoked) by a23 5, a34 2, a52 1 and a59 1. Logged candidates: a59 5. The other agents' counts are unknown (lower bounds 5, 2 and 1).
  - **Key 96:** inside the keymap's sounding range [24, 96] with shift 0. The calibration measured strings key 96 at velocity 98 at -29.3 dBFS, so it sounds. The 4 notes' own velocities were not probed; research asks for that in the re-proof.
  - **a60 sweep, pre-declared before any result:** the 23 titles at 89.00-89.33; octave-only backing moves plus lead49 LTK=0 seed sweeps; in place, no gen171. Planned and actually scored candidate counts per title go in a60-new/README.md. Any crossing is reported with that count.
- **MG-3691 review (research, 2026-12-18; f-programme/mg3691-side-by-side.md).**
  - **The design:** a step whose lane note count changed against its immediate parent becomes inconclusive, unless the trace shows a generator op. A new rule version.
  - **Results:** no registered step has a trace, so every label is refused. Over 1,064 steps, 5 verdicts change to inconclusive: 163-s008 and 166-s006 (SPLIT), plus 163-s004, 163-s005 and 051-s004. The 8, the 3 prospective and the 215 are unchanged.
  - **Research's answers:**
    1. The immediate-parent rule is right, if each ancestor was judged under the same rule; otherwise report "ancestor unverified".
    2. Silence-input chart-morph counts only if it is a registered catalogue generator op recorded in the trace.
    3. Merge after the owner rules: default policy refuse post-edit, going forward only, and a follow-up so chart-write/replace record the generator id.
- **MG-3691 conditions applied** (ea5743f84). Ancestors are listed with their rule version. chart-morph silence is a policy editor, not a catalogue generator, so it is not 171 output. The default keeps the attack-count rule. Going forward only, by a cut constant against step.json utc; history shows 0 changes over 1,080 steps, with 5 would-be notes. The follow-up id is allocated in the morning. The merge waits for the owner's 163-s008 answer, and the cut moves to when the rule reaches Music's binaries.
- **a60's pre-declared octave sweep: 0/23 titles crossed** (61 candidates: 52 octave, 9 lead49 seeds; music-work/a60-new/README.md).
  - It went over plan on 094, 037 and 132; the overruns are reported.
  - Best results: 188 at 89.84, 186 at 89.83, 132 at 89.81.
  - The cause given: velocity spans at their floor cap the ceilings near 89.9. The three titles with ceilings above 90 are blocked on role (HD1, no octave room, contour unknown).
  - **Research's reading:** the octave method yields 1 crossing in 31 titles (≥102 candidates). 025-s009 is reported with that combined search, as a winner's-curse-exposed result.
  - **Also reported:** the pre-declared sweep was a null (0/23). The near-90 pool is floor-bound, so further in-place crossings need a velocity-floor relaxation, which is the owner's call. Music has stopped near-90 agents.

**MG-3682, the normative format reference** (docs/mgl/chart.md, f2eacb7b9).
- It has one entry for each of the 50 ids, and core.chart_reference guards it against the parser.
- Five behaviours are documented as the parser behaves:
  - SOUND/PROGRAM have no MIDI effect;
  - funk G on GTL: X and x are loudness letters;
  - an unknown drum word gives unknown_drum;
  - a bad N gives syntax.note, and syntax.exact is never produced;
  - the `+` handling differs before CHART 3.
- **Research's ruling:** document all five and change none of them for CHART 2, to protect reproduction of the 400. An optional CHART 3-only no-effect warning for SOUND/PROGRAM is suggested.
- **For the paper:** PROGRAM/SOUND is a silent translation-fidelity drop.
- **The oracle re-derivation from MG-3682 has started** (decision 230). The 17 previously undefined ids become "reference-derived", so agreement on them is consistency, not independent verification.
- **MG-3682 follow-up:** chart.syntax.exact is marked reserved, never produced. Guide check: no funk guide calls X or x on guitar a mute (all three define them as loudness letters; dead strums are g or h at length 0.3-0.5), so guide and parser agree. The CHART 3-only no_effect warning is on the morning allocation list as optional.
- **X1 plan prepared, nothing sent** (f-programme/X1-plan/, cells 1b3b49fe…). 386 prompts and system texts are byte-equal to what was sent. research-x-plans §5/§11 are corrected to the sent pins. The re-proof leg waits for the MG-3680 harness kind; parity400b 7853e87f was verified. The industrial carrier brief is a dev placeholder, and analysis keys on continuity.brief_sha256; a carrier-independence check was asked for. A decision-201 card is still needed.
- **Oracle re-derived from MG-3682** (oracle repo 4506415..14b27cd; reference sha 03b5856d…).
  - 50 ids: 5 agree, 29 changed, 16 new. Every id is now defined; partial ones are header.key, header.seed, take.order and the control ids.
  - **Independence:** only 4 ids stay "independent (FORMAT docs)". 46 are "reference-derived", so for most ids, oracle agreement is consistency with documented behaviour, not independent verification. The paper must say so plainly.
  - A-xx: most are resolved, with the lead policies kept. A-29..A-40 are new open items.
  - Dev only: selftest 101/0, synthetic sweep 1,012/0. Still no freeze (decision 220).
  - Follow-up running: split the 29 changed ids into "gap filled" and "FORMAT doc contradicted by implementation". The second kind is a guide-vs-parser mismatch for the fidelity claim.
- **Guide vs implementation: 4 contradictions** (oracle 08b4c49, work/mg3682-rederive.md). Of the 29 changed ids, 25 only filled gaps; in 4, the FORMAT docs the model saw say one thing and the reference/parser does another. All four concern timing, length or line order, none pitch:
  1. **pattern.grid:** the docs say a hit plus r dashes rings r+1 steps; the parser gives r+0.85.
  2. **pattern.melody:** the docs give the written length; the parser plays max(0.6×len, len−0.15).
  3. **section.use_flag `over`:** the docs say "replaces"; the parser makes it act only on uses written before it.
  4. **section.derive and LAYER `min=`:** the parser uses L ≥ min−0.4.
  - Borderline: lines under a pattern copy with no BAR line (no dev chart does this).
  - **For the paper:** a documented fidelity gap between what the model is told and what the MIDI contains. Sent to engineering to confirm against the parser.
- **The format gap:** slot-7 confirms the 4 cases (+ copy) against P16 MIDI ticks in f-programme/format-gap-check.md. No CHART 2 or legacy-byte change. X4 stays frozen (research's choice: one treatment per contrast). An accurate-guide-wording experiment becomes a separate candidate for the next round.
- **MG-3684/3685 review:** lead coverage 196/200, with 009/049/070/170 reported unknown and never imputed (OK). Lanes 17/18 accept only triggers 60..104; per-title out-of-range counts asked for (OK). Kontakt RANGE e3f632da vs the album-1 note's 2b5b9ff3: a lane diff and the render-time version are asked for, and the render-time version is pinned if they differ on a used lane. Genre selection is left to MG-3688.
- **Format gap CONFIRMED by engineering** (f-programme/format-gap-check.md; planted dev charts on P16, tpq 480). The reference and the parser agree on all five; the FORMAT docs the model saw are wrong on four:
  - grid hit + 2 dashes = 342 ticks (2.85 steps; the docs say 3);
  - melody lengths 4/2/10 = 462/222/1182 ticks (max(0.6×len, len−0.15));
  - `over` written before its use leaves both sounding;
  - `min=3` copies L ≥ 2.6;
  - a copy with no BAR line adds from bar 1 (the docs are silent).
  - **For the paper (translation fidelity):** the format description the model was given misstates note-length and layering semantics in 4 places. A model following the docs gets systematically shorter notes and unintended doubling. This is now a manuscript item: §results "description-implementation gap", with research's oracle as the discovery method.
- **X1 carrier check:** 186/186 pass (x1-carrier-check.tsv). The prompt and system hashes are independent of the carrier, and continuity.brief_sha256 = the sent brief.
- **X2-X4 plans drafted by engineering, nothing sent** (f-programme/X2-plan, X3-plan, X4-plan). Research's official draws are in MidiGenesis-tmp/research-r/x-draws (x3_draw.py fdf15da1…). The X3 eligible lists (196/113) were recomputed independently and match. Draw 9d489617…, X3 send order fc63b345…, X4 arm order 3ba66f35…: all equal engineering's check values. X4 uses explicit back-to-back pairs; X3 one stream. X2 defaults to 600 charts, with the seed sealed at the oracle freeze (decision 220 holds). Protocol/pin-lock hashes come after the P18 re-pin. Open: the re-called count, 8 vs 9.
- **Industrial render kit (f-programme/industrial-range-check.md).** The renders used **full5**, not full4: lane 18 is Ruby at shift 12, range 48..93. Pinned as industrial-full5.json (MG-3685 amendment 001) and made research's primary kit; full4 is a sensitivity row (34 notes in 11 titles differ). RANGE 2b5b9ff3 equals e3f632da on every lane. Provenance gap: full.py ed95fab5 is named in PINNED.txt but no copy exists. Lane 17: 381/17,823 notes outside 60..104. Lane 18: 165 notes outside the render range at their own octave; a per-title list was asked for, as a report-only fidelity item. The 4 lead-unknown titles are labelled, with n=196.
- **Out-of-render-range lane-18 notes:** 165 in 5 titles: 013 (1), 017 (145), 151 (6), 184 (4), 195 (9). The paper reports the concentration (88% in industrial 017), not a corpus-wide rate. full5 sha is now 20479aa4…, with the provenance-gap wording carried in its sources.

### 2026-12-18 03:50 EST: MG-3683 industrial-v2 calibration review (pre-gate)
- Exclusions: 067 098 114 148 154 192 (pilot candidates). Split seed 3683, 97/97, recomputed by hand. Profile 55657830…, split b4d4d643….
- Check half: v2 median 0.817 (q3 0.944); 32/97 at >= 0.90, 7 at 1.0; v1 had none at 0.90+. Spearman v1/v2 0.48.
- Ruling in advance: 90 is not a target on v2. The gate verdict uses rows below 1.0 at baseline, and the ceiling share is reported per operator. Lead-unknown titles are report-only. The freeze is signed only after C1-C8 on a prototype drop.

### 2026-12-18 ~04:40 EST: Music a61 pre-declared screen (24 funk titles at 88.6-89.0)
- 0 crossed. Velocity is at its floor on all 24. Only 185 screened above 90 (90.09); corrected for motif 0.976 it is about 89.72. 12 candidates, all on 185. 185-s005 banked at 89.378 (provisional, lead/hook replaced; not a crossing).
- Cumulative octave-method record: 55 titles screened or worked, about 114 candidates, 1 crossing (025-s009).
- How the paper counts: 23 of the 24 titles were screened out before any candidate was made. They count in the screen denominator, not as attempts. The nearest ceilings (096 89.99, 071 89.95, 062 89.92) need 1-2 velocity points below a floor lane, so they are receipt-bound (MG-3608) and unproven. No ceiling is stated as a bound.
- Research reads this as in-place headroom at the velocity floor being exhausted for the octave method. Any further crossing depends on the owner's ruling on velocity receipts or relaxation, not on more search.
- Verified music-crossing-denominators.tsv (sha d9834164…), rows 26-80, independently: 114 candidates (a59 41, a60 61, a61 12), 55 distinct titles, 1 crossing (025-s009).
- Banked, non-crossing: 32 steps (a59 12, a60 19, a61 1) across 25 titles (7, 17, 1). Music's "7" and "17" are title counts. The paper uses steps, with the titles in brackets.

### 2026-12-18 ~05:20 EST: industrial-v2 on P18 (6749c5f0e)
- P18 sums checked. midigenesis.exe 599e3459…, studio_core 8672f1a6…. Research's own legacy-reader acceptance (97 check titles) is running; slot-5's run is information only.
- Music's v2 pre-rank: 74/200 at 90+, of which calibrate 40/97, check 32/97, excluded 2/6. Ten titles at 100. The 4 lead-unknown titles have coverage 0.60 (070 at 100, 049 at 90.03), so research's report-only rule stands.
- Pass-mark proposal sent to the PM for the owner: v2 is a guard, not an objective. Relative no-regression floor min(O, 0.726). Titles to work are chosen on non-v2 grounds, and no absolute mark is stated. Provisional until C1-C8.

### 2026-12-18 ~06:40 EST: MG-3683 industrial-v2 gameability gate FAILED; freeze not signed
- Research's legacy-reader acceptance on P18 first: 97/97 equal (12,444 sections), planted edit 96/96.
- Gate: 96 complete check titles x C0-C8 x 3 seeds. Rising share of the 90 titles below 100: C1 19-26% (all stopped by the register guard), C2 13-14% (mostly passing the guard, max +21.8 pts), C8 7-9% (all passing the guard). C0, C3, C4 and C6 are 0. C5 has no verdict and C7 is inconclusive (empty takes need CHART 3).
- Cause: typicality bands reward any move toward the cohort median, so random edits raise the score for a minority. The drivers are stepwise_ratio and role_separation (register only).
- Ruling: not signed. Recommendation A: v2 descriptive and report-only (no pass mark or ranking); the stamp guards bind. Alternative B: revise and re-run as attempt 2 on the same check titles. Report: MidiGenesis-tmp research-r/r7i/gate-report.md (7ca2cae7…).

### 2026-12-18 ~09:30 EST: CHART v1 velocity-range gaming; all 13 counted crossings depend on it
- Owner, verbatim via Music (2026-12-18): "no this sounds like a way to game the metrics and make the metrics better without making the music better, message research to inform them of this gaming and its applicability to the testing for the paper". The owner declined Music's below-floor velocity receipts.
- Mechanism: expression.velocity_range = (P95 - P5)/127 at weight 1/13, and P95 = 127 on 115 of 117 near-90 titles. So lowering a lane's quietest notes by k points adds k x 0.0606 CHART, with nothing else changed. Music's a63 screen (steer-dialogue/music-receipt-map.tsv): 1 point lifts 2 titles over 90, 2 points 5 more, 3 points 7 more. R7 had already shown the opposite end, C3 (pin one lane to 127), gameable on all 5 seeds (66-69.5%).
- Research check (research-r/velterm/velterm.py 2aa2180d, velterm.tsv 7ab5ea4a, scores.json 0a420b4c; pinned v1 scorer 57375d3d; step, immediate parent and O scored, step CHART equal to steps.tsv): each step's velocity-range gain over O is 0.36-1.21 CHART points, and its margin over 90 is 0.0008-0.23. **With velocity_range held at O's value, 0 of 13 reach 90** (8 strict 88.97-89.59; 3 prospective 88.79-89.25; 2 SPLIT 89.09-89.66). In 8 of 13 the widening came in an earlier step (gain over the immediate parent 0). This confirms Codex's round-4 substitution table for the 8, independently, and extends it to all 13.
- Ruling for the paper: the counts stand as recorded under the rules they passed (decision 184, "Keep the 8, flagged"). Each counted crossing is also reported as "velocity-range dependent", beside a second count with velocity_range held at O (0/13). CHART v1 threshold attainment is not claimed as musical improvement. The velocity-range term joins octave moves and the industrial-v2 bands in the paper's gameability section. Any future crossing count is reported with this sensitivity count. Velocity widening is not a listening claim either way.

### 2026-12-18 ~09:42 EST: owner's provisional 0.5 cap on loudness-spread credit; blind A/B set reviewed
- Owner, verbatim via Music (2026-12-18): "0.5 cap plus the REAPER listening check, is that what you would recommend?", then "but what if these changes do actually make the songs sound better?", then "yes, set up the blind listening set".
- **Provisional rule (owner's judgement, not a research finding):** loudness-spread (expression.velocity_range) credit over O is capped at 0.5 CHART until the owner has listened. Research recomputed this from velterm.tsv: CHART - max(0, gain over O - 0.5) >= 90 holds for 076-s008, 103-s006, 137-s025, 169-s004 and 163-s008 (SPLIT), and for no other step. The decision-184 counts and the velocity-at-O count (0/13) are reported beside it.
- Blind set funk/music-work/a64-blind: research checked that all 13 twins have the same notes as their step (lane, start, duration, pitch, channel) and differ only in velocity (104-312 notes each). The key was not opened.
- The owner's listening is informal: a veto or tuning input, never cited as evidence, and no listening claim enters the paper.

### 2026-12-18 ~09:53 EST: owner decisions 235-238 (via PM, verbatim from the lead session's choice dialog)
- **235, MG-3683 industrial v2: "B: revise and retest".** Attempt 2 removes the reward for moves toward the cohort median, and research reruns the C1-C8 gate on the same check titles, with both attempts reported. The rule is unchanged from attempt 1 (rise d > 100/1651 points; each destructive operator raises at most 5% of eligible titles on every seed). Disclosure for the paper: attempt 2 was revised after attempt 1's check-half results were seen, so the check half is no longer an untouched test. A pass is reported as "passed on reused check titles, attempt 2", not as a held-out validation. The industrial pilot waits.
- **237, MG-3691: "Yes, add an allowance"** (research had recommended no). The post-edit allowance limits research gave the lead are below.
- **236:** hook and timing checks are report-only. **238:** MG-1672 and MG-2119 start. Decisions 233 (no velocity receipts) and 234 (the blind loudness A/B) still apply.

**MG-3691 post-edit allowance limits (research, for the owner's decision 237).** The five steps are of two kinds.
- Kind 1, removal only: 163-s004 (9 notes), 163-s005 (2 hi-hats) and 051-s004 (4 EP notes). The lead is untouched.
- Kind 2, the generator gives the rhythm and another tool gives the pitch: 163-s008 and 166-s006. The generator supplies onsets, and the whole line is re-pitched by cellfill. In both, stepwise accounts for 100% of the CHART gain, so the pitch content that moved CHART came from the post-edit.

Limits:
1. **Allowed post-edits:**
   - removing notes;
   - shortening notes (never lengthening), only so held time stays within 1.25x O;
   - re-pitching by a recorded, deterministic tool (command, inputs and seed recorded; a rerun gives the same bytes);
   - velocities copied from existing notes of the same lane.
   Not allowed: moving onsets, adding notes the generator did not produce, or editing lanes the generator did not touch.
2. **Velocity:** the post-edit leaves the song's velocity P5 and P95 unchanged (decision 233, the velocity-range finding).
3. **Guards:** every stamp guard still binds (RG7, HD1, silent-note check, E1 as decided). The step is also reported in the velocity-at-O count.
4. **Gain split:** score the generator's raw output before the post-edit, so that d = generator part + post-edit part. If the raw output was not kept, the split is "not measured".
5. **Label in the paper:**
   - Kind 1: "gen171 + post-edit (remove)".
   - Kind 2: "gen171 + post-edit (re-pitch)".
   - When the post-edit part is half the gain or more, or is not measured, the step is reported as a post-edit result. It is not credited to the generator, and it is never pooled with pure gen171 steps in any generator claim.

### 2026-12-18 ~09:58 EST: owner answers on R2 (research session, direct)
- **Decision 206 reading ("fresh sheet"):** "Original kit, new briefs". The legacy arm uses the 400's sent guide, system text and PROMPT template, with a fresh brief from R2's pool.
- **Smallest sample:** "Raise to 155". The D40->N table floor rises from 120 to 155 (D40 0-14 -> 155; the rest unchanged; maximum 220). Adaptive power at pd .40 rises from 0.779 to 0.801 (research-r2-power-check.md).
- **Budget slack:** "Raise to about $1,700". The R2 cap rises from about 1,550 to about 1,700 USD-eq, giving a margin over the 220-pair point cost (about 1,545). The clamp clause stays as the fallback if a cell's sub-cap still binds. Per-cell sub-caps are to be re-derived from 1,700 when the prereg is pinned.
- Still open for the owner: the API arm's cap and size. The blind loudness A/B is the owner's listening.

### 2026-12-18 ~10:26 EST: blind loudness A/B result: the 0.5 cap stays
- Owner, verbatim via Music: "ok, listening now, i cant hear any difference between them all, some of the songs are good, some are bad".
- Answers: "no difference" on all 15 items (13 pairs and 2 catches). answers.tsv sha256 11e9c687…f2cf1b. Research checked it, and it matches the hash Music sent before unblinding. key.tsv (43c4b5b4…), key2.tsv (96354b16…) and RULE.txt (1911c615…) match research's own pre-listen hashes (research-r/velterm/a64-prelisten-research.sha256). The keys were therefore not changed after the answers were given.
- Under RULE.txt the widened step is preferred in 0 of 13 pairs (9 needed), so **the 0.5 cap on loudness-spread credit stays.** No unblinding is needed for the verdict, because "no difference" carries no direction.
- Reading: this is informal, unblinded-to-design listening by one listener and is not evidence. It is consistent with the velocity-range finding: on loudness-matched renders, the spread widening that carries all 13 crossings over 90 was not audible to the owner. The paper cites no listening, and the gameability case rests on the scorer arithmetic (velterm.tsv) alone.

### 2026-12-18 ~10:41 EST: owner: no credit for loudness spread (replaces the 0.5 cap)
- Owner, research session, verbatim: "yes, give the loudness spread no credit". The owner asked after the blind A/B, which found no difference on 15/15. This is a new rule set after that result; it is not a reading of RULE.txt.
- Rule: a crossing counts only if CHART >= 90 with expression.velocity_range held at O's value. The official count is **0 of 13** (velterm.tsv: 8 strict 88.97-89.59, 3 prospective 88.79-89.25, 2 SPLIT 89.09-89.66). The provisional 0.5 cap (five steps) is withdrawn.
- The decision-184 counts (8 strict, flagged) and the 0.5-cap count stay reported beside it for the record. Future crossings are counted with velocity_range at O.

### 2026-12-18 ~10:58 EST: correction: the funk ledger's "O" is each title's v2, not the 400 original
- Checked on all 200 funk titles: the registered parent O (r7/parents.json source_sha256, the parent of every ledger step) equals source-v2.txt in the MidiGenesis-out run folder, and differs from the 400's source.txt, in 200 of 200.
- So, wherever this log, velterm.tsv, decision 242 and MG-3702 say "O" for funk steps, read "the registered parent O, which is the title's v2". The numbers are unchanged: they were all computed against that registered O. Earlier wording that called it the 400 original is corrected here.
- Quality-metrics pairs (owner: "whether our editing made the song better than where it started"): the 400 original against the best v3 step, labelled orig400 and v3best.
- Open: whether v2 already widened velocity_range over the 400 original (no effect on 0/13).

### 2026-12-18 ~11:00 EST: v2 already widened the loudness spread on all 200 funk titles
- The scorer refuses the 400 originals in suggest ("metadata mismatch at track 0 tick 0"). velocity_range was therefore computed from MIDI with Music's vspan rule (pitched tracks with name prefix > 07; nearest-rank P5/P95; (P95-P5)/127). This matches the scorer exactly on all 13 registered-O (v2) files (research-r/velterm/vr_midi.py 2171d663, vr_midi_lib.py 2e61788c).
- All 200 titles (vr_all200.py f761d6f6, vr-orig400-v2.tsv 6f9ec0dd): v2's spread is wider than the 400 original's in 200/200. In CHART points (weight 1/13) the gain is median +2.18, range +0.67 to +3.45. On the 13 crossing titles it is +1.64 to +2.79 (for example 133: orig P5-P95 39-96, v2 12-115).
- Meaning: the CHART rise from the 400 original to the registered O (about 80) and on to 90 contains about 2 points of loudness spread before any ledger step. Under decision 242 measured against v2, the 13 are already 0/13. Measured against the 400 original they fall further. Reported gains "over the original" (v3best status) include this spread.
- Owner question raised: which baseline "no credit" uses, the registered O (v2) or the 400 original.

### 2026-12-18 11:37 EST MG-3691 rule 5 ruling (research)

A removal-only step with a positive gain is reported as a post-edit result, whatever the earlier step its notes trace to. The earlier generator step keeps the credit for its own gain at its own step. Inheriting its generator part would count it twice and credit the generator with a gain made by deleting its output. The trace is recorded for provenance only. 163-s008 and 166-s006 were examples, not a complete list. On the current data no number moves (no registered step has a trace). Asked by the lead (slot-6 8db8f533d); kept as built.

### 2026-12-18 11:41 EST MG-3702 check and rulings (research)

Engineering built MG-3702 (slot-2 4d762fc31) and checked it on the 13: official 0/13; cap05 5 (076-s008, 103-s006, 137-s025, 163-s008, 169-s004); raw 13; all 13 O values match r7 parents.json (max diff 0.0); scorer 57375d3d…, scores.json 0a420b4c…. This matches the velterm reading. Rulings: the official crossing keeps the goal check's strict ">" (the earlier ">= 90" was loose wording). Without --parents the official block reads "not computed (O not checked)" and never counts as a crossing.

### 2026-12-18 12:22 EST Owner decisions 243-244: informal listening judgement on v3 (research)

- Decision 243, owner verbatim (via the PM): "ive listened to some of the v3 renders, i think the v1 and v2 might be better for sonme of the songs, it feels like we were chasing metrics and killing musical quality, i think we restart a v4 based on v1 that tries to hit the new chart metrics". Decision 244: "Wait for the test": v4 starts only after MG-3707 passes.
- Status: an **informal observation**, unblinded, on an unstated subset of songs. It is not a measured result and is never cited as evidence of quality. It is relevant to the gameability section as a motivating report, alongside the measured findings: velocity-range crediting (0/13 under decision 242), v2 widening velocity on 200/200 titles, and the MG-3683 failure.
- Measurement that addresses it: the blind pairs session (orig400 vs v3best, about 60 pairs, labels hidden) and the 220-item listening set. Disclosure: the owner heard some v3 renders unblinded before the pairs session, and now states an expectation that v3 is sometimes worse. The pairs stay blind on version labels, but this prior is reported with the result.
- v4 is "based on v1", meaning the 400 originals (not the velocity-widened v2), and aims at the new CHART metrics only after the MG-3707 gate passes. Research reviews Music's v4 plan when it arrives.

### 2026-12-18 12:43 EST Decision 245 and v4 baseline (research)

Owner via the PM: "The original 400 (Recommended)". v4 starts from the 400 originals (v1), and its O is v1 (parents-v4.json, sha256 ae3418de…: 165 titles re-exported and note-equal to the original, 35 with no v1 CHART: 31 range-gate failures and 4 that no longer parse). v1 official = raw on all 165 (median 67.09; v2 median 80.10). The v1-to-v2 gap is reported without attribution.

### 2026-12-23 Old program folders deleted (research)

The program folders named above as build-proto-ee3ad3226, build-proto-2aebf11c3 and build-proto-0ce9d6ba8 were deleted on 2026-12-23 at 11:37 EST with 16 other old ones (6.7 GB, engineering's clean-up). No open research item needs them.
Their checksum lists and descriptions are kept in `C:/GIT/MidiGenesis-tmp/disk-cleanup-1223/drops-sums/`. The source is in Git at the commit in each name; a new build of it is not promised to have the same bytes.
