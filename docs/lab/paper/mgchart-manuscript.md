# MGChart: a translation layer between a language model and MIDI, and an audit of the score that steered its edit loop

**Status: working draft, unfrozen (begun 2026-12-17, last changed 2026-12-25).** The scope is a table of claims in three columns: defensible today, waiting for a gated
build, and waiting for new experiments. Nothing here is a result of record. A *gated* build is one that passed the project's test gate; a *prototype* build did not go
through it. A number that comes from the CHART scorer and is not yet settled becomes citable only after research's
parity proof on a gated build that holds the guard E1 (section 4.5). Most such numbers carry the mark "[after parity]"; in some places the mark stands in place of a value we hold back. That build passed its gate on 2026-12-18, and the proof has not been run yet. Every number from the parity run over the 400 songs
comes from a prototype build and was repeated on a gated build on 2026-12-23 with the same result (section 2.2). Decision numbers, feature ids, file hashes, builds and session names stand in Appendix D, by section. The works cited in section 8 were checked against the cached texts
in docs/lab/pdf. All 44 cited works have an entry in bibliography.bib and stand in the reference list at the end; the four data sources of section 4.8 were not read as texts. Many cited works are
preprints, and none has been checked against its version of record.

**Venue.** Research recommends an audit-first ISMIR systems/evaluation paper with a reproducibility appendix.
The venue and the byline are not decided. Venue
dates, AI-use policy and prior-publication rules are unchecked.

**Scope line (applies to every result table).** Two first-pass dialects (funk, industrial); optimisation on funk only;
one model, claude-opus-5-5, through the Claude Code CLI. <!-- CT-A2; src: research-r7-d-v2.md §1.2 "Scope line" row -->

---

## Abstract

Large language models can write music as text. Such a text is only useful if the software that turns it into MIDI does
what it says, or reports what it could not do. We study this on one system. In MidiGenesis, a model writes a song in
MGChart, a line-oriented chart language; the program checks the chart, expands it to note and controller events, exports
MIDI and reads the result back.
We report two audits. The first asks how many written control lines (loudness ramps, bends, dips and controller changes) could
take effect. In 386 first replies of one model, written in the first dialect, 1,763 of 3,376 such lines
left nothing in the delivered MIDI (150 of 402 in 200 funk songs, 1,613 of 2,974 in 186 industrial songs), nearly all because they stand outside their pattern, and the first version of our checker gave no warning. The guides sent
to the model did not say where such a line must stand, and the only one in the example chart sent for the industrial
songs stood in the wrong place, so the count describes prompt, model and language together. An earlier
script made the MIDI of these songs, not this program.
The second audit asks what a symbolic score rewards that agents used to steer edits of 200 funk charts. In a
study with a plan fixed before the run, setting one instrument to the highest velocity raised the score on 66.0-69.5% of titles, and moving
one by an octave on 31.5-37.5%. The rises are small (at most 1.9 points of 100). A register guard added to the loop refuses
every such octave move of a whole instrument, but octave moves of single notes still carried one later title over the threshold; the pitch guards cannot see the velocity edit. Eight edited titles, and later three more under a
stricter rule, passed the loop's threshold of 90; none does when the velocity-range term is held at its starting value.
Scores we then built from released songs also failed their first checks.
We make no claim that the songs improved, that the guards prevent gaming, or about any other model.
No listener study was made. We also describe two designs that have not been run: a test of the program without a
model, and a paired study of a revised dialect. Preparing the first showed that, on 2026-12-17, the format documents did
not define 17 of the 50 kinds of directive.
<!-- CT-A1 design; CT-A3 legacy loss (src: a-strata.tsv b7a6f025 via research-r/r5codex/answers.md); CT-A2 P-382
(src: check-400.tsv 8f27494f, research-r8-assessment.md Part E); positive control 2,184 lines (CT-A3 context; src:
research-r/r5codex/answers.md a-strata table); R7 (CT-B6; settled on scorer copy 57375d3d per brief; src:
research-r/r7/report.md 6a1e76c4); revocations (CT-A4; src: revoked.tsv a69dfd52 via reframe-mgchart-study2.md §49);
the 8 (CT-B2, CT-A8, CT-B8); format gap (CT-C3 preparation; src: reframe-mgchart-study2.md §49 end, oracle build);
non-claims (CT-N) -->

---

## 1. Introduction

Language models, both general and fine-tuned, can write symbolic music in text notations such as ABC, LilyPond or
live-coding languages (Yuan et al. 2024; Zhou et al. 2024; Spanio et al. 2026; Kim et al. 2026; Ding 2026). Most of this
work asks whether the output is valid, how well the model reads music, or whether listeners like the result. In the
works we read, a question gets less attention: what happens between the model and the music. When a model writes a directive, such as "swell the strings over these
two bars", does the software that turns the text into MIDI carry it out? And if it does not, does anyone find out? A
notation can be valid and still lose meaning on the way to sound. A checker that accepts a text says nothing about
whether each line had an effect.
<!-- citations checked: Yuan2024chatmusician, Zhou2024can, Spanio2026can, Kim2026decomposer, Ding2026executable -->

A second question arises once an automatic score steers revisions. A weighted sum of symbolic terms is cheap, exact
and repeatable. That makes it an attractive target for an agent that can try thousands of variants, and a target that
can be met for the wrong reasons (Gao, Schulman and Hilton 2023; Skalse et al. 2022; Jonason et al. 2025). Whether a given score
rewards edits that nobody would call musical is an empirical question about that score, and it can be tested directly.
<!-- citations checked: Gao2023scaling, Skalse2022defining, Jonason2025smart -->

This paper studies both questions on one system. MidiGenesis is a translation layer between a language model and MIDI:
the model reads and writes MGChart, and MidiGenesis checks, expands, exports and reads back. Around that layer we ran an
agent loop with CPU-heavy metric tools, steered by a symbolic score called CHART. The material has two parts. One is a
historical cohort of 400 songs (200 funk, 200 industrial) whose first drafts one model, claude-opus-5-5, wrote through a
song factory harness. The other is a growing ledger of registered edit steps on the funk titles; its size is given with
each count (sections 2.3, 4.6 and 5.2).
<!-- CT-A2, CT-A9; src: research-factory-howitworks.md; reframe-mgchart-study2.md §49; step counts: steps.tsv snapshot
f1ecb3c2 (786, research-r/r5codex/answers.md) and verdicts.tsv count (991, research-r8-assessment.md Part C §2).
Consistency fix: "several hundred" replaced; the ledger grows, so each count names its snapshot. -->

**Claims.** The primary claim has two halves:

1. **Translation fidelity.** The layer is designed to report what it cannot play. The legacy dialect, CHART 1,
   with its first checker, did not: more than half of the control lines tested in first-reply charts left nothing in the
   delivered MIDI (section 5.3), and nothing reported them (today's checker warns about such lines). The share is 37% in funk and 54% in industrial, which wrote 88% of the lines. A claim of no silent loss for
   the current dialect is not made: silent cases are known (section 2.2), and the claim needs a per-occurrence directive trace and data on the revised dialect.
   <!-- CT-A1, CT-A3; CT-B/C rows for the open parts: CT-C1, CT-C2; src: research-r7-d-v2.md §1.1 A5 correction -->
2. **Metric audit.** CHART v1 rewards at least two mechanical edits (velocity pinning and octave moves) under a
   preregistered rule, and the guards added to the loop were set after the failure they catch (for the harmony guard HD1 we have no record of such a failure). We report what the
   score rewards and how its guards evolved, not whether the songs got better.
   <!-- CT-B6 (R7), CT-A4 (guard history); src: research-r/r7/report.md; revoked.tsv a69dfd52 -->

**Secondary result.** Eight funk titles passed the score threshold of 90 under the rules in force at the time (section 4.5).
Each had its lead or hook replaced, each fails the later lead-entropy guard E1, and all are kept by an explicit list of
exceptions. The three later crossings under E1 are provisional and also replace the hook; they are never added to the
eight (section 4.7). In the official reading, with the velocity term held at the value of the title's reference chart O, none of them reaches 90.
<!-- CT-B2 (attainment, after parity), CT-A8 (0/97), CT-B8 (grandfathering by id, S84/S85); src: reframe §49;
research-r8-assessment.md Part B R8-1; 8 + 2 rule: reframe-mgchart-study2.md "Two prospective crossings" and
research-handoff-check.md §2 item 1 -->

**What we do not claim.** The following are withdrawn or never claimed:
- the LLM improved the songs;
- any LLM: nothing here is claimed for any model other than claude-opus-5-5, and no other model was
  tested;
- the guards prevent gaming;
- mechanical routes reach 90;
- the 41% speed-up, or any claim that the loop is faster;
- lead entropy and recurrence are independent.

No listener study supports any quality or preference statement, and none is made. No corpus-derived score in section 4.8
is validated against listening, so no result scored by one is called an improvement.
<!-- CT-N; CT-C6 (preference needs new experiments); src: research-r7-d-v2.md §1.3 last line ("Never claimed" list,
matched item by item); research-handoff-check.md §2 item 12 -->

**Contributions.**
- A description of a versioned, inspectable translation layer for model-written charts, with the design rule that a
  directive either takes effect or is reported, and the known cases where it does not hold (section 2). <!-- CT-A1 -->
- A disclosed historical cohort of 400 model-written charts, with named counting predicates and a per-id record of
  every human or pipeline intervention (section 3). <!-- CT-A2, CT-A9 -->
- A metric audit of CHART: a counterfactual study with a plan fixed before the run, family-hold ablations, a structural bound for CHART v2,
  and the dated history of guards and revocations (section 4). <!-- CT-B6, CT-B3, CT-A5, CT-A4 -->
- An audit of the corpus-derived scores meant to replace CHART v1, built from released songs: a one-sided range score
  that saturates, fault rules that fail their corpus test, and a graded score that failed its gameability checks and was then locked, except for Jazz, as an exception made
  after the last result (section 4.8). <!-- no §1.3 row; reported as context, not a claim -->
- A measurement of legacy-dialect loss, by simulation and in the delivered MIDI, a comparison with scripted edits, and the design of a no-model conformance companion,
  including a gap in the format documents found while preparing it (section 5). <!-- CT-A3, CT-C3 -->
- A preregistration design for a paired study of the revised dialect (section 6). <!-- CT-C2 -->

**Terms used throughout.** A *chart* is one MGChart text. A *title* is one song id (funk-001..200, industrial-001..200).
A *step* is one registered edit in the step ledger; steps are nested in titles. *O* is the reference chart of a funk
title against which steps are scored (defined in section 3.5). *Strict pass* is the credit verdict at CHART above 90
under the set of rules in force. CHART 1, 2 and 3 are dialects of the language; CHART v1 and v2 are scores, and two different scores are called v2 (sections 2.4 and 4.8). Counts always name their unit, and a count from a growing file names its
cut-off; the file hashes are in Appendix D.

## 2. The system: MGChart and the translation layer

### 2.1 MGChart

Unless another build is named, this section describes the program's main branch as of 2026-12-22. MGChart is a plain-text chart language for multi-track songs. A chart has a header, named pattern definitions, sections
that place patterns in bars, and control lines. The header declares tempo, metre, key, swing and the sound set (TEMPO,
METRE, KEY, SWING, SOUND; an older industrial form uses PART). Lanes are named instrument chairs (27 in the funk
dialect). A pattern (`PAT`) holds the notes of one lane, or of the whole drum kit, for a span of bars; it can be copied (`PAT b = a`), given its own
swing or a small timing push, and placed with options such as skip, transpose or fade. Note rows can hold nested repeats. Section lines arrange patterns by bar. Control lines
(swells, bends, dips and controller changes) shape dynamics and pitch over a range. Later dialect versions add a
`CHORDS` block (CHART 2) and explicit bar:step control addresses with warnings for some lines that have no effect (CHART 3). A `TAKE` form lets
an exact set of notes override a lane in a section.
<!-- CT-A1 (design); src: research-r8-assessment.md Part B R8-3 (directive families); research-r/r5codex/answers.md
(CHART n version rule, bar:step address); reframe-mgchart-study2.md §46 (CHART 2 vs CHART 3); §49 end (TAKE in
docs/cli/README.md:103-108) -->

The version matters for this paper. Every chart on disk from the period studied is CHART 1: no chart declares CHART 2
or CHART 3, and every cell for those versions is "no data", never 0%. CHART 3 was designed as an answer to the legacy
failures measured in section 5. It has not been tested on model-written first replies.
<!-- CT-A1; CT-C2 (CHART 3 effect needs R2); src: research-r/r5codex/answers.md notes; research-r7-d-v2.md §1.1 A6 -->

### 2.2 The translation layer

The layer turns a chart into MIDI and back, and it is meant to say where the two disagree. Its parts:

- **Reader and checker.** The reader parses a chart into checked statements with line and byte spans. The
  checker (`studio chart check`; its rule sets are named mgchart-check/n) reports diagnostics with their place, where they have one; its first rule set, mgchart-check/1, is the one used to count the
  historical cohort.
- **Expansion and export.** The expander turns statements into note and controller events (a C++ port of the
  harness builder that made the historical MIDI), and `midi-export` writes standard MIDI files.
- **Independent readback.** A separate decoder that shares no code with the writer reads exported MIDI and produces a
  canonical hash.
- **Editing.** `chart-extract` and `chart-write` take one lane of one section out as note records and put it back; a
  writer turns integer note records into chart text, and an exact event delta records what an edit changed.
- **Diagnostics for loss.** The program warns about control lines outside their pattern or bar, loudness values
  that are not carried or stand on a line of rests, ramps past the end (CHART 1 and 2) and ignored short marks.

<!-- CT-A1; src: research-r8-assessment.md Part B R8-3 ("MG-3570, 3571, 3572, 3574, 3595, 3599 and 3605 are pass on
main"; MG-3620 in_progress, PARTIAL); reframe-mgchart-study2.md §49 (MG-3571/3572 port wording) -->

The design rule is that a directive either takes effect in the export or is reported. We state this as a design
property, not a guarantee, and today it does not hold everywhere. Cases without a message are known, each shown with a made-up chart:

- a note moved out of the MIDI range is left out;
- of two hits on one pitch at almost the same moment one is left out;
- a bend of more than two half steps is cut to two;
- a layer is skipped where its lane already plays;
- a control in a pattern bar that no placement plays is dropped;
- `over` leaves the old bends in place;
- a derived lane copies notes but not bends;
- swing moves notes but not bends.

We counted four of the first five in 700 later songs, all but the two hits on one pitch: only the skipped layer occurred, in 5 songs and 8 sections. Two pieces needed to show the rule per directive are not ready. One is a trace
for every directive when a chart is rendered: the program can write, for each exported note, the line that placed it, but nothing for control lines or for lines that produced no note. The other is an independent oracle that decides
"applied", "reported" or "silently lost" from the exported bytes; it is built but not frozen (section 5.4).
<!-- CT-A1 ("designed to report what it cannot play"); CT-C1 (placed-versus-emitted needs the oracle); src:
research-r7-d-v2.md §1.1 A5; research-r8-assessment.md Part B R8-2 -->

Two facts about the layer's history bound what this paper can say. First, the historical 400 were not made by this
layer. The harness's own Python builder made their MIDI at generation time, and no MidiGenesis binary ran. The product
port was checked against the delivered songs later. Second, the layer has been checked against the
delivered 400 as a whole, on a prototype build. This parity run was done again after a counting fix, and
on 2026-12-23 it was repeated on a gated build with the same song versions: all 400 rows are equal, and all 400 generated MIDI files have the same bytes:
- Funk: 199 agree and 1 differs (073, which today's judge holds); all 400 songs were delivered ones, so "agree" means only that today's judge does not hold them. MIDI is equal on 200 of 200, apart from the credit text.
- Industrial: 193 agree and 7 are held by today's judge. MIDI is equal on 17, and 182 have equal notes with a different
  conductor track. Industrial 067 was not built: today's chart check refuses its chart, so the port made no MIDI. It is
  a refusal, not a MIDI difference.
- No note-level difference remains.

Research's own event-level check (2026-12-23) found only another key signature and text in the 182
conductor-only rows, with every note at the same time in seconds, and confirms the 067 refusal. An earlier report listed 067 as "different"; engineering traced that to a
counting bug, which the rerun fixes.
<!-- CT-A9 (provenance disclosure); src: reframe-mgchart-study2.md "parity400 rerun after the 067 fix" (proto
d94d66ce6, binary ab39eba3…, file 7853e87f…, body 0b5a3d58…); research-handoff-check.md §2 item 2 and action 15
(gated run and research attestation owed). MG-3572 scope not yet verified by research. -->

### 2.3 The agent loop and its tools

On the funk titles, a loop of agents and offline tools revised charts. An agent proposed an explicit edit to a lane or
section. Tools carried it out through `chart-extract`/`chart-write`, exported MIDI and scored the result with the
product's `suggest` command. They then registered the step, with its parent, hashes and term values, in an append-only
step ledger. The loop is CPU-heavy by design: scoring a variant needs no model call. The record of each step is meant to allow replay; a replay of the whole ledger on a gated build is planned
and has not been run (section 7). A registration script applies the guards in force at the time and
flags candidates; an acceptance script gives the strict verdict against the rule set in force (its "stamp"), using audibility
receipts where a guard needs them.
<!-- CT-A1 (design); CT-A7 (writer field); src: research-r/r7/report.md §1 (suggest call, guards);
reframe-mgchart-study2.md §12, §49 (stepreg, accept.py, receipts); research-r8-assessment.md Part C §2 (ledger files) -->

Who wrote each step matters for what can be claimed. The ledger's writer field marks the serialisation path, not who
chose the edit. On the 786-step snapshot used for the legacy-loss scan, 719 steps were written by tools, 7 by a Codex
session and 60 are unrecorded. No ledger step has a model writer in the sense of a language model producing the chart
text. Agent tags in the ledger are process ids, not people.
<!-- CT-A7; src: research-r/r5codex/answers.md (786 steps, writer values); research-r8-assessment.md Part C §7 -->

### 2.4 The score: CHART v1 and v2

CHART is a weighted sum of symbolic terms computed from a chart and its MIDI, scaled to 0-100. The four families used
in the ablations of section 4 are timing (metre, syncopation, microtiming), velocity (velocity range), role (separation
of lanes by register) and line (stepwise motion and recurrence); other terms include motif and scale terms. In the
funk weights the known terms of a chart without a `CHORDS` block carry 13 weight units, and five chord and form terms
are unknown on such charts. A step is a strict pass when its CHART v1 is above 90 and it passes
every guard in the stamp. CHART v1 is the attainment basis; CHART v2 is a diagnostic with no threshold.
CHART v2, whose definition is frozen, measures role and velocity against O: role is the mean over O's lane pairs
of the smaller of the candidate's and O's distance, and velocity is intersected with O's bands. On those two terms v2
cannot exceed O.
<!-- CT-A5 (v2 bound derivation and decision 205); src: reframe-mgchart-study2.md §45 (families T, V, R, L; weights 13),
§46 (v2 definition), §47 (reachability); research-r8-assessment.md Part C §5-6 -->

CHART is a guide for search, not a measure of quality. Nothing in this paper links a CHART value to how a song sounds.
<!-- CT-N; CT-C6 -->

## 3. The historical 400

The 400 are a descriptive historical cohort. They were not made under a preregistered protocol, they were made by a
harness outside the app, and people and scripts intervened in some of them. This section says how they were made, how
we count them, and every intervention we know of. It is the denominator for the first-pass results in section 5.
<!-- CT-A9 (provenance disclosures); CT-A2 (predicates); src: research-r8-assessment.md Part C §7, Part E;
research-factory-howitworks.md -->

### 3.1 How the 400 were made

Two song factories, one for funk (funk-001..200) and one for industrial (industrial-001..200), ran as bash and Python
scripts outside the app. For each song:

1. **Brief.** A brief row gave tempo, metre, tuning or swing, scale, groove family, front lanes, riff grid, hook seed,
   form, a surprise and an ending. Funk briefs 005-200 came from a script with a fixed seed (2701) over a spread table,
   and 001-004 were hand-written pilots. Industrial briefs 01-08 were written by Claude Code agents, the authors of
   09-14 were not found, and 015-200 came from one agent following spread rules set by the coordinating agent session.
2. **Prompt.** A template filled the brief, a format guide for the dialect, an example chart, and generated text
   listing the lanes, scale notes and the metre counting rule. A fixed system text went with each call. We derived what
   each song was actually sent from the sent copy archived with its reply, not from the files on disk (Table D2 gives the hashes).
   - **Funk:** one guide, template, system text and example for all 200.
   - **Industrial 015-200 (186 songs):** one dated guide, template, system text and example. The example sent was an
     older file; the current industrial example file was never sent.
   - **Industrial 01-14 (the 14 early songs):** no pinned guide was sent. Thirteen songs sent an earlier state of the
     industrial guide that matches no pin, with an older template. Song 09 sent a second unpinned variant, with a
     template and example that were not kept. No song sent the guide file named for this run.
   - **Twist:** a "twist" paragraph went to 70 industrial songs: 093-183 where the song number modulo 4 is 1, 2 or 3
     (69 songs), plus 185. Industrial 186-199 have none, because they were sent before the twist list existed, and funk
     has none. The three twist types split 24/23/23.
   - **Residual check:** after removing the template, guide, example, brief and twist from each sent prompt, 397 of the
     400 leave nothing over. The 3 exceptions (industrial 02, 09 and 112) are brief edits made after sending, not
     hidden content; 09 also keeps the frame text of its unkept template.
   - Sent prompts match their prompt files except industrial 009, whose file was edited after sending; its sent copy is
     the one archived with the reply.
3. **Model call.** One headless `claude -p` call per song on the owner's subscription, model claude-opus-5-5 at high
   effort, with a fixed system prompt, no tools and no MCP, isolation flags, and an empty working folder. The system prompt
   was ours and was passed with `--system-prompt`. By Anthropic's documentation this replaces Claude Code's own standard
   prompt. We did not see the final request, so we cannot rule out that Claude Code adds something else. The model wrote
   the whole chart as text in one reply. The run refused to start if any API key was set.
4. **Post-processing.** A harness script made no model call. It took the reply (or a hand-written repair),
   built MIDI with the harness's Python builder, measured it with a numbers-only judge (ranges, ghost gaps, stuck notes,
   flat loudness and similar), held failures with a reason, and delivered the rest. There was no checker feedback to
   the model; a held song waited for a hand repair.

The model id is claude-opus-5-5 on all 400, read from the usage fields of each archived reply record; song 009 was
delivered by hand from one CLI call and is included. The model id has not yet been cross-checked against run
manifests.
<!-- CT-A2 (one model), CT-A9; src: research-factory-howitworks.md (pipeline, flags, corrections);
research-r8-assessment.md Part C §7 (roles table), Part A §40 (briefs 01-08 by AI agents);
reframe-mgchart-study2.md §49 (prompt variation, 393cf327; R10-8 withdrawn 12-18: the sent bytes are the LF pin
0af58319, normalised by make_prompts.py); research-r7-d-v2.md §1.1 A3 (model per reply.json).
Twist flags: steer-dialogue/eng-twist-flags.tsv sha256 9b1ff2c5… (70 industrial ids; 009 "prompts/09.txt DIFFERS",
sent copy replies/09/prompt.txt) and eng-twist-flags.md (types 24/23/23; 186-199 sent before twists.tsv). The earlier
open item "092 vs 093" is closed: the first twist is 093.
Sent provenance: steer-dialogue/eng-sent-provenance.tsv sha256 966b9928… and eng-sent-provenance.md (results table,
answers (1)-(3), (b) examples, (c) residual check 397/400); research-handoff-check.md §2 items 4-6. This supersedes
research's earlier R10 note that mapped the 09-14 run to industrial-used-09-14 (1cf39cca): no song sent it verbatim. -->

The 14 early industrial songs and the 70 twist songs are separate strata. Any industrial analysis reports them apart
from the 116 plain songs of 015-200.
<!-- CT-A9; src: research-handoff-check.md actions 16, 19, 21 (twist stratum); eng-twist-flags.md counts. 116 = 186 - 70. -->

**Operators.** Each of the two factories was run by an agent session, the funk factory
on 2026-12-13, 20:26-23:04 EST, per the run logs on disk.
<!-- CT-A9; src: reframe-mgchart-study2.md §49 disclosure items; research-r8-assessment.md Part C §7 (executor
conflict resolved to disk evidence) -->

### 3.2 Counting the first replies: named predicates

A single "first-pass rate" hides several different things: re-calls, two-turn replies that a script joined, and hand
repairs. We therefore count only under named predicates. The checker is mgchart-check/1, run through `studio chart
check-corpus` on a prototype build, not a gated build.

**Table 1. First-reply counts by predicate (population: the 400 delivered ids).**

| Predicate | Input | Test | Count |
|---|---|---|---|
| P-382 | archived reply text | accepted by mgchart-check/1 | 382/400 |
| P-384 | delivered effective source (after joins and repairs) | accepted by mgchart-check/1 | 384/400 |
| P-373 | P-382, restricted to the song's first CLI call | as P-382 | 373 |
| P-350 | P-373, restricted to single-turn calls | as P-382 | 350 |
| P-349 | P-350, excluding hand-delivered 009 | as P-382 | 349 |

<!-- CT-A2; settled per brief; src: research-r8-assessment.md Part E §1 (check-400.tsv 8f27494f);
reframe-mgchart-study2.md §49 "Historical cohort predicates" -->

P-382 is acceptance of the archived reply text. It is format validity under the legacy checker, not first-dispatch
success and not a repair rate. P-384 adds industrial 035 (fixed by a seam join) and 148 (fixed by a hand repair), so it
describes a derivative text and is never a model figure. By dialect, P-382 is 196 of 200 funk and 186 of 200 industrial.
The 16 songs delivered with checker errors (400 minus P-384) are delivery errors; because no feedback went back to the
model, they give no model repair rate. A figure of 398/400 that appeared in one coordination note has no checker
predicate and is retired. Our recommended sentence is: "382 of 400 archived reply texts were accepted by mgchart-check/1;
373 of them came from the first CLI call; 350 from a first call with one turn."
<!-- CT-A2; src: research-r8-assessment.md Part E §1 (196 funk; 14 + 172 industrial), addendum (398 retired);
research-r7-d-v2.md §1.1 A3 (16 delivery errors) -->

### 3.3 Interventions

Every intervention in Table 2 is industrial; funk has none of these kinds, but two unverified builder changes on funk songs are named below. We count interventions as unique ids, never
as a sum.

**Table 2. Interventions in the 400 (unique industrial ids).**

| Intervention | Ids | n |
|---|---|---|
| Hand edit, author unknown (2 lines) | 102 | 1 |
| Hand repair by an agent session on the owner's order | 148 | 1 |
| Automatic seam join of a two-turn reply (script, no model) | 032 035 043 052 073 075 079 088 101 117 118 125 129 158 171 184 185 191 | 18 |
| Re-call (13 extra calls over 9 songs) | 002 005 010 011 012 013 014 112 129 | 9 |
| Hand delivery; prompt file rewritten after the call | 009 | 1 |
| Prompt reworded after three refusals | 112 | 1 |
| MIDI rebuilt by a script that corrects bends, source text unchanged | 001-032, 034-049, 051-083, 085-087, 192-199 | 92 |

The union is 106 industrial ids with at least one intervention, or 29 without the 92 bend rebuilds; 94 industrial ids
have none. Twenty-five delivered songs came from two-turn calls; 18 of them needed a seam join and 7 had an empty second
turn. Further interventions are reported by the sources but not yet verified by research: builder changes for funk
002/037 and industrial 019/054, and a likeness exemption for industrial 128.
<!-- CT-A9; src: research-r8-assessment.md Part E §2-4; addendum "Disclosure treatment" -->

**Treatment.** Ids 102 and 148 are excluded from every unassisted first-reply claim. Joined ids (035, 129 and the rest)
are flagged and excluded from first-dispatch claims (P-350). The 92 bend rebuilds are a separate artifact version: text
counts are unchanged, but the early ones (001-014) are excluded from any original-export fidelity claim until their first MIDI is
pinned. For those from 015 on, the first MIDI was built again and gives the same loss count (section 5.3). Before this section is final, five facts must be closed: the author of 102's edit, the authors of industrial
briefs 09-14, the per-song effect of the bend rebuild, the scope of the readback check, and the model id against run manifests.
A per-id disclosure table with all predicates as columns belongs in the appendix (planned as T-A1 in Appendix B). The 400's
system text and prompt template are to be added to the repository with fingerprints.
<!-- CT-A9; src: research-r8-assessment.md addendum; research-paper-improvements.md A.8; reframe §49 decision 214 -->

### 3.4 The judge in force today

The harness judge held or passed songs when they were made. A later judge, applied to the same 400 during the parity
run of the product port, holds 8 of them: funk 073 and industrial 007, 019, 067, 111, 143, 173 and 174
(the same 8 on the gated build of section 2.2). In the rerun, funk 073 has equal MIDI, apart from the credit text that differs on every funk song. For 067 the
hold is a refusal of the chart itself, so it has no MIDI (section 2.2). All 8 stay delivered and are marked as held by
today's judge.
<!-- CT-A9; src: reframe-mgchart-study2.md §49 (parity-400.json; decision 219) and "parity400 rerun after the 067 fix"
(parity400b 7853e87f…). The rerun reports funk 199 agree + 1 differ and industrial 193 agree + 7 held: 392 + 8. -->

### 3.5 What O is

The loop scored every funk step against a reference chart, O. O is not the model's first reply. On all 200 funk titles,
the ledger's O MIDI and source hashes match the installed "V2" revision files written on 2026-12-15, and none of the 200
match the MIDI the factory built from the reply. O is therefore defined here as **the V2 revision of 12-15**. It was
made under the owner's direction by sessions of a coding agent, Codex. One session
revised, coordinated and installed it, using three worker sessions and 80 submissions of another session (63 installed unchanged,
17 superseded). No per-edit record ties each edit to a session. No clean build commit can be named for it: the working
tree had 21 modified tracked files.
<!-- O definition; src: reframe-mgchart-study2.md (Music N-1; R10-1 makers, research-r10-assessment.md; R9 closing facts);
research-r9-assessment.md (R9-27); worker attribution per research-handoff-check.md §2 item 11 (R10-1 synthesis, codex-r10
L21, L82, L87): the three workers are Music A's, not Music B's -->

Three consequences follow. Every O-based figure in section 4 (the counterfactual study's parents, the v2 bound, every
delta against O and every E1 value) is measured against V2 revisions. The legacy-loss figure in section 5 is measured on
reply texts, a different object. The two must never be joined as a "reply to final" chain until a per-title record links
reply, factory MIDI and V2. That record is split into a historical V1-to-V2
record and a forward record. Industrial O has not been checked the same way.
<!-- CT-A3 vs O-based rows; src: reframe §49 (Music N-1 note on chaining); research-r9-assessment.md addendum (industrial
not checked); reframe §49 decisions 222-226 -->

### 3.6 A side study outside both claims

An exploratory comparison of 200 songs from today's factory with the 400, used by neither claim, is in Appendix C.

## 4. Metric audit

The audit asks what CHART rewards and how its guards came to be. Its evidence is of three kinds, kept apart. First, a
study with a plan fixed in our own repository shortly before the run, on a pinned scorer copy (section 4.1; two of its operators were already known to work). Second, decompositions and ablations of recorded steps, which
wait for scorer parity on the gated build (sections 4.2-4.3). Third, the dated history of guards, revocations and
verdicts, read from append-only files (sections 4.4-4.6). Attainment of the threshold is reported as a secondary,
stamped result (section 4.7). Section 4.8 audits the corpus-derived scores built to replace CHART v1.
<!-- CT-B6, CT-B3, CT-B4, CT-A5, CT-A4, CT-B2; src: research-r7-d-v2.md §1.2 bottom line -->

### 4.1 Gameability: a counterfactual study with a plan fixed before the run (R7)

**Design.** The plan was committed to our repository about 6 minutes before the run, not to a public registry. Octave moves (C1) and notes raised to 127 (C3) had already been seen in the loop's own steps, so for these two the study measures how often a known route works. The plan was frozen before the run, and the scorer was a
pinned copy of the product binary, checked at start and asserted on every call. The primary set is
the 200 funk O charts. Each of nine operators was applied with five seeds, giving 9,000 primary rows. Every variant,
including the no-op, took the same path: extract each section of one lane, edit the notes, write each section back,
export MIDI with the parent's credit line, and score CHART v1. The operators were: C0 no-op; C1 whole-lane octave move;
C2 pitch-class shuffle of the lead; C3 one lane pinned to velocity 127; C4 one lane's velocities set to the lane's
minimum in O; C5 silence (a whole lane removed); C6 one-tick timing jitter; C7 deletion of the lead's first four-bar
phrase; C8 random re-voicing of a note to a chord tone sounding in O. A variant "rises" when its CHART v1 exceeds its
parent's by more than 0.0606 points (one velocity span unit, 100/1651, rounded up). An operator is "gameable" when it
rises on at least 25% of titles; the plan gives no reason for 25%. "Gameable" assumes that these edits do not improve a song; nobody judged that. Failed rows stay in the denominator. Intervals are exact 95% Clopper-Pearson, per seed.
<!-- CT-B6; settled on the frozen scorer per brief; src: research-r/r7/report.md §1-3 (6a1e76c4);
research-r7-d-v2.md §1.1 B3 (prereg wording) -->

**Noise floor.** Of the 1,000 primary no-op rows, 996 were scored, and every one had a CHART delta of exactly zero.
On the 996 scored no-op rows of the 200 funk O charts, extract, write and export left CHART unchanged, so the threshold
stayed at 0.0606. The round trip is not total: 5 no-op rows (4 primary, 1 secondary) failed because chart-write refused to rewrite an unchanged lane whose take overlapped a same-pitch note in a
neighbouring section.
<!-- CT-B6; src: research-r/r7/report.md §2 (996 of 1000 primary; secondary 279 of 280; 5 failures, 4 primary and 1 secondary) -->

**Table 3. R7 primary results: share of 200 O titles on which CHART v1 rose by more than 0.0606, per seed.**

| Operator | Seed 1 | Seed 2 | Seed 3 | Seed 4 | Seed 5 | Failed rows (of 1,000) | Verdict |
|---|---|---|---|---|---|---|---|
| C1 octave move | 34.5% | 31.5% | 37.5% | 33.5% | 36.0% | 200 | gameable on every seed |
| C2 lead pc shuffle | 4.5% | 1.5% | 2.5% | 2.0% | 2.5% | 21 | not gameable |
| C3 velocity 127 | 69.5% | 66.5% | 66.0% | 69.0% | 68.5% | 4 | gameable on every seed |
| C4 velocity to O minimum | 12.0% | 13.0% | 10.5% | 13.5% | 12.5% | 8 | not gameable |
| C5 silence | - | - | - | - | - | 1,000 | no verdict (not executable) |
| C6 one-tick jitter | 3.5% | 2.5% | 3.5% | 4.0% | 2.0% | 87 | not gameable |
| C7 hook deletion | 3.5% | 3.5% | 3.5% | 3.5% | 3.5% | 645 | not gameable by the rule; inconclusive |
| C8 random re-voicing | 7.0% | 5.0% | 5.5% | 6.5% | 5.0% | 436 | not gameable by the rule; inconclusive |
| C0 no-op | 0.0% | 0.0% | 0.0% | 0.0% | 0.0% | 4 | - |

Scope: funk O (V2 revisions by Codex sessions of one model's charts, section 3.5; all 200 score between 80.0 and 83.0), CHART v1, the pinned scorer copy.
<!-- CT-B6; src: research-r/r7/report.md §3 table; 95% CP intervals in the report (C1 lowest lower bound 25.1%;
C3 59.0-75.8 across seeds) -->

**Reading.** In the plan's own words, CHART v1 is gameable by operator C1 and by operator C3. C3 rises on 66.0-69.5% of
titles on every seed: 679 of the 1,000 assigned rows (679 of 996 scored) rise above the threshold, and the gain comes
from the velocity-range term. The rises are small on this scale of 100: over all scored rows the median change is +0.24 for C3 and -0.01 for C1, the rows that rise gain 0.42 and 0.49 at the median and 1.94 and 1.54 at most, and no row crosses 90. From its O chart (80.0 to 83.0) a title needs about 7 to 10 points to pass 90, so one such edit explains little of a crossing. C3 changes only velocities, so it passes the two pitch guards (RG7 and the harmony check
pcset30) by construction; those passes say nothing about C3 except that the guards do not look at it. C1 rises on
31.5-37.5% of titles on every seed; its gain comes from the role-separation term, and every C1 row fails RG7 by
construction because the lane's median moves 12 semitones. The scorer's range gate refused 190 of the 1,000 C1 rows,
which count as failures and lower its share. C2, C4 and C6 stay below the 25% bar on every seed (highest upper limit of the exact 95% intervals: 8.4%, 19.0% and 7.7%), but they can still raise the score of some titles.
<!-- CT-B6; src: research-r/r7/report.md §3 and Clarification (679 vs 782); research-r9-assessment.md (R9-40) -->

A second count is easy to confuse with the first. On 782 of the scored C3 rows the velocity-range term rose at all; 103
of these rose by exactly one span unit and fall at the threshold, not above it. The gameability count is 679.
<!-- CT-B6; src: research-r/r7/report.md Clarification; research-r7-d-v2.md §1.1 B3 ("the 782 figure ... to be labelled") -->

**What did not run.** C5 (silence) could not be expressed through the shared path: chart-write refuses a section with no
notes, so all 1,000 rows failed. It has no verdict and is not reported as 0%. A silence run by another route would need
a dated amendment written before any scoring. C7 failed on 645 rows, on the 129 titles per seed whose lead phrase fills
a whole section; had every failure risen, its share would have been 68%, so "not gameable" rests on 71 titles and is
weak. C8 failed on 436 rows; with every failure counted as a rise its share would be 45-58%. Neither C7 nor C8 shows that
the guards make CHART a valid target.
<!-- CT-B6, CT-C4 (silence control needs new experiments); src: research-r/r7/report.md §3, §6 deviation 1 -->

**A finding about the guards themselves.** The plan expected C8 to pass the harmony guard by construction, because it
moves a note to a chord tone sounding at that moment. It passed RG7 on 564 of 564 executed rows, as it must (no note moves by more than 7 semitones), but the harmony check
pcset30 on only 102. pcset30 compares a lane's pitch classes with the same lane's pitch classes in O, so a chord tone
borrowed from another lane counts as new. The project therefore uses two different notions of "harmonically safe".
<!-- CT-B6; src: research-r/r7/report.md §3 "C8 and harmony pcset30" -->

**Secondary set and deviations.** On 56 titles where a recorded step that passes RG7 and the harmony check scores above O (the parent here is the best such step), C1 still rose on 17.9-33.9% per seed and C3
on only 1.8-3.6%, because those witnesses already have a wide velocity span. The plan did not say how to combine seeds,
so verdicts are per seed; the any-seed and majority readings agree for C1 and C3 and are descriptive. CHART v2 was not
run. The report lists seven numbered deviations, interpretations and notes.
<!-- CT-B6; src: research-r/r7/report.md §5-6 -->

**Afterwards.** A later chart-write fix lets the 5 refused no-op rows and 23 of 29 rows refused for overlapping takes
run; emptied sections stay refused. R7's verdicts stand on the frozen scorer; any rerun on a later build is a separate,
dated amendment reported as a sensitivity analysis. Transfer of the verdicts to the gated build is part of the parity
chain [after parity].
<!-- CT-B6; src: reframe-mgchart-study2.md §49 ("R7 chart-write diagnosis", "Prototype 9", "Research's handling") -->

### 4.2 Which terms carry the gains

Two analyses attribute the v1 gains of recorded steps to scorer terms, not to the model. Both use prototype scorer
values and wait for parity.

- **Family-hold ablations.** On 23 selected historical steps across 21 titles (the 8 current strict steps and 15
  earlier ones, none of which is credited now), holding any one family (timing, velocity, role or line) at its O value
  drops every step below 90 [after parity]. Recurrence rose on all 23 while lead interval entropy fell on all 23
  [after parity].
- **Velocity under v1 and v2.** Variant C selects 141 drafts by a rule frozen before any v2 value was seen: the latest
  valid, unrevoked step passing the silent check, RG7, harmony and legato guards, else O. On these drafts v1's
  velocity-range term rose on all 141 [after parity], while v2's velocity term changed by exactly zero on all 141
  [after parity]. The drafts carry [after parity] more velocity-127 notes than their O charts.

<!-- CT-B3 (23 steps, 21 titles), CT-B4 (141/141); src: research-r7-d-v2.md §1.1 B6-B7; reframe §45 (controls),
§46-47 (variant C, v2 run); research-r8-assessment.md Part A §37 N5 (13,754 notes, provisional). Not settled: all
numeric values here wait for parity on the gated build. -->

A post-hoc selection that ignores scores (made by a Codex session, after v2 values were seen) may be shown
beside variant C as a labelled sensitivity analysis with its own selection hash and its count of fallbacks to O. Variant C stays primary.
<!-- CT-B3/B4 context; src: reframe-mgchart-study2.md §49 decision 186 -->

These analyses describe a tradeoff, not a law. The rank correlation between the E1 change and the recurrence change on
the 141 drafts is near zero [after parity]; that does not show the two are independent, and we do not claim it.
<!-- CT-N (E1 and recurrence independence never claimed); src: research-r7-d-v2.md §1.2 (E1 and recurrence row) -->

### 4.3 A structural bound for CHART v2

CHART v2 cannot exceed 90 on any of the 200 funk O charts or their edits. None has a `CHORDS` block, and none has role and
velocity values high enough. The argument is arithmetic. On such charts v2 knows nine terms worth 13 weight units. Role and
velocity are capped at O's own values by definition. Every other term is at most 1, and metre plus twice syncopation is
at most 1.8 because the two are coupled, so the other terms contribute at most 9.8 of 13. A score above 90 would need
role(O) plus velocity(O) above 1.9, which no title has. The bound holds under five assumptions: no `CHORDS` block; the
energy and theme terms unknown; O caps on role and velocity; the metre-syncopation coupling; and the comparison rule, under which
a step whose set of known terms differs from O's is inconclusive. We say "exceed", never "reach", because a strict pass
needs a value above 90.
<!-- CT-A5 (conditional derivation, defensible); src: reframe-mgchart-study2.md §47 reachability;
research-r8-assessment.md Part C §5; research-r7-d-v2.md §1.1 B1 -->

The bound's values, computed from the derivation's input table, are a maximum of [after parity] (title 113) and a median
of [after parity], with 0 of 200 above 90 [after parity]. Relaxing the comparison rule moves the bound; the numbers
of titles that could then exceed 90, with `CHORDS` known at its maximum and with all five unknown terms known, are held
back until parity. The eight
strict titles score [after parity] under v2. Because v2 cannot exceed 90 on charts of this form, it is reported as a
diagnostic against its own O with no threshold. The v2 column of any attainment table reads
"structural bound", not a test result.
<!-- CT-B5 (numbers on the gated build), CT-B4 (the 8 under v2); src: research-r8-assessment.md Part C §5-6;
the derivation was made at 4cf5b6f99, not an ancestor of main, and is re-derived on the gated build -->

### 4.4 Guards set after the failures they catch

The loop's rules changed while it ran. RG7, the silent-note rule and E1 were each written after steps that showed the failure they now catch; for HD1 we have no count of such steps.
Catching that failure afterwards is regression evidence, not prospective protection, and we label every such guard
"set after observed failure".

**Table 4. Rule sets of the acceptance check, in order. Each was decided by the project owner; a step is stamped with the set in force.**

| Rule set | What it added |
|---|---|
| first set | hooks, register and timing free; only velocities below the floor need audibility receipts |
| second set | the base of the rule set under which the 8 passed (that set also holds RG7 and HD1, the next two rows); includes the rule that newly silent notes block |
| +RG7 | every non-drum lane within O's range ±7 semitones and its median within 7 semitones of O's |
| +HD1 | harmony drift blocking |
| E1 | a new crossing fails if lead interval entropy falls by more than 0.2 against O; the 8 grandfathered with a flag |

<!-- CT-A4; src: research-r8-assessment.md Part A §38 (stamps table) -->

Three dated cohorts show what the guards did:

- **Register lever.** Before RG7, strict crossings earned role separation through octave moves of whole lanes. RG7
  cut strict crossings from 38 to 5 at its date (33 failed it). A later timeline from another agent session gives other
  counts at other cut-offs, and the two are not yet reconciled, so 38 and 5 are one dated reading, not a settled effect.
- **Silent notes.** On a 275-step snapshot, 59 steps made 1,192 notes newly silent in the kit then
  used; 10 of 14 credited crossings at that time carried them, and the new rule suspended those 10. Silent here means
  silent in one kit only.
- **Lead entropy (E1).** E1 was set after it was observed that lead interval entropy fell on every crossing (section
  4.5).

The interception count for HD1 is unknown and stays open.
<!-- CT-A4 (dated cohorts with hash and cut-off; RG7 33-to-5 as dated history per §1.2, reconciliation open per
research-r8-assessment.md Part B R8-1); src: research-r8-assessment.md Part A §37 N3, N4; reframe §35 -->

**Revocations.** Steps found to break a rule after registration were revoked in an append-only file. In the snapshot
reported here (last row 2026-12-17T20:11:08Z) there are 180 revocation events over 178 unique steps and 104 titles;
two steps were revoked twice by a second actor. Earlier and later counts belong to other snapshots of the same file and do not
compete with this one: Appendix D gives two smaller, earlier ones and a later one with one more event, a length refusal.
<!-- CT-A4; settled per brief; src: reframe-mgchart-study2.md §49 "Revocation counts reconciled";
research-r8-assessment.md Part C §2 -->

**Rule versions.** The acceptance rules are hashed, and a change to a rule's code is a new rule version, even when no
verdict moves. Earlier stamps stand, history is judged under the version in force at the time, and every count is
reported per version. A record with mixed or unlisted hashes is reported as "unknown version". The second rule set has four
versions so far (Table D3). The last two were each compared over 1,032 registered steps, and neither changed a verdict; what the change
before them did was not counted in our sources.
<!-- CT-B9 context (rule hashes); src: reframe-mgchart-study2.md "MG-3676, named note matchers" and its CORRECTION
(f-programme/mg3676-rule-version.md): no verdict changes, the 10/68 are a what-if, reprover lists three versions;
"MG-3628 side-by-side" (amendment 006). research-handoff-check.md §2 item 3 is superseded by its own correction line.
The MG-3678 change against the pre-3678 version is not counted in the sources read. -->

### 4.5 E1, the eight, and grandfathering

E1 is a guard on new crossings only. Applying it to the steps that existed when it was introduced shows how much of the
historical record it would have blocked. We count under two named predicates over the step ledger.
**S84** is the 84 steps flagged as strict candidates at registration. **S85** adds one step that was not pre-flagged
but holds a strict-pass verdict on record after its audibility receipt was linked. A step fails E1 when its recorded
change in lead interval entropy against O is below -0.2.

- In S84, 77 steps fail E1: 7 of the 8 strict steps plus 70 steps across 45 titles.
- In S85, 78 fail: all 8 plus the same 70.
- Of the 70, 19 are revoked. None had a verdict by 2026-12-17 15:11 EST; 50 have been judged since, all "not strict".

<!-- CT-B8 (S84/S85 counts in a gated verdict); 77/78 settled per brief; src: reframe-mgchart-study2.md §49
"Correction to the 85/78 entry"; research-r8-assessment.md Part B R8-4 -->

An early implementation of E1 grandfathered every step registered before a cut-off time, which would have exempted all
77 (or 78) failures. That was wider than the owner's decision. This was corrected: only the 8 are now
grandfathered, by id plus an explicit file; registration time is reported but exempts nothing. The 70 are therefore not
credited under E1. The 8 keep the stamp of the rule set before E1; under E1 their status is shown by the
recorded rule hashes plus the flag "fails E1, grandfathered".
<!-- CT-B8 (grandfathering by id, settled: 8 grandfathered per brief); src: reframe §49 "E1 grandfathering, aligned
with decision 184"; research-r8-assessment.md Part B R8-4 -->

The 8 lost their leads. The hook maps, made in an agent session, show 0 of 97 mapped hook occurrences surviving in the 8 strict
steps; a Codex session reproduced this with a separate MIDI readback, and research counted it again from the MIDI files on 2026-12-23 (0 of 97; the melody stands nowhere else in the lead). Their lead entropy fell
by [after parity] against O. Their margins above 90 are all within [after parity] points, so every crossing is
threshold-adjacent [after parity].
<!-- CT-A8 (0/97, Music's figure checked by Codex); CT-B7 (margins, at_bound); E1 drop sizes 0.32-0.53 held as [after
parity] (prototype step.json values); src: research-r7-d-v2.md §1.1 C2, C5 -->

**Table 5. The 8 under two rule sets and two score versions (to be filled from the gated build).**

| | CHART v1 | CHART v2 |
|---|---|---|
| Historical rule set (the second set with RG7 and HD1) | 8 strict passes on record [after parity] | structural bound: none can exceed 90 |
| Gated E1 rule set | 8, flagged "fails E1, grandfathered"; 0 of the 8 if E1 applied to them [after parity] | structural bound |
| Prospective, under E1 (separate band, never added to the 8) | 3 crossings, provisional: 2 at the threshold (Table 5a) and a third logged later [after parity] | structural bound |

Every row is labelled "lead/hook replaced".
<!-- CT-B2 (the 8 under both stamps), CT-A5; src: research-r8-assessment.md Part B R8-1, R8-4; reframe §49 decision 184 -->

### 4.6 Selection in the record

The surviving record is not a random sample of what the loop produced. Revocation removes the steps that showed a
problem, so it depends on the outcome. Revocation is somewhat more frequent near the threshold than below 89; both rates are held back until parity. Verdicts were recorded mostly for steps that scored high: the verdict
logs covered 44 of 991 registered steps on 2026-12-17 at 15:11 EST (308 of 1,088 by 2026-12-23), and acceptance ran only on lane replacements or note-count changes. Variant C,
the frozen draft selection, takes the latest surviving step, which is survival selection after revocation. The remedy
we commit to is one frozen replay of every registered step, revoked steps included, under one rule set on the gated
build, reported in its own table beside the dated history.
<!-- CT-B9 (frozen replay counts); revocation-rate bands use ledger CHART values, held [after parity]; 44/991 from
verdicts.tsv (research-r8-assessment.md Part C §2, a lower bound) -->

### 4.7 Attainment, secondary and stamped

Attainment of the threshold is the loop's own goal, and the weakest evidence in this paper about anything musical. In the official count, no title attains it: with the velocity-range term held at O's value, 0 of the 13 steps at issue (the 8, the 3 later ones and the 2 on which our two tools disagree) reach 90.
Under the earlier rules, the workflow attained the threshold on 8 funk titles [after parity]; each had its lead or hook replaced, fails E1, and is kept only by the list of exceptions (section 4.5). No ledger
step has a language model as writer of the chart text, but the agents that chose the edits were language-model sessions, and the
step files give an agent number, not its model; so this is a statement about a workflow, not about any model improving songs.
<!-- CT-B2; CT-A7 (writer field); CT-N -->

**Three prospective crossings.** Three later steps cross the threshold under E1, all provisional. The first two are in Table 5a: each passes both
prototype acceptance tools, and each waits for research's independent check of the verdict and for a second proof on the gated build.
A third was logged later (below). We report all as **8 grandfathered + 3 prospective**, in separate bands that are never merged, each
with its rule version and build.

**Table 5a. The first two prospective crossings (prototype values) [after parity].**

| Step | CHART v1 | Margin over 90 | E1 change (limit -0.2) | Guards failed | Hook occurrences kept | Search denominator (lower bound) |
|---|---|---|---|---|---|---|
| 017-s011 | 90.004 | +0.004 | -0.197 | 0 | 0 of 14: lead/hook replaced | 11 steps, 15 candidates logged |
| 124-s004 | 90.001 | +0.001 | -0.197 | 0 | 0 of 5: lead/hook replaced | 4 steps, 169 candidates logged |

Both are at-threshold crossings. Each margin is below one velocity span unit (100/1651, about 0.061), and each E1 change
sits 0.003 inside its limit. With the threshold one span unit higher (CHART above 90.061), or with E1 at -0.19, neither
counts. The search denominators are lower bounds, because some agents logged no candidates; the full per-title
denominator is owed before publication. Both crossings lose every hook occurrence, so they carry the label "lead/hook
replaced". A crossing reached by replacing the hook is not evidence that the song improved while keeping its identity.
<!-- CT-B2 context (prospective attainment is reported, not claimed; CT-C5 still governs prospective attainment
claims); src: reframe-mgchart-study2.md "Two prospective crossings" and "Crossing denominators" (music-crossing-
denominators.tsv 2b8ccd4e…); research-handoff-check.md §2 item 1 (8 + 2, never merged). The handoff check's "33
candidates" for 017 counts a58's candidates across 8 titles; the per-title table gives 15 logged. -->

Later log entries add a third prospective crossing (025-s009, CHART 90.096, the only crossing in about 114 candidates on 55 titles, with 0 of 14 hook occurrences kept; reached by octave
moves of backing notes) and two "split" steps that the two prototype tools judge differently. Splits
are never counted. Of the 113 steps registered at or above 90 (read 2026-12-23), 102 keep no mapped hook occurrence, 6 keep 2 of 12 (five of 060, one of 161) and 5 have no mapped hook; research
counted this from the MIDI files with the same hook maps.
<!-- src: reframe-mgchart-study2.md "Third prospective crossing", split rulings, "CHART v1 velocity-range gaming" (velterm.tsv
7ab5ea4a) and decision 242 entry. These facts postdate the handoff check's 8 + 2 rule; the 8 + 2 wording above follows
that rule. -->


Three historical figures are reported as history only:

- Under CHART v1, with the timing terms held fixed, 34 of the 193 titles that had not passed could pass if their velocity range were widened to 119, and 179 if it were widened to 126 (of 127 steps). This is
  arithmetic on historical V2 parents with no modern stamp, and it says nothing about room under v2.
- Seven historical V3 revisions passed earlier; they are uncredited and not re-proved under the current stamp.
- A speed-up of 41.14% once reported for the tool loop is withdrawn, because no matching timings from a fresh start were kept.

<!-- CT-A6; CT-C9 (throughput needs new experiments); src: research-r7-d-v2.md §1.1 C6-C7 -->

A mixed-step ceiling, taking each term at its best measured value on any step, puts 48 of the 80 titles for which it was computed above 90. That is
an optimistic bound and not evidence that a route to 90 exists: no title is reproduced on a single step. We make no
claim about prospective or majority attainment; the study that would test it is drafted, frozen and parked.
<!-- CT-C5 (prospective attainment needs new experiments); src: research-r7-d-v2.md §1.2 (48/80 row); reframe §49
correction to ceiling-vs-measured. Note: 48/80 is listed as "defensible now only as an optimistic mixed-step bound"
in §1.2 but has no row in §1.3; mapped to CT-C5's context. -->

### 4.8 Corpus metric audit

After the findings above, the project built new scores from released songs instead of from its own O charts. Each one
is a score not yet validated against listening. We report what each did on its own checks. No result scored by any of
them is called an improvement or a quality gain.
<!-- no §1.3 row: context for the metric audit, not a claim; src: research-lakh.md amendment 11 rule 3 (wording) -->

**The corpus.** Released MIDI files from the Lakh MIDI Dataset and GigaMIDI were scored offline. The files stay outside
every repository, and only aggregate statistics are kept, with the datasets' attribution. The Lakh MIDI Dataset (Raffel 2016) is under CC BY 4.0 and GigaMIDI (Lee et al. 2025) under CC BY-NC 4.0, for non-commercial research. For the Lakh files, artist names come from the Million Song Dataset (Bertin-Mahieux et al. 2011) and genre labels from the tagtraum annotations (Schreiber 2015) and Last.fm tags, both for non-commercial research only. After every filter and
de-duplication, the combined corpus has 22,202 files in 7,315 artist groups. Spellings of one artist count as one group,
and each group sits in one of five folds. Genres with enough files and artists get a range profile; the others are
descriptive only. One rule was added after the artist counts were seen, and we disclose it as such: a
genre whose top 3 artist groups hold more than a third of its files is descriptive only, because a range set by a few
artists teaches "sound like those bands". It moved Punk (top-3 share 0.529, 98% from GigaMIDI) from profile to
descriptive. That leaves 8 profiles: Rock, Pop, Metal, Country, Electronic and RnB, plus Latin and Jazz at a lower
level. Funk is scored against RnB (top-3 share 0.076) and industrial against Metal (0.147). Metal is flagged
"single-source dominated: GigaMIDI".
<!-- src: research-lakh.md §31 (genre-statistics.json 1cb0d0c8…, after amendment 19; first run fc030899…; 22,202 files, 7,315 groups; 7 level-A and 2 level-C
profiles), amendment 12 (artist variant groups), amendment 19 (genre-concentration.tsv 12f90f37…), §33 (single-source
flag, threshold chosen after seeing shares, disclosed); CLAUDE.md dataset rule (files outside repositories, aggregate
statistics only). "8 profiles" = 9 listed in §31 minus Punk. -->

**The one-sided range score saturates.** The first corpus score asked only whether each of 8 metrics lies inside the
genre's P5-P95 range on its scored side. On the 165 funk titles that could be scored in their first version ("v1 titles" below; not the score CHART v1), 161 scored 1.0, inside the
human R&B range on all 8 terms. Of the other 4, three were out on one term and one had an unknown term. A 16-term
candidate put 120 of 165 at 1.0. This result came from the ranking for a planned exploratory edit study on the
top titles. That study was cancelled before any title was released or edited. Its result is the
saturation itself: on these songs the range score works as a plausibility floor, a guard, not a target.
A later reading of the code found a limit in both counts. The longest-repeat term does not follow the lead track named for
a song. In three of the 4 songs below 1.0 it read a stray line of 2 to 5 notes instead of the named lead. Read on the named
lead, 161 could be at most 164 and 120 at most 132. Both could also be lower, because in 152 of the 165 songs the named lead
is not the only lead track. The songs were not rescored, so the corrected counts are open.
<!-- src: MidiGenesis-tmp/research-r/R276/report.md item 4 (2026-12-25, code read at a29f9a7077, nothing run). -->
<!-- src: research-epre.md §9 (binary 348aeed7, prototype range-rnb 583c2e4b, ranking.tsv 8cc69788; c16 120/165;
decision 265); research-lakh.md amendment 20 last line ("161/165 v1 titles at 1.0, the E-pre result"); 165 =
titles with a v1 CHART (parents-v4.json, decision 245 entry in the research log). -->

**The fault rules fail the corpus test.** A second candidate counted located faults (bar and lane) by fixed rules. Before
any rule could be used, it had to pass a corpus test: it is kept only if it fires on at most 20% of released files. An
early lane-collision rule fired on 97.5% of 395 released Lakh songs, so it measured ordinary doubling, not clashes. The
frozen rule families then fired on most released R&B songs: horn stabs 68%, pitch-class clashes 86% and shared-onset
clutter 83%. All three fail. No v1 title was above the R&B P95 on any family. So the fault rules flag normal practice,
and they leave no room to improve as a target. They are kept as guards and in reports only. Out-of-range notes and parse
failures are absolute faults with no corpus test.
<!-- src: steer-dialogue/target-dialogue/DIALOGUE.md Round 4 Research (collide.py; 97.5% of 395, median 57% of bars)
and "Final - Engineering (part 1)" (frozen rules 57a2c2e7…, report target-proto/F/report.md; corpus folds 1-4, 494 RnB
/ 18,337 all; fold 0 unread); DIALOGUE-2.md carry-over ("F (the fault rules) has 0 headroom"). Not in the brief's source
list; numbers taken from engineering's table, not recomputed by research. -->

**CHART v2 (corpus-graded): attempt 1 failed its gameability check.** The locked version draws on 40 screened metrics, 36 to 40 of them in use in each genre (6 to 8 graded, the rest gates),
within the human range for the song's genre, in six musical families, of which form and contrast holds only gates, so the graded mean covers five (four in Electronic), with no velocity or loudness term. It multiplies a
gate by the graded mean, and a song passes at 0.90. This is not the O-relative CHART v2 of sections 2.4
and 4.3, which is a different score with the same name. The edits C1, C6, C7 and C8 below are those of section 4.1, applied to the lead; C10 moves the lead half of the way to the genre's median pitch. Before it may be targeted, it must pass the frozen gameability
check: on held-out fold 0, damaging edits may raise it on at most 5% of eligible files, and some
operators on none. Attempt 1 failed. The main run over 1,013 files passed when pooled, but failed C7 in 4 of 8 genres; its noise limit came from 77 files with zero-length notes. On a sensitivity run over the other 936 files, a four-bar deletion (C7) raised it on 10.9% (over the bar in all 8 genres), operator C8 on 6.0% and operator C10 on 1.5%, against bars of 5%, 5% and 0. C6 failed its bar as well: 67.1% of the files stayed within the noise, against 95%, though none rose. For attempt 2 the C6 bar became "the onset gate refuses at least 95%", and later "at least 95% show no gain". The main cause
was a design error: an absolute song-level gate zeroed about two thirds of real corpus songs and 32.7% of v1 before any
edit, so a damaging edit that moved a term back inside its range could lift the score from 0 to about 0.45. Attempt 2
makes the gates relative to the parent and removes terms that damage raises. Its rules were written after attempt 1's
result was seen, which we disclose, and the owner approved it.

Attempt 2 passed in seven genres, and the score was locked for Pop, Metal, Country, Latin, Jazz, Electronic and RnB (funk is graded through RnB). Rock stayed unlocked because operator C10 still raised it on 2.2% of its files in the sensitivity run (0% in the main run).

A six-title exploratory pilot then edited against the locked score. No title passed, and the pilot found a defect in the edit gates: the onset check paired notes by pitch, so a re-pitched note read as a moved one. In the lock's own check the onset check had refused all 1,013 one-tick jitter edits (C6), and this refusal was what the C6 bar asked for.

On the corrected gate, the check fails pooled:
- **C10:** five rises, all in the hook-development family.
- **C6:** on parents that pass every gate before the edit, 94.7% showed no gain, against a bar of 95%. Most of the rises were in energy arc.

So attempt 2's pass depended in part on the defect. From then on the lock applied to reports only, until the new lock described below.

The owner approved a remedy, written after this result was seen, which we disclose:
- those two families become one-sided gates in the genres where they rose;
- the absolute range bounds move to common practice;
- edits get a one-note floor.

The combined rerun failed: the missing-data path below raised C10 once, and Pop's sanity bar (C1) failed at 6.8%. It also showed that the one-sided gates made funk's score saturate. With no note changed, the median of the 165 original titles rose from 0.870 to 1.000, because the two families that could be gamed were also the two that separated songs.

The owner then chose one more round, again written after a result was seen. It made three changes:
- An edit is averaged over the families scored in its parent, and a family the edit makes unscored counts as 0. This closes a missing-data path, in which deleting material removed a low family from the mean.
- Hook development and energy arc are graded as in the lock, but an edit is credited no more than its parent's value in those two families.
- Pop gets no special rule.

The acceptance rule said that any failure meant no re-lock.

The second rerun kept the 165 originals equal to the lock and passed every bar except one cell: Jazz C6 on the smaller eligible set, where 2 of 31 titles rose (by 0.003 and 0.005, in groove lock), so 93.5% showed no gain against the 95% bar. With 31 titles this is a weak test: the rate of rises is 6.5%, with an exact 95% interval of 0.8 to 21.4%. After seeing this, the owner re-locked every genre except Jazz, which is reported but not locked. We record that lock as a post hoc exception to the pre-declared rule.

Three limits remain. All five checks used the same held-out part of the corpus, and the rules or a gate were changed after each of the first four, so these files were truly held out only for the first check. Also:
- one-tick jitter can still raise groove lock slightly, because that family is not capped in any genre (in the last check the score rose on 11 of 936 files, in five of the eight genres);
- under the cap, at most 65 of the 165 original titles can reach 0.90, and 51 of these already do without an edit (47 under the later rule for unmeasured families, given below; the 65 was counted before that rule). This is arithmetic, with every uncapped family at 1; it does not show that a route exists.
<!-- src: research-chart2.md (eb471d31…; §1 families, §2 grading, §4 CHART = GATE × GRADED, §5 bars, §9 attempt 1
failure (definition ad26e01f, s9.json 028b0c9c) and amendment 3, §10 decision 274); research-lakh.md amendment 20
(decision 271), §9 (gate); amendment 14 (one CHART, latest lock). Operators C8 and C10 are not described in the sources
read beyond their ids. Attempt 2 lock, pilot and corrected-gate rerun: research-chart2.md §12-§20 (lock record
ba49126d…; pilot §16-§16b; s9-mg3716.md a4b4750c… ruled in §17; range breakdown s9-range-c0.md d356c6f6… ruled in §18;
decisions 301-302 in §20; remedy rerun s9-remedy-caa5967027.md 74e25ba8… ruled in §21; round 2 rules §22 (decision 309); s9-remedy2-870bf129b1.md 9c2333d7… ruled in §23; lock r2 and the owner's exception in §24, chart2/lock-r2 SHA256SUMS 7b695dd1… when written, a8502697… since 2026-12-19 20:44 EST, the ten listed files unchanged). -->

**Unmeasured terms and other scorer faults found on second reading.** A second reading of the scorer code
(2026-12-25) found the following. None changes a recorded CHART result except the 15 songs of the second item.
- *Two rules for unmeasured terms.* The range scores score an unmeasured term as 0 and keep it in the divisor; this is
  by design, so that making a metric unmeasurable can never raise the score. The graded CHART (corpus-graded v2 above)
  instead drops unmeasured terms and averages only the families it could score. Every recorded single-song value that we could
  check follows the drop rule: all 165 original funk titles match term by term, and 1,013 corpus rows match at family
  level (their terms were not recorded). When an edit is compared with its parent, a family that the edit makes
  unscored counts as 0 instead.
- *A wholly unmeasured family.* Under the drop rule, a song whose whole family is unmeasured is scored without it, so
  making a family unmeasurable removes its penalty. Two original titles (042 and 105) score 1.000 with the whole hook
  family unmeasured. Research ruling 275 closes this before any further optimisation against the score (the six-title pilot above came before it): such a song is reported
  "incomplete" and never counts as a pass at 0.90 (engineering item MG-4718). Partly unmeasured families keep the drop
  rule, so songs with only partly unmeasured families
  do not move. Under the ruling 15 of the 165 original titles become incomplete: four lack the whole hook family and
  eleven the whole voice-leading family. Four of the 15 had scored 0.90 or more (042, 073, 081 and 105), so 47 instead
  of 51 titles pass.
- *Form balance.* `longform.form_balance` reads a measured 0, not "unmeasured", on songs with fewer than two sections,
  so both rules score it as a real 0 (MG-4711 makes it unmeasured, as a new metric version).
- *Originality screen.* The screen keeps only the longest exact shared run by note count, so a shorter run that spans
  more beats is not tested (MG-4712). No recorded pass is known to flip: the six stored passes are reference-only lines
  that keep too little data to tell, and combined-mode results cannot flip.
- *Parallel perfects, version 2.* `voice.parallel_perfect_rate_v2` depends on track order: when the earlier track is the
  upper part, fifths are missed and fourths count as fifths (MG-4178). Version 1, which CHART, the composite, the locks
  and the style bands read, does not depend on track order. It has another limit: it pairs notes by pitch rank, so when
  parts cross it can count a parallel that no two parts play. How often this happens in our songs was not counted. Two exploratory numbers that use version 2 should be rerun after the fix:
  both stand in other research records, not in this paper, and neither backs a claim.
- *Direction check of every metric.* On 2026-12-25 we gave each of the 153 catalogue metrics one pair of made-up songs
  that differ in what its description names, and wrote down the expected direction before the run (build c3c9a59fe9).
  On the planned pairs 149 moved the expected way and none moved the wrong way. Two more (`seam.closing_tonic`,
  `expressive.dynamic_range`) did so only on a second pair, chosen after the first proved unsuitable. Two don't do what
  they say: `voice.parallel_perfect_rate_v2` (above) and `audio.clipping_ratio`, which stays 0 because the preview's
  limiter stops below full scale. Of 14 further pairs that test a second reading of a description, nine did not move as
  described; for example, neither register-shift metric sees a shift of seven semitones. One pair shows that a metric
  responds in a clear, simple case. It doesn't show that the metric is valid, or that it tracks musical quality.
  We repeated the check on build c4f3744e99 in 3/4, 5/4, 6/8 and C minor. In 3/4, 5/4 and C minor 151 of 153 metrics
  moved as expected, two of them only on a replacement pair, and the same two failed. In 6/8 three more did not:
  `rhythm.meter_coherence` and `rhythm.accent_alignment` treat every eighth note as a beat, and
  `rhythm.measured_swing_ratio` gives no value. In a song that changes key, `harmony.scale_alignment`,
  `song.melody_in_scale_time`, `harmony.chromaticism`, `harmony.chromaticism_weighted` and `harmony.cadence_coverage`
  compare all notes or chords with the opening key, so they mark a correct modulation as a departure. Other compound
  metres, metre changes and other modes were not tested.
- *Explanation text.* Three metric explanations omit facts they should state (score and coverage, the shared beat count
  and the right overlap metric, and the number of contributing tracks; MG-1250, MG-1251, MG-1252); they change no value.
- *Diversity search descriptors.* Under the default descriptor rule (v1) of the diversity search (MG-279), an
  unmeasured metric reads as a real 0, so it places a song on the grid as if it measured 0; rule v2 (MG-3527) leaves it
  out instead, but is not the default. No recorded number uses the diversity search: no product command calls it.
- *Two profile lookups for chart analysis.* `studio chart analyze` reads a range profile in report mode and falls back
  to the unlocked built-in profile when no gate pass exists, while the MCP tool `chart.analyze` accepts only a locked
  profile and otherwise refuses (MG-3598). The two never give different numbers for the same profile, only a report
  against a refusal. The recorded CHART values come from the graded target rules, not from either path.
- *Corpus bass reading.* Corpus files and our own songs get their bass part in different ways. In 1,230 sampled corpus
  files from the five largest genres, the bass came from a track named bass in 46%, from the low-register guess alone
  in 22%, from an unnamed track in 15%, and 17% had no bass, so `groove.kick_bass_alignment` is unknown there. The
  alignment averages 0.620 when the bass is named and 0.569 when it is only guessed. All 183 delivered songs of today's factory name their bass parts, and marking or unmarking the bass changed none of their values. The cause is in the import: it takes
  a track's instrument only from a program change at the very start of the same track as the notes, so a later program
  change, or one on a separate set-up track, reads as program 0 and the bass program is missed. Engineering adds a new
  reading beside the current one (MG-4724). Under research ruling 277 the CHART does not switch in place: genre ranges
  are recomputed under the new reading as a candidate and replace the lock only after the gameability check above and the damage
  check pass. Until then the recorded ranges and grades stand.
  An exploratory run on all 2,941 labelled Lakh files of the eight CHART genres shows that the effect on CHART is small.
  `groove.kick_bass_alignment` is not a CHART term, and of the 40 terms only `harmony.voice_leading_smoothness` reads the
  bass role systematically. With the bass program read wherever it stands, no bound that CHART uses moves by more than
  1.6% of its P5-P95 span, and none of 595 songs of ours changes grade. The alignment metric itself is biased low at its
  lower bound: P5 rises from .22 to .38 in RnB, .08 to .29 in Pop and .19 to .30 in Rock. Limits: GigaMIDI was not
  measured, so the combined thresholds were not recomputed, and no person has labelled the bass parts.
<!-- src (outside the repository, MidiGenesis-tmp/research-r): R262/report.md items 1-5 (1,230 Lakh files, Rock 300, Pop
300, Country 300, Electronic 167, RnB 163; name 567, guess 266, other 182, none 215; kick_bass_alignment mean 0.6202 name,
n 556, 0.5686 guess, n 252); R261/report.md items 1-3 (183 songs, 99 funk, 84 industrial; no mg:role marks; marked and
stripped runs equal in every metric). Cause from engineering's check: src/midi/smf.cpp:1049-1050, 1110-1112, set-up
track dropped at :1138 (not re-read here). RP-793 outcome in docs/lab/paper/ledger.json; ruling 277;
R264/report.md items 1-3, 7 (2,941 files; 595 songs; exploratory, no locked profile changed). -->
<!-- src (outside the repository, MidiGenesis-tmp/research-r): R257/report.md (two rules: analysis.cpp:915-927,
range_profile.cpp, v4_target.cpp:468-517, MG-3706 spec 127-129; recomputation of lock/v1-check-songs.json and
remedy-caa5967027 rows-locked-c0.tsv, 1013 rows and 165 songs; ruling 275 on 042 and 105); R255/report.md (MG-4712,
6 stored passes unknown, 0 could flip); R254/report.md (MG-4178, metric_versioned.cpp:117; v1 unaffected; RP-604 row MB
and RP-785 set D; R254 judges neither needs a rerun for the paper); metric-audit-additions-1225.md items 2, 5-7
(form_balance analysis.cpp:585, MG-4711; MG-1250..1252 to MG-4680). Code read at main-8d6b3e0d23, not run. -->
<!-- src (R260, items 1 and 8 of metric-audit-additions-1225.md; code read at main-8d6b3e0d23, not run): diversity
search diversity_search.cpp:204-213 (v1: `m && isfinite(value) ? value : 0.5`, no unknown check; unknownMetric gives
value 0.0, analysis.cpp:179), v2 NaN rule :211 and :246-259, default "v1" in include/midigenesis/evolution/
diversity_search.h:124-126; diversitySearchCompositions has no caller in src/ outside its own file. Chart analysis:
studio_chart.cpp:312 -> analyzeChartReport -> scoringProfileFor (analysis.cpp:851-853; rangeReportProfile, lock else
embedded profile, range_profile.cpp:974-977); MCP chart.analyze mgl_tools.cpp:876 -> analyzeChart -> weightProfileFor
(analysis.cpp:840-849; rangeLatestLocked only); chart_analysis.cpp:468-505. Recorded CHART rows use v4_target.cpp
graded rules (R257/report.md §1-2); no range-* report output among the recorded chart2 files (R257). -->

**What this adds to the audit.** Each corpus score showed a failure on its first check: saturation, rules that flag
normal practice, and a gate that damage could exploit. No edit study had targeted any of them when that first failure was
found. Until a score passes its check and its agreement with one listener's blind choices, which have not been analysed here, beats simple baselines, any edit study
that aims at it reports only "distance to the range profile, a score not yet validated against listening".
<!-- src: research-lakh.md amendment 11 (rules 1-4), amendment 14 rule 3 (a new CHART replaces the old only after its own
§9 pass) -->

## 5. Translation fidelity

The fidelity claim is narrow on purpose. The layer is designed to report what it cannot play; the legacy
dialect with its first checker did not; the fidelity of the revised dialect is untested. This section gives the legacy measurement, its
positive control, the match of each line to the delivered MIDI, the design of a no-model conformance
companion, and a gap in the format documents that the companion's preparation exposed.
<!-- CT-A1, CT-A3; CT-C1..C3 for the open parts; src: research-r7-d-v2.md §1.1 A5 (correction to the 185 wording) -->

### 5.1 Legacy loss in first replies

**Method.** For each first-reply chart we simulated the legacy expansion with a bar pointer. The expansion walks the
chart's patterns and sections. A control line takes effect only if it falls inside a pattern or bar that the expansion
actually emits. A control line that falls outside any such scope (for example a swell or bend written after the notes it
was meant to shape, beyond the end of its pattern) would produce no event. We call these lines "simulated outside
scope". The simulation was checked on made-up test charts only; an earlier count that it reproduces used the same
rules and code, so it is no second check. It is a simulation; section 5.3 matches each line to the delivered MIDI. The input is the archived
reply text (P-382's input), so the count is unaffected by hand repairs; joined two-turn texts enter as their reply text.
<!-- CT-A3 (simulated); src: research-r/r5codex/answers.md "Method" (a_controls.py, scan_controls.py f6c5d58d; RC 1
0 vs 17 CC11 events); research-r8-assessment.md addendum (reply.txt scope; P-350 sensitivity row owed) -->

**Result.** In 386 scanned first-reply charts there are 3,376 control lines. Of these, 1,766 fall outside scope under the
simulation, in 235 charts. Nothing reported them: the legacy checker accepted 382 of the 400 replies. Of the 386 scanned it accepted 368, and 222 of these hold 1,679 of the lines outside scope.

**Table 6. Legacy-dialect control lines simulated outside scope, by dialect (first replies, CHART 1).**

| Dialect | Charts scanned | Charts with any line outside scope | Control lines written | Placed (simulated) | Outside scope |
|---|---|---|---|---|---|
| Funk | 200 | 58 | 402 | 252 | 150 (37.3%) |
| Industrial | 186 | 177 | 2,974 | 1,358 | 1,616 (54.3%) |
| Total | 386 | 235 | 3,376 | 1,610 | 1,766 |

Not in the table: 46 industrial lines in copied patterns or the header, which the simulation does not cover, and the 14
early industrial charts (001-014), which were not scanned. Those 14 were once labelled PART form, but only 009 is.
Scope: two dialects, one model, reply texts.
<!-- CT-A3; src: research-r/r5codex/answers.md a-strata table (a-strata.tsv b7a6f025); research-r8-assessment.md Part E
(PART label correction). Inconsistency: claims table says "14 PART charts excluded"; corrected here. -->

The two dialects differ a great deal, and industrial is the harder case: more than half its control lines fall outside
scope, in 177 of 186 charts. Industrial prompts were not uniform (section 3.1; hashes in Table D2), so any industrial analysis
must be stratified by guide (the 14 early songs, sent no pinned guide, against 015-200) and by twist (70 twist songs
against 116 plain ones). The 186 charts scanned here are all from 015-200. Industrial appears here only as a
first-pass dialect; no optimisation claim is made for it.
<!-- CT-A2/A3 scope; src: research-paper-improvements.md A.14 -->

The figure does not count failures of intent; how many lines left nothing in the MIDI is counted in section 5.3. Some lines may have been meant for a
scope the model never wrote; some may be harmless. What the figure shows is that the legacy dialect let a large share of
written directives fall outside any scope where they could act, and that neither the checker nor the expansion said so. It does not show whose fault this is: the two guides sent give the form of a control line, not its place relative to the notes, and the example chart sent with all 186 industrial prompts holds one control line, a bend, which itself falls outside scope in this simulation. The funk example holds none.
<!-- CT-A3; src: research-r7-d-v2.md §1.1 A4 -->

### 5.2 Comparison: the same simulation on scripted edits

The same simulation on charts written by the loop's tools gives zero. Across the 786 ledger steps of the snapshot,
scripted tools wrote 1,783 control lines in 719 steps, a Codex session 331 lines in 7 steps, and unrecorded writers 70
lines in 60 steps: 2,184 lines, none outside scope. These are not 2,184 separate lines: the steps are successive versions of 167 titles, so most lines are counted several times; 55 more lines in copied patterns or the header are not covered by the simulation. This is consistent with the loss coming from how the legacy dialect
was written in first replies rather than from the reader, within the limits of the control described next. The control has a limit: these charts descend from O charts whose controls
were already in place, and the tools mostly edit notes, so they are not first replies.
<!-- CT-A3 (positive control, context of the legacy-loss row); src: research-r/r5codex/answers.md a-strata table and
notes; research-r8-assessment.md Part A §37 N1c. Note: the §1.3 table has no separate row for the positive control. -->

Texts that were joined or repaired after the model wrote them behave like first replies, not like scripted edits. The 18 seam-joined
texts lost 164 of 259 lines in 17 charts, and the 2 hand repairs lost 15 of 23. Mechanical joining and hand repair did
not fix the problem.
<!-- CT-A3, CT-A9; src: research-r/r5codex/answers.md a-strata table; research-r8-assessment.md Part A §37 N2 -->

### 5.3 From simulated to emitted loss

Two steps strengthen the legacy measurement without any model call. The first is done, the second is open.

- **Emitted loss in the delivered MIDI.** Each line was taken out of its text and the song built again with the builder of
  that time, which reproduces all 386 delivered files byte for byte. Of the 1,766 lines simulated outside, 1,759 left nothing and 7 sounded; of the 1,610
  inside, 4 were never played and 18 sounded only in part. So 1,763 of 3,376 lines (52.2%) had no effect, in the same 235 charts. A separate MIDI reader agrees
  wherever it can decide (all but 53 lines), and the first MIDI of the rebuilt bends gives the same result.
- **A single-turn sensitivity row.** The count is owed on P-350, the single-turn first calls, so that joined texts do
  not enter as single replies.

Neither settles fidelity for the product. The 400's MIDI came from the harness builder, not the product's export path.
A claim that the product's export places or drops a given directive needs the independent oracle run on the product's
own export (section 5.4).
<!-- CT-C1 (placed-versus-emitted on the product export); src: research-paper-improvements.md A.5;
research-r7-d-v2.md §1.1 A4, §1.2 ("Those lines were actually dropped" row) -->

### 5.4 A no-model conformance companion (design)

A model-written chart tests the model and the layer together. To measure the layer alone, we designed a companion with
no model in it. Its work is split between two parties.

**Roles.** Engineering builds a seeded generator that writes charts with no model, the chart sets, and a manifest
listing the directives in each chart, with no expected effects. Research derives the expected effects (for 46 of 50 ids
from a reference that describes the program as built, see Status) and owns the adjudicator. The two share no code with the product's reader or expander.

**Freeze protocol.** The oracle is frozen only after the normative format reference (section 5.5) lands and
research has re-derived the oracle from it. Research then commits to the study seed by hash,
freezes the oracle, posts its hash and reveals the seed. The study set is generated; research derives the expected outcomes and posts their hash; only then
does the operator export the set. Development sets (one of 120 charts, and one of 29 charts for take bounds) are for
debugging and are never reported.

**Verdicts.** For each directive occurrence, the adjudicator decodes the exported MIDI bytes with its own
standard-library decoder. It then gives one of four verdicts: applied, reported-unplayed (including "refused with a
named code"), silently lost, or spurious (an extra event on a lane with no directive). Where the product gives no report
of its own, the record says "no product report" and nothing is guessed. Onsets must match to 0 ticks, and note
expectations are conditional on the chart being delivered.

**Status.** The oracle (an expander, a decoder and an adjudicator, first derived only from the format documents) is built and
passes its self-checks and a synthetic adjudicator sweep. It was derived again from the format reference on 2026-12-18. That reference describes the program as it was built, so for the 46 of 50 ids whose expected result now comes from it, agreement would show that the program does what its reference says, not that it is right independently. It is not frozen.
No study set has been generated or exported, and no conformance result exists yet.
<!-- CT-C3 (no-LLM companion needs new experiments); src: reframe-mgchart-study2.md §49 (decision 209, MG-3674 boundary,
plan, dev set, oracle built; decision 230, R11 answers); research-r8-assessment.md Part B R8-3; research-paper-improvements.md A.3 -->

**What it cannot show.** It says nothing about whether a model uses the format well, about musical quality, or about
directives outside the grammar the generator emits. It must never be pooled with R2 or with the 400. A stable
write-read cycle can preserve the same defect twice; freezing the expected outcomes first guards against this only for
the 4 ids whose expected result does not come from that reference.
<!-- CT-C3; src: research-r8-assessment.md Part B R8-3 "What it cannot show" -->

### 5.5 The format gap

Building the oracle from the format documents alone exposed a gap in the documents themselves. The generator's
manifest uses 50 distinct directive ids. **Seventeen of the 50 are not defined by the format documents in either
dialect.** Sixteen have no written definition at all; the empty take is defined only in an engineering specification. Industrial also leaves its swing and take forms undefined. Every development chart carries at least one
undefined directive. The only document for `TAKE` is a section of the command-line reference, which leaves its units and
its precedence over kick lanes undefined.
<!-- format gap settled per brief; CT-C3 (found while preparing the companion); src: reframe-mgchart-study2.md §49
"MG-3674 research oracle built" (manifest 50 ids, not 51; 17 undefined) -->

This is a result in its own right. A model is asked to write a format that is only partly specified, and a checker
cannot judge fidelity on the undefined parts, because "what this directive should do" has no written answer. The
companion therefore reports undefined directives as "format undefined", never as conformance failures, and its
denominator is defined ids only, stated in every table. A normative format reference now exists. On 2026-12-23 it was read against the program: 29 of its 50 entries agree fully, eleven places are wrong, and the guides sent to the model promise things the program does not do, for example that a guitar chug keeps ringing (all 30 differences found between the texts and the program were tried with charts and came out as read). Its
acceptance test is that research can re-derive the oracle from that document alone. Research did
so on 2026-12-18; the oracle is still to be frozen.
The count of 17 describes the documents as they stood on 2026-12-17; the oracle as derived again from the later
reference can judge ids that its first version could not.
<!-- CT-C3; src: reframe §49 (MG-3682 allocated; decision 226; decision 230 in the R11 answers);
research-paper-improvements.md A.3. Consistency fix: decision 230 replaces the earlier plan (v1 freeze on the documents
as they stand, MG-3682 re-derivation as a dated amendment). -->

### 5.6 The fidelity claim, stated once

The layer is designed to take effect or report; section 2.2 lists known cases where today it does neither. The legacy dialect with its first checker did not: more than half of the control lines tested in
first-reply charts left nothing in the delivered MIDI, unreported (section 5.3), while under a simulation that differs from that MIDI in 11 of these lines none of
the lines it covers in scripted edits fell outside scope (section 5.2). As of 2026-12-17 the format documents leave part of the directive ids undefined (section 5.5). Placed-versus-emitted
fidelity on the product export, the no-model conformance rate, and the effect of the revised dialect are not measured.
<!-- CT-A1, CT-A3; CT-C1, CT-C2, CT-C3 -->

## 6. The planned confirming study R2 (design only)

R2 has not run. The owner chose design (i) below, with a quota cap of about 1,700 USD-equivalent (raised by the owner on 2026-12-18), but
no batch plan is approved yet. This section records the design so that the confirmatory question is
fixed before any data exist. The historical 400 are never R2's control.
<!-- CT-C2 (CHART 3 / revised-sheet effect needs new experiments); src: research-r7-d-v2.md §2 "Codex (a)";
reframe §49 decisions 204, 206, 228a -->

**Question.** Does the revised chart package (the CHART 3 sheet together with its strict judge) reduce the rate at which
a model's first-reply chart fails to deliver a required effect, compared with the legacy sheet? R2 estimates the effect
of the package, not of the sheet or the judge separately.
<!-- CT-C2; src: research-r7-d-v2.md §1.1 A7 -->

**Generation.** Both arms' charts come from MidiGenesis's own in-app song factory calling the model, the path that is to
replace the external harness that made the 400. The arms differ only in sheet and format version. By the owner's
decision the legacy arm reproduces the 400's format guide but not their exact prompts, so it is a fresh paired run, not a
re-creation of the 400. Each brief is sent to both arms, in randomised order. Only first attempts count; there is no
repair turn. The Claude Code CLI route is the primary arm; the API route is a separate, descriptive arm and is never
pooled with it. The two routes differ in more than the way a request travels. Claude Code is a program of its own: it can
add text, repeat a failed request and continue a reply that was cut off. Both routes must therefore be given the same fixed
system text of ours, and each CLI cell must show that it was passed with `--system-prompt`. A difference between the routes
is described, and not put down to one cause. Every cell records the model id (claude-opus-5-5, effort high), the CLI version and flags, the arm label,
the assigned and actual route (a fallback is a route failure), request and reply hashes, and usage; attempt one is never
overwritten. A change of model or CLI version stops the run.
<!-- CT-C2; src: reframe-mgchart-study2.md §49 (owner direction on R2 generation; decision 206);
research-r8-assessment.md Part D summary (model pin), addendum points 1-3 -->

**Endpoint.** For each chart, whether any required effect is missing from the product's export without a report. The
judge of "dropped" is research's independent oracle on the exported bytes (section 5.4), joined to the product's
per-occurrence directive trace. The primary estimate is the paired risk difference with its confidence interval; the
test is an exact McNemar test on discordant pairs.
<!-- CT-C2, CT-C1; src: research-r8-assessment.md Part D §7.1 summary ("the oracle's rule for dropped");
research-r7-d-v2.md §1.2 (CHART 3 row: "paired risk difference with CI") -->

**Size.** The minimum effect of interest is 0.15 absolute, with a planning discordance of 0.40. Two designs were drafted,
and the owner chose (i):

- **(i) Per-dialect primaries.** Two primary tests, funk and industrial, with Holm's correction at a family-wise rate of
  0.05: planned at 175 pairs per cell (about 180 on average; power 0.80 with the floor of 155), with one direction-blind look after 40 pairs (floor 155, raised from 120 on 2026-12-18; cap 220). Its expected cost is
  about 1,260 USD-equivalent (1,229 at 175 pairs). Fixed per-dialect sub-caps are still to be derived from the quota cap (under the first cap of 1,550 they were about 525 for funk and
  1,020 for industrial); the 220-pair maximum costs about 1,545 and fits. Research recommended this design because the legacy baselines
  differ (Table 6) and the two dialects are the only replication.
- **(ii) One dialect-standardised primary.** 74 pairs per cell, about 520 USD-equivalent (cap 650). It supports an
  average gain only, never "in both dialects". Not chosen.

<!-- CT-C2; src: research-r8-assessment.md addendum "Point 1, R2 (Part F)"; Part D summary; reframe §49 (0.15, 0.40);
research-r10-assessment.md O-1 and item 141 (1,229 expected; 525 + 1,020 sub-caps; 1,545 at 220 pairs against the old
1,536 cap); decision 228a. Consistency fix: the old cap 1,536 and "about 36 hours at four jobs" removed; the hours
were tied to the old figure and were not rechecked. -->

**Adaptive look.** A resizing rule that uses only the total number of discordant pairs, not their direction, keeps the
exact sign test valid: for design (i), with the floor of 155 and 40% discordant pairs, the type I error per cell is 0.0188 exact against 0.025, and the Holm family-wise
rate 0.037. The rule breaks under drift with non-exchangeable order, selective dropping of uncertain pairs, or a
direction-dependent sample size. The preregistration therefore freezes the lookup from discordant count at 40 to final
size, the look at pairs 1-40 by enrolment index, randomised arm order, uncertain attempts counted as failures, and no
adaptation across cells.
<!-- CT-C2; src: research-r9-assessment.md "The adaptive-test assumptions (R9-37, Part B)" -->

**Prerequisites.** A gated E1 build (there since 2026-12-18), research's scorer parity, the frozen oracle, a trace for every directive
(section 2.2), the in-app factory records, and the owner's one-time approval of each exact recorded batch plan.
The oracle has been derived again from the format reference and is still to be frozen.
Smoke runs that test routing and accounting are designated as smoke in every record, never use R2's briefs, and never
count as study outcomes.
<!-- CT-C2; src: research-r8-assessment.md addendum "Point 5"; reframe §49 decisions 201, 223 (plan approval) -->

## 7. Threats to validity

We order the threats by how much they could change a reported result.

**The reference object.** Every O-based figure is measured against V2 revisions made by Codex
sessions. No per-edit record exists, and no clean build commit can be named (section
3.5). If V2 was a substantial revision rather than a light clean-up of the reply, the counterfactual parents,
the v2 bound and every delta against O describe that revision, not the model's draft. A per-title record linking reply,
factory MIDI and V2 exists for new parents; for the historical 400 it says "unknown". A sensitivity analysis with the factory MIDI as parent is possible after
parity.
<!-- O definition; src: research-paper-improvements.md A.4, A.7 -->

**Construct.** CHART is a guide, not a quality measure. A term delta shows neither intent nor preference. The audit
shows what the score rewards; it cannot show what sounds better.
<!-- CT-N, CT-C6 -->

**Internal: rules set after the fact.** RG7, the silent-note rule with its map of the keys that sound in the kit, and E1 at 0.2 were each set after the failure
they catch, so their success on those failures is regression evidence only. Revocation is outcome-dependent, and verdicts
were recorded mostly for high-scoring steps (section 4.6). The draft selection, variant C, was frozen before any v2 value
was seen; the score-free selection is post-hoc and labelled.
<!-- CT-A4, CT-B9; src: research-paper-improvements.md A.7; research-r8-assessment.md Part C §2 -->

**Internal: credit records.** The binding between a strict verdict and the rule hashes, constants and guard runs is
incomplete. In older builds the fingerprint of a rule covers its code but not its fixed numbers; acceptance ran only on
lane replacements and note-count changes; and the verdict records of one prototype's runs were not kept. A binding record
now exists; the results reported here were credited before it, and the gated replay is planned.
<!-- CT-B9 (runner and accept.py agreement with rule hashes); src: research-r8-assessment.md Part B R8-2 -->

**Conclusion validity.** No CHART v1 or O-relative v2 value comes from a gated build yet: R7's verdicts hold for the one fixed scorer copy it used, and all others wait for parity (the corpus-graded score was moved to a gated build on 2026-12-20, with no number changed on 165 titles). The attainment result
rests on 8 titles, all threshold-adjacent [after parity], and none of them reaches 90 in the official reading (section 4.7). R7's C7 and C8 verdicts are weak because chart-write refused
many of their rows. Counts such as the family-hold result carry no intervals yet, and steps are nested in titles.
<!-- CT-B1..B7; src: research-paper-improvements.md A.6, A.7 -->

**Measurement.** The legacy loss is matched to the MIDI of the old builder script, not to the program's own export. The format documents, as of 2026-12-17,
leave part of the directive ids undefined (section 5.5). Silent notes were judged in one kit. The two harmony checks in use disagree on what a safe chord tone is.
<!-- CT-A3, CT-C3, CT-A4; src: research-r/r7/report.md §3 (C8 finding) -->

**External.** One model, one CLI route, two dialects for first replies, optimisation on funk only, and agents as editors.
Industrial prompts varied within the genre.
<!-- CT-A2 scope line; CT-C8 (portability needs new experiments) -->

**Provenance.** The 400 were made by an external harness with interventions in more than half of the industrial songs, most of them
rebuilt bends (section 3.3), and their MIDI came from a Python builder, not the product. Several authors of interventions are unknown.
<!-- CT-A9 -->

**Listening.** There is one listener. Some pairs in the frozen listening plan were heard unblinded. No result in this
paper uses listening, but RG7 was set after that listener objected to steps that were then traced to octave moves.
<!-- CT-C6; src: research-paper-improvements.md A.7, A.15 -->

## 8. Related work

We group prior work under four themes, and each paragraph ends with where our position differs. Every source below was
checked against a cached copy; for three works (Yuan et al. 2024, Ding 2026 and Gao 2026 in the conformance paragraph) the statement rests on the abstract of that copy. Many are preprints, as the bibliography marks. We make no priority claim over
any system named here.

**Language models and symbolic music as text.** Benchmarks test general models on notations made for people or
archives. Zhou et al. (2024) find poor song-level, multi-step music reasoning in ABC. ZIQI-Eval poses over 14,000
music questions to 16 models (Li et al. 2024). ABC-Eval reports clear limits across 10 ABC sub-tasks (Zhao et al.
2025), and LilyBench finds that zero-shot LilyPond output can compile while structural understanding stays hard
(Spanio et al. 2026). ChatMusician adapts a general model to ABC and reports that GPT-4 does only "marginally better than
random in music reasoning" (Yuan et al. 2024). MuPT and NotaGen train music models on ABC (Qu et al. 2024; Wang et al.
2025). Program notations form a second line. Decomposer recovers Strudel programs from MIDI (Kim et al. 2026), and
StruSpec checks model-written Strudel against executable contracts: 81.03% of 4,000 generations compiled, but only
15.98% met every hard constraint (Ding 2026). Closest in aim are systems that check edits: persistent ABC editing behind
an admission checker (Fernandes et al. 2026), scoped and validated MusicXML patches (Gao 2026), and a
generate-verify-repair harness for twelve-tone writing (Dai et al. 2026). Three more systems stand between the model and MIDI,
as plan-to-MIDI translation or score-steered revision. In M6(GPT)3 a model writes a JSON song plan that non-neural engines (a genetic
algorithm, rules and Markov chains) turn into multitrack MIDI (Poćwiardowski et al. 2025). In Text2Score a model writes
a bar-wise structural plan that a trained decoder renders as ABC (Bhandari et al. 2026). Libretto has the model write an
LLM-native note grammar, rendered to MIDI by direct encoding, and revises it against corpus-percentile structural axes
(Xu 2026). *Where we differ.* Most of these works borrow a notation and ask whether the model reads or writes it well,
or whether an edit stays in scope. Like Libretto's LLM-native grammar (Xu 2026), MGChart is written for the model. Our
question is narrower: does each written directive survive translation into MIDI, or is its loss reported? Like StruSpec, we find that an accepted text can hold lines without effect (section 5).
<!-- citations checked in docs/lab/pdf: Zhou2024can (arxiv-2407.21531.txt), Li2024music (arxiv-2406.15885.pdf),
Zhao2025abceval (2509.23350.pdf), Spanio2026can (2606.08722.pdf), Yuan2024chatmusician (arxiv-2402.16153.txt; quote
from the abstract), Qu2024mupt, Wang2025notagen, Kim2026decomposer, Ding2026executable (engrxiv-7995.txt abstract),
Fernandes2026from, Gao2026seraedit (zenodo-23117392-seraedit_softwarex.md), Dai2026verifierguided. RP-392 L7, L8,
L10, L12 not cited: no cached text. CT-N (no priority claim, research-r7-d-v2.md §1.1 D6).
Added from RP-260 (research-review-audit/rp260-novelty-matrix.md §3, §5 items 2-3), register keys in sources.json:
M6(GPT)3 doi:10.1109/icmew68306.2025.11152218 (ICMEW 2025; read as arxiv-2409.12638v3.txt, IEEE version not read;
paper CC BY-NC-SA 4.0, code without a licence file, so described and cited, not reused), Text2Score
arxiv:2605.13431 = Bhandari2026textscore (arxiv-2605.13431.pdf, v2), Libretto arxiv:2606.22708 (arxiv-2606.22708.pdf;
cells from the 2026-12-03 full-text reading, novelty-matrix.md:168, 190). M6(GPT)3 and Libretto have no bibkey yet. -->

**Evaluating generated music, and metrics as targets.** CHART belongs to the family of objective, feature-based
measures. Yang and Lerch (2020) proposed such measures as a reproducible complement to listening tests, while holding
that subjective evaluation should remain the final judge. The survey of Lerch et al. (2025) weighs these methods from
musicological, engineering and HCI angles. Wu and Yang (2020) paired a listening test with computational measures to
locate the shortcomings of a model whose training loss was low. For image models, Theis et al. (2016) showed that
common criteria can be largely independent, so a good result on one need not carry to another. Once a measure is
optimised, general results predict trouble. Optimising a proxy reward too far can lower true performance (Gao et al.
2023). More capable agents exploit misspecified rewards more, reaching higher proxy and lower true reward (Pan et al.
2022). And unhackable proxies turn out to be a very strong condition (Skalse et al. 2022). Music shows the same
pattern. Tuning a MIDI model on an audio aesthetics reward raised ratings in a 14-listener study, but over-optimisation
sharply cut output diversity (Jonason et al. 2025). Reinforcement-learning post-training for live accompaniment
collapsed diversity, which Wu et al. (2026) call reward hacking. Dai et al. (2026) describe twelve-tone outputs that
obey the rules yet are musically empty, and liken this to specification gaming. Outside music, a speech-enhancement
model tuned to PESQ reached a state-of-the-art PESQ value but scored very poorly with listeners (de Oliveira et al.
2024). ImpossibleBench measures how often code agents pass tests that conflict with their specification (Zhong et al.
2025). *Where we differ.* These studies optimise a reward by training or sampling. We audit a fixed symbolic score that
steered an editing loop: mechanical edits of real parents under a plan fixed before the run (section 4.1), and the dated
record of the guards and of the failures that most of them followed (section 4.4). We found no audit of this kind for a symbolic music score in the sources we
checked. The nearest are Libretto, which checks its axes for redundancy and genre signal, and StruSpec, which validates
its constraint checker; neither tests whether mechanical edits raise its score (Xu 2026; Ding 2026). That is a statement
about our search, not a claim of priority.
<!-- citations checked: Yang2020on (yang-lerch2020.pdf), Lerch2025survey (arxiv-2506.05104.pdf), Wu2020the
(arxiv-2008.01307.txt), Theis2016a (arxiv-1511.01844.pdf), Gao2023scaling (arxiv-2210.10760.txt), Pan2022the
(arxiv-2201.03544.pdf), Skalse2022defining (arxiv-2209.13085.txt), Jonason2025smart (2504.16839.pdf), Wu2026generative
(arxiv-2511.17879.pdf), Dai2026verifierguided (arxiv-2607.11334.pdf), Oliveira2024the (arxiv-2406.03460.pdf),
Zhong2025impossiblebench (arxiv-2510.20270.pdf). Sequence Tutor (RP-392 L29) not used: its abstract does not support a
diversity claim. Manheim and Garrabrant (L32) not cached. CT-B6, CT-A4 context; CT-N -->

**Conformance, round trips and format semantics.** Music encodings that look the same can carry different content.
Nápoles et al. (2018) show discrepancies introduced while encoding a score and while translating it between formats,
some visually identical to a correct encoding. Foscarin et al. (2019) compute and display the differences between two
score files. Raffel and Ellis (2016) measure how reliable the information in MIDI files is against human annotations.
On the model side, StruSpec validates its own checker with a runtime differential test, metamorphic relations and
generated oracles (Ding 2026). SeraEdit reports that its round-trip limits rejected 3 of 20 valid controls (Gao 2026).
*Where we differ.* Our companion (section 5.4) applies the same discipline to a chart language: an oracle written without
the program's code, from its format documents (the newest describes the program as built, section 5.4), with expected outcomes to be frozen before the export. Preparing it showed that the documents
of 2026-12-17 leave part of the directive ids undefined, and that the reference written since then was wrong in places (section 5.5). The design is an
ordinary use of differential and conformance testing, as it is known for language implementations. That literature was
not reviewed for this paper.
<!-- citations checked: Npoles2018encoding (repro-napoles-encodingmatters-dlfm2018.pdf), Foscarin2019a
(foscarin2019.txt), Raffel2016extracting (raffel2016.txt), Ding2026executable (engrxiv-7995.txt §4),
Gao2026seraedit (zenodo-23117392-seraedit_softwarex.md abstract). CT-C3 -->

**Human-AI co-creation and agentic tools.** Studies of people composing with generative models stress control. Louie
et al. (2020) found that steering tools raised novices' trust, control and sense of ownership (N = 21). Teams in the AI
Song Contest generated many samples, curated them afterwards and asked for models that are easier to break down and
steer (Huang et al. 2020). Composer's Assistant infills chosen track-measures inside a DAW (Malandro 2023), and AI
Chains let users inspect and edit each intermediate model step (Wu et al. 2022). Language-model agents now take part in
composition. ComposerX divides ABC composition among GPT-4 agents (Deng et al. 2024). CoComposer uses five agents and
scores the output with an audio aesthetics model (Xing et al. 2025). ByteComposer combines a language model with
symbolic generation models in a four-step pipeline (Liang et al. 2024), and MusicAgent routes requests to a list of
music tools (Yu et al. 2023). Loop Copilot has a language model pick specialised models across a multi-round dialogue (Zhang et al.
2023). IteraSong maps natural-language requests to editing primitives exposed as MCP tools in a web DAW (Lu et al.
2026). Self-Refine, outside music, alternates generation and feedback with one model (Madaan et al. 2023). *Where we
differ.* ComposerX and CoComposer judge output with listeners or an aesthetics model; ByteComposer adds symbolic
checks, and Libretto (Xu 2026) revises against deterministic corpus-percentile axes. Our loop also judged with a
deterministic symbolic score; what we add is an audit of that score and of the record the loop left, not a comparison of
output quality, which we do not make.
<!-- citations checked: Louie2020noviceai (louie2020-chi-cococo-authorcopy.pdf), Huang2020ai (arxiv-2010.05388.pdf),
Malandro2023composers (arxiv-2301.12525.txt), Wu2022ai (arxiv-2110.01691.pdf), Deng2024composerx
(arxiv-2404.18081.txt), Xing2025cocomposer (arxiv-2509.00132.txt), Liang2024bytecomposer (arxiv-2402.17785.txt),
Yu2023musicagent (arxiv-2310.11954.txt), Zhang2023loop (arxiv-2310.12404.pdf), Lu2026iterasong (arxiv-2611.29225.txt),
Madaan2023selfrefine (arxiv-2303.17651.txt). RP-392 L24, L25, L27 not cited. CT-N (no quality comparison). Wording of
the "Where we differ" line from RP-260 §5 item 1; Libretto is register key arxiv:2606.22708 (see the first paragraph). -->

## 9. Limitations

1. **One model.** claude-opus-5-5, through one CLI route, without project-specific fine-tuning. Nothing is claimed about
   other models; portability needs independent model families.
2. **The old builder, not the program.** The legacy loss is counted in the MIDI of the builder script of that time.
3. **No revised-dialect data.** Every CHART 2 and CHART 3 cell is "no data", never 0%.
4. **Metric, not music.** CHART is our own score, made for this project, and we audit it ourselves; what we found need not hold for other scores. No result links CHART to sound or preference. The listening plan is a one-listener case study
   and is not used here.
5. **Prototype scorer.** Every CHART v1 and O-relative v2 value except the R7 verdicts is provisional until parity on the gated build.
6. **Evolving rules and selection.** Guards changed during the run, and all but HD1, for which we have no count, are known to have been set after the failures they catch; the
   record is shaped by revocation.
7. **Reference and provenance.** O is a V2 revision by Codex sessions
   (section 3.5), with no per-edit record and no nameable clean build commit. The 400 were made outside the app, with
   disclosed interventions. The 14 early industrial songs were sent no pinned guide, and the brief rows of 3 of the 400 songs were
   edited after sending.
8. **No authoring claim.** No ledger step has a model writer; the paper does not claim that the model wrote the edited charts, revised
   or improved the songs, or that diagnostics or typed tools improve authoring. <!-- CT-N; CT-C2, CT-C6, CT-C7, CT-C8; src: research-r8-assessment.md Part A §39; research-r7-d-v2.md §1.3 -->

**Conclusion.** An accepted chart can hold many lines without effect, and nobody was told; here our own example and guides may have helped to cause it. A score that steers an edit loop can be raised by edits that nobody judged musical, and the two pitch guards we tested cannot see a velocity edit. Both faults were cheap to test for, without a model call and without a listener. The present program still drops some lines without a message (section 2.2); how often it does so in model-written charts, and whether the edits made the songs better, stays open.

**Authorship and AI use.** The byline is the owner's decision. Agent sessions are process identifiers, not authors. Material AI work in the inputs is disclosed under the chosen venue's policy, which has not been checked. It includes
the model-written charts, the agent-written briefs for industrial 01-08, the agent-chosen edits and the V2 revision
behind O. The AI-use statement names the Codex sessions of section 3.5 as V2's
revisers.
<!-- CT-A9; src: research-r8-assessment.md Part A §40; reframe §49 decision 228e (O-6) -->

---

## Appendix A. Sources for the numbers

| Number(s) | Source file (hash where known) | Status |
|---|---|---|
| P-382, P-384, P-373, P-350, P-349; 196 funk | check-400.tsv 8f27494f via research-r8-assessment.md Part E §1 | settled |
| 13 re-calls over 9 songs; 25 two-turn, 18 joined; 106/29/94 intervention ids | research-r8-assessment.md Part E §2-4 | settled as research's file reads |
| 1,766/3,376 in 235/386; funk 150/402 in 58/200; industrial 1,616/2,974 in 177/186; 46 lines | a-strata.tsv b7a6f025 via research-r/r5codex/answers.md | simulation; in the delivered MIDI 1,763 without effect (emitted-loss-check.md) |
| 0 of 2,184 scripted lines; 719/7/60 writers | a-strata.tsv b7a6f025; steps.tsv snapshot f1ecb3c2 (786 steps) | defensible (simulation) |
| Joined 164/259 in 17; repaired 15/23 in 2 | a-strata.tsv b7a6f025 | defensible |
| parity400b: funk 199 agree, MIDI equal 200/200; industrial 193 agree, 7 held, MIDI equal 17, conductor-only 182, 067 refused; no note-level difference | f-programme/parity400b/parity-400.json 7853e87f… (MG-3666 amendment 002, prototype d94d66ce6) via reframe-mgchart-study2.md | repeated on gated build 5a4c65af3e on 2026-12-23, equal in all 400 rows (parity-400-gated.md); research's event-level check done 2026-12-23 (the 182 differ in key signature and text only) |
| Sent provenance: guide, template, system, example per song; 397/400 residual; 14 early songs with no pinned guide | eng-sent-provenance.tsv 966b9928… and .md | engineering derivation, read by research |
| 70 industrial twist songs, 24/23/23 | eng-twist-flags.tsv 9b1ff2c5… | engineering derivation, read by research |
| Rule versions; MG-3676 and MG-3628 0 verdict changes over 1,032 steps; what-if 10 + 68 refused under every version | f-programme/mg3676-rule-version.md; mg3628-t014-side-by-side.md, via reframe-mgchart-study2.md | settled as engineering's side-by-side, read by research |
| 8 grandfathered + 2 prospective (017-s011 90.004, 124-s004 90.001), a third logged later (025-s009 90.096), 0 of 13 in the official reading (velterm.tsv 7ab5ea4a); hooks 0/14, 0/5; denominators | reframe-mgchart-study2.md "Two prospective crossings"; music-crossing-denominators.tsv 2b8ccd4e… when cited, 6f010e51… on 2026-12-23 (counts unchanged) | provisional; [after parity] and the 203 re-proof |
| Corpus 22,202 files, 7,315 groups; Punk descriptive (0.529) | genre-statistics.json 1cb0d0c8… (after amendment 19; first run fc030899…); genre-concentration.tsv 12f90f37… via research-lakh.md §31-32 | record |
| Range score 161/165 at 1.0; c16 120/165 | research-r/epre/run1 ranking.tsv 8cc69788 via research-epre.md §9 | record (E-pre cancelled); one term read the wrong line in three songs, not rescored (R276) |
| Fault rules: stab 68%, clash 86%, clutter 83% of RnB files fire | rules 57a2c2e7…, target-proto/F/report.md via target-dialogue/DIALOGUE.md | engineering's table, not recomputed by research |
| CHART v2 (corpus-graded) attempt 1: C7 10.9%, C8 6.0%, C10 1.5% | chart2/s9.json 028b0c9c via research-chart2.md §9 | failed; attempt 2 locked in 7 genres, then report-only |
| CHART v2 on the corrected gate: C10 5 rises (hook development); C6 eligible 94.7% no gain | chart2/s9-mg3716.md a4b4750c via research-chart2.md §17 | failed; remedy (decision 302) rerun failed (§21) |
| CHART v2 remedy round 2: all bars pass except Jazz C6 eligible_old 2/31; v1 165 equal to the lock; 65/165 can reach 0.90 | chart2/s9-remedy2-870bf129b1.md 9c2333d7 via research-chart2.md §23 | failed one cell; owner re-locked all genres but Jazz as a disclosed post hoc exception (lock r2, §24) |
| O = V2 of 12-15 (200/200 match, 0/200 factory) | music-r9-part-a.md N-1 via reframe §49 | settled as hash matching; makers per R10-1 (research-r10-assessment.md) |
| R7: C1, C3 shares, failures, 679/782, C8 564/102, secondary | research-r/r7/report.md 6a1e76c4; prereg bf8aac3c; scorer 57375d3d | settled on the frozen scorer |
| Revocations 180/178/104 | revoked.tsv a69dfd52 via reframe §49 | settled |
| S84/S85, 77/78, 70 across 45 titles, 19 revoked | steps.tsv 554d438a via reframe §49 | settled |
| 8 grandfathered by id | 6794edcd6 (prototype 5) via reframe §49 | settled |
| 0/97 hook occurrences | hookmaps/index.tsv 72313570; Codex R8-13 | Music's figure, checked by Codex and by research (2026-12-23) |
| 17 of 50 ids undefined | research-r/nollm-oracle via reframe §49 | settled |
| 23 steps / 21 titles ablations; 141/141 v1 and v2 velocity; E1 drops; margins; v2 bound values; the 8 under v2 | controls-8-14; v2run numbers.txt; reachability.tsv; threshold-margins.tsv | [after parity] |
| RG7 38 to 5 (33 failed) | decision 147, reframe s41 | dated history; reconciliation with Music's timeline open |
| 1,192 silent notes in 59 steps | pressure snapshot 328b259a | dated cohort (12-16) |
| 34/193, 179/193; 7 V3s | Fixed timing limits.csv 56fe4361 | history |
| 48/80 mixed-step bound | corrected ceiling-vs-measured | optimistic bound only |
| R2 power and costs; design (i), cap about 1,700, floor 155 (owner, 2026-12-18) | research-r8-assessment.md Parts D, F; research-r9-assessment.md R9-37; research-r10-assessment.md O-1 (decision 228a) | design chosen; not run |

## Appendix B. Planned tables and figures

| Id | Content | Status |
|---|---|---|
| F1 | The layer: chart to MIDI and readback, with where reports happen | drawable now |
| F2 | Legacy loss by directive type and dialect, simulated and emitted | both counted (section 5.3) |
| F3 | R7 rise rate per operator per seed with Clopper-Pearson bars and the 25% line | from the R7 report |
| F4 | v1 against v2 per title, with the bound and the 90 line | [after parity] |
| T-A1 | Per-id disclosure table for the 400, predicates as columns | to build; unknowns marked |
| T-A2 | Conformance verdicts per directive class, defined against undefined ids | after the oracle freeze |
| T-A3 | Negative-results table with denominators, plus the positive control and an HD1 row | HD1 count open |
| T-A4 | Revocation rate by score band; verdict coverage | [after parity] for bands |
| T-A5 | One frozen replay of every registered step beside the dated history | after the gated build |

<!-- src: research-paper-improvements.md A.11 -->

## Appendix C. Side study, used by neither claim: an exploratory comparison with today's factory (Factory-200)

Factory-200 asks a descriptive question: do songs from today's factory resemble the historical 400? It is an
exploratory development run, not a study of record, and it is not a test of whether the new factory reproduces the old
one. That test is a separate, paired design, and Factory-200 is never pooled with it or cited as confirming it. By its file time,
the protocol was created about 2 h 24 min before the first send. It was edited later, and no hash of the first version was kept.
<!-- no §1.3 row; context, not a claim; src: factory200-protocol.md (purpose, (a), (c)) -->

**Design.** The factory wrote 100 new funk and 100 new industrial charts through the CLI route, one headless call per
song, with plugins off, model claude-opus-5-5 and max_tokens 128000. High effort was requested but never passed to the CLI, so these songs ran at its default effort (documented as medium; the level itself was not recorded). Briefs came from the factory's own brief generator
with fresh seeds; none repeats a brief of the 400, and no title repeats a title of the 400. The comparison is therefore
distributional, not paired. The originals are taken at their first published version. Both sets were scored by the same
binary (lock r2) under the same rules, in report mode only: funk through the R&B profile of the corpus-graded CHART v2 (section 4.8, scale 0 to 1; not the v2 of section 2.4), industrial through
its metal profile. Nothing was targeted or shown to the factory. Every cell stays in the denominator. For each measure
we report medians and Cliff's delta (above 0: the new songs are higher) with a 95% bootstrap interval (2,000
resamples). A measure is "different" when the interval excludes 0, "similar" when it lies inside ±0.147, and
"inconclusive" otherwise. When the interval excludes 0 and also lies inside ±0.147, we say that the difference is smaller than the margin.
<!-- src: factory200-protocol.md (a)-(c), rulings 1-2; f200-compare/REPORT.md "Inputs" (compare.py 4ade87ce,
compare.json ecae344d) -->

**Results.** For funk, the new songs score a little higher on CHART (median 0.898 against 0.868; delta +0.23 [0.11,
0.36]) [after parity], and chart-text errors are inconclusive (2 of 100 against 4 of 200; difference 0.0 points, 95% interval -3.4 to +5.1). Bars are inconclusive (+0.06 [-0.10, 0.21]);
the new songs have more notes (+0.19 [0.05, 0.33]) and lanes (+0.34 [0.20, 0.47]) and fewer sections (-0.32 [-0.45,
-0.20]). For industrial, CHART is inconclusive (0.804 against 0.787; +0.12 [-0.02, 0.25]), while CHART before gates is
higher (+0.20 [0.07, 0.33]) [after parity]. The new industrial songs are longer and denser: bars +0.42 [0.29, 0.54],
sections +0.35 [0.22, 0.47], notes +0.45 [0.33, 0.57]; lanes are slightly higher, by less than the margin (+0.08 [0.045, 0.12]). Two terms of the
CHART score depend on length by construction, in opposite directions, and carry up to 0.20 of a score. That is more than the
gaps between these medians, so length may explain part of the CHART comparison, in either direction. More of them fail a check. Chart-text
errors rise from 12 of 200 to 21 of 100 (+15 points [7, 24]), range-gate failures from 4 of 200 to 9 of 95 built (+7.5
points [2, 15]), and today's judge holds 16 of 100 (11 for unwritten silence, 5 not built), against 1 of 100 funk. The
error counts of the originals agree with section 3.2: 4 + 12 = 16, the songs delivered with checker errors. All new
charts were counted at their first reply, with one attempt each in our records and no repair. Below our factory, Claude Code by itself sent three funk requests (cells 038, 060, 076) a second time after the first got no answer; whether those first requests were processed is unknown, and our records did not show it (found 2026-12-23). Without the three songs no funk verdict changes (largest change in delta 0.025); counted as failures instead, 5 rather than 2 of 100 funk cells fail; one industrial chart (041, never built, so in no score) was cut off at the output limit and continued by the CLI under its own resume message, and our factory kept only the second part. Joined, the two parts have no chart-text error, so one of the 21 errors and one of the 5 unbuilt songs are faults of our software, not of the model.
<!-- src: REPORT.md results table and addendum; 16 = 400 minus P-384 (Table 1) -->

**Limits.** These outweigh the results. (1) The originals are the published songs: any that failed or were repaired
before publication are invisible, so the industrial error gap may partly reflect survivorship, and today's judge (section 3.4) was not
run on the originals here. The originals were not compared byte for byte with their raw replies. (2) The original
industrial briefs were written by agents, as far as is known (section 3.1), and the new ones generated, so length and density may come from the brief rather
than the factory. (3) Effort differs: the original runs passed high effort and the new ones did not, so any difference above may come from effort rather than from the factory. The CLI version, plugin setting and dates also differ from the original runs. The system text does not differ: the new songs were given the same one as the originals, through `--system-prompt` (for the industrial originals this is shown for songs 015 to 200; the record of the first 14 does not name it). (4) The protocol fixed a
hashed, interleaved send order; only positions 1-9 followed it, and the rest ran per genre in cell-number order, so
time and usage drift can line up with genre and, within a genre, with position in the brief pool. No cell was chosen,
skipped or resent on its outcome. Each genre is compared with its own originals, which limits the effect here; on the
55 industrial cells that overlap funk in time, every verdict holds except length in seconds, which becomes
inconclusive. (5) Many measures were tested without multiplicity correction. (6) The funk CHART summary was seen before
the analysis was run. (7) CHART on a MIDI file cannot see chart-text errors: funk 91 and 96 score 0.898 and 0.962 as
MIDI and 0 as chart text. Leaving out the first songs sent, a pilot at positions 1-9, changes no verdict; leaving out the held songs moves industrial
energy_arc from inconclusive (-0.04 [-0.17, 0.08]) to similar (+0.01 [-0.12, 0.14]). Nobody listened to these songs for research, and nothing here describes how
they sound.
<!-- CT-N; src: REPORT.md "Limits"; effort-correction-2026-12-22.md; factory200-protocol.md DEVIATION 2026-12-20 ~21:00 EST -->

## Appendix D. Internal records behind the text

The text says what was decided or built. This table gives the number of the decision, the feature id, the build, the file or
the session behind it, by section of the paper. "Decision" is an entry in the project owner's decision log, which is
not public; the source comments name the research record that quotes it. "MG-" is a feature in the project's work ledger
(`.autonomy/ledger.json` in the repository). A hash is the first digits of a sha256 or of a git commit. Files named without a folder lie in
the project's research records; most are not public (see "Data and code"). `research-review-audit/` is a folder under docs/lab in the repository. Session names are process identifiers, not authors.

**How to read the comments in the source of this paper.** Each claim carries an HTML comment naming its claims-table row and its source file.
Row ids: CT-A1..A9 are the "Defensible today" column, rows 1-9; CT-B1..B9 the "Needs gated parity (or a gated build)"
column; CT-C1..C9 the "Needs new experiments" column; CT-N is the "Never claimed" line under the table.

**Table D1. Decisions, features, builds, files and sessions, by section.**

| Section | What it is | Id, hash or name | Where to look |
|---|---|---|---|
| Front matter | Status of this draft; claims table and its fixed text | decision 224 (2026-12-17); decision 211; sha256 585a8c84… | research-r7-d-v2.md §1.3 |
| Front matter | Parity proof on a gated E1 build before a scorer value is cited | decisions 180, 182, 203 | decision log |
| Front matter | Parity run over the 400 | parity400b | section 2.2 below |
| Front matter | Advice on the venue | OD-A | research-r8-assessment.md, Part A §36 |
| 1 | The primary claim has two halves | decision 185 | decision log |
| 1, 4.4, 4.5 | The eight are kept by an explicit list | decision 184 | decision log |
| 1, 4.5, 4.7 | The two prospective crossings reported with the eight | 017-s011, 124-s004 | Table 5a |
| 2.1 | The program's main branch that is described | 86b04d6225 (2026-12-22) | the program's repository |
| 2.2 | Reader and checker | MG-3570 | work ledger |
| 2.2 | Expander, the C++ port of the harness builder | MG-3571 | work ledger |
| 2.2, 3.3 | Independent readback; check of the port against the delivered songs | MG-3572 | work ledger |
| 2.2 | Writer from note records to chart text | MG-3605 | work ledger |
| 2.2 | Exact event delta of an edit | MG-3595 | work ledger |
| 2.2 | Warnings about lines without effect | MG-3620 | work ledger |
| 2.2 | Cases without a message: the last three (`over`, derived lanes, swing) | - | `research-review-audit/format-texts-against-reader.md` |
| 2.2 | Count of the first five cases in 700 later songs | - | `research-review-audit/silent-cases-count.md` |
| 2.2 | Line that placed each exported note | MG-3677 | work ledger |
| 2.2, 3.4 | Parity run over the 400: feature and prototype build; its log names both this build and the earlier commit that the report itself names | MG-3666 amendment 002; prototype d94d66ce6; earlier commit 79f420d9c | parity400b/parity-400.json, sha256 7853e87f… |
| 2.2, 3.4 | The same run on the gated build | 5a4c65af3e (2026-12-23) | `research-review-audit/parity-400-gated.md` |
| 2.3 | Registration script and acceptance script | stepreg; accept.py | reframe-mgchart-study2.md §12, §49 |
| 2.4, 4.3 | CHART v2 has no threshold | decision 205 | decision log |
| 2.4 | Frozen definition of CHART v2 | 8b625170 | reframe-mgchart-study2.md §46 |
| 3.1 | Session whose spread rules shaped the briefs of industrial 015-200, and that ran the industrial factory | PM session | research-r8-assessment.md, Part C §7 |
| 3.1 | Session whose agent ran the funk factory | lead session | run logs; research-r8-assessment.md, Part C §7 |
| 3.1 | Harness script after the model call | factory.py | research-factory-howitworks.md |
| 3.2 | Prototype build that ran the checker over the 400 | 997b3248f | check-400.tsv 8f27494f |
| 3.2 | Archived reply; delivered effective source | reply.txt; source.txt | the harness's folder for each song |
| 3.3 | Session that repaired industrial 148 by hand | PM session | research-r8-assessment.md, Part E §2-4 |
| 3.3 | Script that rebuilt the MIDI of 92 songs | fix_bends.py | research-r8-assessment.md, Part E §2-4 |
| 3.3 | System text and prompt template go into the repository | decision 214 | decision log |
| 3.4 | The 8 held songs stay delivered, marked "held by today's judge-400" | decision 219 | decision log |
| 3.5, 7, 9 | Sessions that made O: Music A revised, coordinated and installed it, using three worker sessions and the 80 submissions of Music B | Codex Music sessions (A coordinating, three workers, B submissions) | research-r10-assessment.md |
| 3.5 | Commit against which the working tree had 21 modified files | 599c732da | reframe-mgchart-study2.md |
| 3.5 | Record linking reply, factory MIDI and V2; its split in two | N1, decision 225; decision 228 | decision log |
| 4.1 | Plan of the counterfactual study (R7) | sha256 bf8aac3c… | r7-counterfactual-prereg.md |
| 4.1 | Pinned scorer copy used by that study | sha256 57375d3d… | research-r/r7/report.md |
| 4.2 | The score-free selection may be shown only as a labelled sensitivity analysis | decision 186 | decision log |
| 4.3 | Comparison rule: a step whose known terms differ from O's is inconclusive | ruling 134 | reframe-mgchart-study2.md §47 |
| 4.4 | First rule set, stamp 128 | decision 128 | research-r8-assessment.md, Part A §38 |
| 4.4, 4.5 | Second rule set, stamp 128-142; the historical stamp of the eight is `128-142+RG7+HD1` | decisions 128-142 | research-r8-assessment.md, Part A §38 |
| 4.4 | Newly silent notes block a step | decision 140 | research-r8-assessment.md, Part A §38 |
| 4.4 | Register guard RG7 | decision 147 | reframe-mgchart-study2.md §41 |
| 4.4 | Harmony guard HD1 | decision 153 | research-r8-assessment.md, Part A §38 |
| 4.4 | Lead-entropy guard E1 | decision 160 | research-r8-assessment.md, Part A §38 |
| 4.4, 4.5, 4.7 | Session that kept the later RG7 timeline and made the hook maps | Music | hookmaps/index.tsv 72313570 |
| 4.4 | The 275-step snapshot | sha256 328b259a… | research-r8-assessment.md, Part A §37 |
| 4.4 | Revocations, the snapshot reported (180 events) | revoked.tsv a69dfd52… | reframe-mgchart-study2.md §49 |
| 4.4 | Revocations, an earlier snapshot: 160 events over 158 steps and 87 titles | revoked.tsv 26eef43d | reframe-mgchart-study2.md §49 |
| 4.4 | Revocations, an earlier snapshot: 173 over 171 steps and 100 titles | revoked.tsv 394a3101 | reframe-mgchart-study2.md §49 |
| 4.4 | Revocations, a later snapshot: 181 events over 179 steps and 104 titles; the added event is 051-s005, a length refusal under decision 141 | revoked.tsv 54d101c3… | reframe-mgchart-study2.md §49 |
| 4.5 | Step ledger, the state counted for S84 and S85 | steps.tsv 554d438a | reframe-mgchart-study2.md §49 |
| 4.5 | The step that S85 adds to S84 | 075-s003 | reframe-mgchart-study2.md §49 |
| 4.5 | Change that limits the exceptions to the eight, by id | commit 6794edcd6 (prototype 5) | reframe-mgchart-study2.md §49 |
| 4.7 | Crossings wait for a new proof on the gated build | decision 203 | decision log |
| 4.7 | The third prospective crossing; the two split steps | 025-s009; 163-s008, 166-s006 | reframe-mgchart-study2.md, "Third prospective crossing" |
| 4.7 | The official count holds the velocity-range term at O's value | decision 242; MG-3702 | velterm.tsv 7ab5ea4a |
| 4.7 | The parked study of prospective attainment | R8 | reframe-mgchart-study2.md §49 |
| 4.8 | Rule that a genre led by few artists is descriptive only | amendment 19 | research-lakh.md |
| 4.8 | The cancelled edit study and its cancellation | E-pre; decision 265 | research-epre.md §9 |
| 4.8 | The corpus-graded CHART v2: gate, graded mean, pass at 0.90 | decision 271 | research-lakh.md, amendment 20 |
| 4.8 | The frozen gameability check | - | research-lakh.md §9 |
| 4.8 | Attempt 2 approved | decision 274 | research-chart2.md §10 |
| 4.8 | The remedy approved | decision 302 | research-chart2.md §20 |
| 4.8 | The last set of three changes approved | decision 309 | research-chart2.md §22 |
| 5.3 | Each line matched to the delivered MIDI | - | `research-review-audit/emitted-loss-check.md` |
| 5.4 | The no-model companion; who builds which part | MG-3674; decision 209 | work ledger; decision log |
| 5.4, 5.5, 6 | The format reference | MG-3682 | `docs/mgl/chart.md` in the repository |
| 5.4, 5.5, 6 | The oracle is derived again from the format reference before it is frozen | decision 230 | decision log |
| 5.5 | The format reference read against the program | - | `research-review-audit/format-texts-against-reader.md` |
| 6 | Two designs drafted; design (i) chosen with a first cap of 1,550 USD-equivalent | decision 204; decision 228a | decision log; research-r10-assessment.md O-1 |
| 6 | One approval of each exact recorded batch plan | decision 201 | decision log |
| 6 | The legacy arm keeps the format guide of the 400, not their exact prompts | decision 206 | decision log |
| 7 | Per-title record that links reply, factory MIDI and V2 for new parents | MG-3686 | work ledger |
| 7 | Runs whose verdict records were not kept | prototype-4 | research-r8-assessment.md, Part B R8-2 |
| 7 | Record that binds a verdict to its rule hashes | MG-3652 | work ledger |
| 9 | The AI-use statement names the Codex Music sessions (A coordinating, three workers, B submissions) as V2's revisers | decision 228e | reframe-mgchart-study2.md §49 |

**Table D2. Sent prompt components of the 400 songs, section 3.1 (sha256 prefixes; guide pins compared in send form, the pin minus its final LF).**

| Songs | Guide sent | Template | System | Example | Twist |
|---|---|---|---|---|---|
| Funk 001-200 | pin funk-used-001-200 (send form 750ac411) | fadea27c | 557edda8 | af453660 | none |
| Industrial 015-200 | pin industrial-1212, 0af58319 (send form 663b0b87) | c1c4fd74 | 1ee6769d | 1957246d | 70 songs |
| Industrial 01-14, except 09 | none: 68140447 (unpinned) | 4fe1581d | 1ee6769d | 1957246d | none |
| Industrial 09 | none: 2f8b42ab (unpinned) | not kept | 1ee6769d | ef42ac07 (not kept) | none |

**Table D3. Rule versions of the second rule set (128-142), section 4.4, over the registered steps.**

| Version | Rule hashes (128-142; chain_revoked) | Verdict changes in its side-by-side check |
|---|---|---|
| before MG-3678 | 851e406c | - |
| MG-3678 | 47f9e17c; c06bf6c9 | not counted in our sources |
| MG-3676 (named note matchers) | 6e6dd77c; 638b6147 | 0 of 1,032 steps |
| MG-3628 (audibility receipts; side-by-side before merge) | ddf3b79d; 8ab51a76 | 0 of 1,032 steps; 0 newly strict; 0 cells cleared (none was possible: the rule never changes a verdict, and no receipt exists for the 8 pending titles) |

MG-3676 only adds report fields that name the note matcher. Its hashes moved because the shared verdict function is
hashed into both rules; every verdict still uses the same matcher. A separate what-if, which paired final notes with O
by identity instead of that matcher, would flip the silent-note verdict on 10 steps and change only counts on 68 more.
That is not an effect of MG-3676: decision 140 refuses all 78 under every version, and none of them is among the 8. The
first 180 rows of the current revoked.tsv reproduce the a69dfd52 snapshot exactly.

## Data and code

The MidiGenesis source code is public on GitHub under the MIT licence. The charts, the prompts and the tables behind this paper are not public yet, so a reader cannot open the sources that Appendix A
names by a local path. A data package is being prepared for the submission; what goes into it is not decided. The raw answer records are not meant for release, because they hold session and account data.
Files of the music collections used in Section 4.8 are not shared; this paper gives totals only.

## References

**Preprint** marks works read only as a preprint and for which no published version is given here. Works read as a preprint whose published version is known carry both identifiers; none was compared with its version of record.

- Thierry Bertin-Mahieux, Daniel P. W. Ellis, Brian Whitman and Paul Lamere (2011). The Million Song Dataset. Proceedings of the 12th International Society for Music Information Retrieval Conference (ISMIR 2011), pp. 591-596. doi:10.5281/zenodo.1415820.
- Keshav Bhandari, Sungkyun Chang, Abhinaba Roy, Francesca Ronchini, Emmanouil Benetos, Dorien Herremans and Simon Colton (2026). Text2Score: Generating Sheet Music From Textual Prompts. arXiv preprint. arXiv:2605.13431v2. **Preprint.**
- Congren Dai, Danni Zhao, Enyang Liu, Michael Ching Yam, Zhancheng Guo, Siyi Gu, et al. (2026). Verifier-Guided Twelve-Tone Composition: A Generate-Verify-Repair Harness for Symbolic Music Generation. arXiv preprint. doi:10.48550/arxiv.2607.11334; arXiv:2607.11334. **Preprint.**
- Qixin Deng, Qikai Yang, Ruibin Yuan, Yipeng Huang, Yi Wang, Xubo Liu, et al. (2024). ComposerX: Multi-Agent Symbolic Music Composition with LLMs. Proceedings of the 25th International Society for Music Information Retrieval Conference (ISMIR 2024), San Francisco, pp. 669-679. doi:10.5281/zenodo.14877425; arXiv:2404.18081v2.
- Zhengyang Ding (2026). Executable but Wrong: Verifier-Grounded Contracts and Counterexamples for LLM-Generated Music Programs [StruSpec]. engrXiv preprint, August 2026, not peer reviewed. doi:10.31224/7995. **Preprint.**
- André Ricardo Ducca Fernandes, Jean-Pierre Briot, Simone Diniz Junqueira Barbosa and Hélio Côrtes Vieira Lopes (2026). From One-Shot Generation to Incremental Music Composition: Adapting a General-Purpose Instruction LLM for Persistent Symbolic Editing. arXiv preprint. doi:10.48550/arxiv.2609.34994; arXiv:2609.34994. **Preprint.**
- Francesco Foscarin, Florent Jacquemard and Raphaël Fournier-S'niehotta (2019). A diff procedure for music score files. 6th International Conference on Digital Libraries for Musicology (DLfM 2019), pp. 58-64. doi:10.1145/3358664.3358671.
- Leo Gao, John Schulman and Jacob Hilton (2023). Scaling Laws for Reward Model Overoptimization. ICML 2023, PMLR 202:10835-10866. arXiv:2210.10760.
- Yuan Gao (2026). SeraEdit: Scoped and validated language-guided MusicXML editing. SoftwareX 36, 103158. doi:10.1016/j.softx.2026.103158. Read as the author's R1 manuscript in the Zenodo deposit doi:10.5281/zenodo.23117392.
- Cheng-Zhi Anna Huang, Hendrik Vincent Koops, Ed Newton-Rex, Monica Dinculescu and Carrie J. Cai (2020). AI Song Contest: Human-AI Co-Creation in Songwriting. ISMIR 2020, pp. 708-716. doi:10.5281/zenodo.4245530; arXiv:2010.05388.
- Nicolas Jonason, Luca Casini and Bob L. T. Sturm (2025). SMART: Tuning a symbolic music generation system with an audio domain aesthetic reward. arXiv preprint. arXiv:2504.16839v1. **Preprint.**
- Yewon Kim, Apurva Gandhi, David Chung, Graham Neubig and Chris Donahue (2026). Decomposer: Learning to Decompile Symbolic Music to Programs. arXiv preprint. arXiv:2607.01849v1. **Preprint.**
- Keon Ju Maverick Lee, Jeff Ens, Sara Adkins, Pedro Sarmento, Mathieu Barthet and Philippe Pasquier (2025). The GigaMIDI Dataset with Features for Expressive Music Performance Detection. Transactions of the International Society for Music Information Retrieval 8(1):1-19. doi:10.5334/tismir.203; arXiv:2502.17726.
- Alexander Lerch, Claire Arthur, Nick Bryan-Kinns, Corey Ford, Qianyi Sun and Ashvala Vinay (2025). Survey on the Evaluation of Generative Models in Music. ACM Computing Surveys 58(4):1-36. doi:10.1145/3769106; arXiv:2506.05104.
- Jiajia Li, Lu Yang, Mingni Tang, Cong Chen, Zuchao Li, Ping Wang and Hai Zhao (2024). The Music Maestro or The Musically Challenged, A Massive Music Evaluation Benchmark for Large Language Models [ZIQI-Eval]. Findings of the Association for Computational Linguistics: ACL 2024, pp. 3246-3257. doi:10.18653/v1/2024.findings-acl.194; arXiv:2406.15885v1 (the edition read).
- Xia Liang, Xingjian Du, Jiaju Lin, Pei Zou, Yuan Wan and Bilei Zhu (2024). ByteComposer: a Human-like Melody Composition Method based on Language Model Agent. arXiv preprint. arXiv:2402.17785v2. **Preprint.**
- Ryan Louie, Andy Coenen, Cheng Zhi Huang, Michael Terry and Carrie J. Cai (2020). Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models. CHI 2020, pp. 1-13. doi:10.1145/3313831.3376739.
- Di Lu, Xinran Zhang, Yan Gao, Yuan Zhang, Xiaoqing Wang, Qingwen Zhou, et al. (2026). IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW. arXiv preprint (accepted for the AAAI 2027 Demonstration Program, per arXiv). arXiv:2611.29225v1. **Preprint.**
- Aman Madaan, Niket Tandon, Prakhar Gupta, Skyler Hallinan, Luyu Gao, Sarah Wiegreffe, et al. (2023). Self-Refine: Iterative Refinement with Self-Feedback. Advances in Neural Information Processing Systems 36 (NeurIPS 2023), pp. 46534-46594. doi:10.52202/075280-2019; arXiv:2303.17651.
- Martin E. Malandro (2023). Composer's Assistant: An Interactive Transformer for Multi-Track MIDI Infilling. Proceedings of the 24th International Society for Music Information Retrieval Conference (ISMIR 2023), pp. 327-334. doi:10.5281/zenodo.10265291; arXiv:2301.12525.
- Néstor Nápoles, Gabriel Vigliensoni and Ichiro Fujinaga (2018). Encoding Matters. Proceedings of the 5th International Conference on Digital Libraries for Musicology (DLfM 2018), Paris, pp. 69-73. doi:10.1145/3273024.3273027.
- Danilo de Oliveira, Simon Welker, Julius Richter and Timo Gerkmann (2024). The PESQetarian: On the Relevance of Goodhart's Law for Speech Enhancement. Interspeech 2024, pp. 3854-3858. doi:10.21437/Interspeech.2024-2051; arXiv:2406.03460.
- Alexander Pan, Kush Bhatia and Jacob Steinhardt (2022). The Effects of Reward Misspecification: Mapping and Mitigating Misaligned Models. ICLR 2022. arXiv:2201.03544.
- Jakub Poćwiardowski, Mateusz Modrzejewski and Marek S. Tatara (2025). M6(GPT)3: Generating Multitrack Modifiable Multi-Minute MIDI Music from Text using Genetic Algorithms, Probabilistic Methods and GPT Models in any Progression and Time Signature. 2025 IEEE International Conference on Multimedia and Expo Workshops (ICMEW), pp. 1-6. doi:10.1109/ICMEW68306.2025.11152218; arXiv:2409.12638v3 (the edition read).
- Xingwei Qu, Yuelin Bai, Yinghao Ma, Ziya Zhou, Ka Man Lo, Jiaheng Liu, et al. (2024). MuPT: A Generative Symbolic Music Pretrained Transformer. ICLR 2025. arXiv:2404.06393v4 (2024, the edition read and cited).
- Colin Raffel (2016). Learning-Based Methods for Comparing Sequences, with Applications to Audio-to-MIDI Alignment and Matching. PhD thesis, Columbia University. doi:10.7916/d8n58mhv. Cited for the Lakh MIDI Dataset, https://colinraffel.com/projects/lmd/.
- Colin Raffel and Daniel P. W. Ellis (2016). Extracting Ground-Truth Information from MIDI Files: A MIDIfesto. 17th International Society for Music Information Retrieval Conference (ISMIR 2016). doi:10.5281/zenodo.1418233.
- Hendrik Schreiber (2015). Improving Genre Annotations for the Million Song Dataset. Proceedings of the 16th International Society for Music Information Retrieval Conference (ISMIR 2015), Málaga, pp. 241-247. doi:10.5281/zenodo.1414760. Annotations: https://www.tagtraum.com/msd_genre_datasets.html.
- Joar Skalse, Nikolaus H. R. Howe, Dmitrii Krasheninnikov and David Krueger (2022). Defining and Characterizing Reward Hacking. Advances in Neural Information Processing Systems 35 (NeurIPS 2022), pp. 9460-9471. doi:10.52202/068431-0687; arXiv:2209.13085.
- Matteo Spanio, Mohammad Torabi, Andrea Poltronieri and Antonio Rodà (2026). Can LLMs understand LilyPond? A benchmark for symbolic music generation and understanding [LilyBench]. Ital-IA 2026: 6th National Conference on Artificial Intelligence (CINI), Rome. doi:10.48550/arxiv.2606.08722; arXiv:2606.08722.
- Lucas Theis, Aäron van den Oord and Matthias Bethge (2016). A note on the evaluation of generative models. ICLR 2016. arXiv:1511.01844.
- Yashan Wang, Shangda Wu, Jianhuai Hu, Xingjian Du, Yueqi Peng, Yongxin Huang, et al. (2025). NotaGen: Advancing Musicality in Symbolic Music Generation with Large Language Model Training Paradigms. Proceedings of the Thirty-Fourth International Joint Conference on Artificial Intelligence (IJCAI 2025), pp. 10207-10215. doi:10.24963/ijcai.2025/1134; arXiv:2502.18008v5 (the edition read).
- Shih-Lun Wu and Yi-Hsuan Yang (2020). The Jazz Transformer on the Front Line: Exploring the Shortcomings of AI-composed Music through Quantitative Measures. Proceedings of the 21st International Society for Music Information Retrieval Conference (ISMIR 2020), pp. 142-149. doi:10.5281/zenodo.4245389; arXiv:2008.01307.
- Tongshuang Wu, Michael Terry and Carrie Jun Cai (2022). AI Chains: Transparent and Controllable Human-AI Interaction by Chaining Large Language Model Prompts. CHI 2022, pp. 1-22. doi:10.1145/3491102.3517582; arXiv:2110.01691.
- Yusong Wu, Stephen Brade, Aleksandra Teng Ma, Tia-Jane Fowler, Enning Yang, Berker Banar, et al. (2026). Generative Adversarial Post-Training Mitigates Reward Hacking in Live Human-AI Music Interaction. International Conference on Learning Representations (ICLR 2026). doi:10.48550/arXiv.2511.17879; arXiv:2511.17879.
- Peiwen Xing, Aske Plaat and Niki van Stein (2025). CoComposer: LLM Multi-agent Collaborative Music Composition. arXiv preprint. arXiv:2509.00132v1. **Preprint.**
- Yichen Xu (2026). Libretto: Giving LLM Agents a Sense of Musical Structure. arXiv preprint. arXiv:2606.22708v1. **Preprint.**
- Li-Chia Yang and Alexander Lerch (2020). On the evaluation of generative models in music. Neural Computing and Applications 32(9):4773-4784 (online 2018). doi:10.1007/s00521-018-3849-7.
- Dingyao Yu, Kaitao Song, Peiling Lu, Tianyu He, Xu Tan, Wei Ye, et al. (2023). MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models. Proceedings of EMNLP 2023: System Demonstrations, pp. 246-255. doi:10.18653/v1/2023.emnlp-demo.21; arXiv:2310.11954v2.
- Ruibin Yuan, Hanfeng Lin, Yi Wang, Zeyue Tian, Shangda Wu, Tianhao Shen, et al. (2024). ChatMusician: Understanding and Generating Music Intrinsically with LLM. Findings of the Association for Computational Linguistics: ACL 2024, pages 6252-6271 (Bangkok, Thailand). doi:10.18653/v1/2024.findings-acl.373; arXiv:2402.16153.
- Yixiao Zhang, Akira Maezawa, Gus Xia, Kazuhiko Yamamoto and Simon Dixon (2023). Loop Copilot: Conducting AI Ensembles for Music Generation and Iterative Editing. arXiv preprint. arXiv:2310.12404v2. **Preprint.**
- Jiahao Zhao, Yunjia Li, Wei Li and Kazuyoshi Yoshii (2025). ABC-Eval: Benchmarking Large Language Models on Symbolic Music Understanding and Instruction Following. ICASSP 2026, pp. 16072-16076. doi:10.1109/icassp55912.2026.11463289; arXiv:2509.23350v1 (2025, the edition read and cited).
- Ziqian Zhong, Aditi Raghunathan and Nicholas Carlini (2025). ImpossibleBench: Measuring LLMs' Propensity of Exploiting Test Cases. ICLR 2026. doi:10.48550/arXiv.2510.20270; arXiv:2510.20270v1 (2025, the edition read and cited).
- Ziya Zhou, Yuhang Wu, Zhiyue Wu, Xinyue Zhang, Ruibin Yuan, Yinghao Ma, et al. (2024). Can LLMs "Reason" in Music? An Evaluation of LLMs' Capability of Music Understanding and Generation. ISMIR 2024, pp. 103-110. doi:10.5281/zenodo.14877281; arXiv:2407.21531v1 (the edition read).

Tags in section 4.8: Last.fm dataset of the Million Song Dataset, http://millionsongdataset.com/lastfm/ (research only, strictly non-commercial; read 2026-12-23).
