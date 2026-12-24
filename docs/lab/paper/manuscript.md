**Internal RC1 exploratory research. Not for submission.**

# MidiGenesis RC1: an internal exploratory report on a plan-to-MIDI system

Earlier title: "MidiGenesis: A Deterministic Symbolic-Composition System and an Offline Audit, with a Replay of 183
Recorded LLM-Written Plans". Repository: MidiGenesis (public on GitHub, no release). Licence: MIT.

**Status.** Internal report. It will not be submitted. It is not peer reviewed: every review of it was a simulated,
AI-assisted pass. One team, one Windows host and no human participants. No listening result is reported here; the planned blind session was not held, and none is planned before the 400 USD study (Section 6.4, Slot L). Everything from runs is
exploratory and descriptive. By the owner's decision of 2026-12-09, RC1 is registered exploratory: its entries were registered and frozen before the runs, but the freeze and the runs were a dry run of the machinery and the MIDI production system, to develop a strategy for later research worth peer review. Registration fixes what ran and how it is analysed; it makes no result confirmatory. Studies started after the freeze are separate exploratory studies (Section 6.4). The registered primary question is not answered here. The later study planned under a 400
USD hard cap (the "400 USD study") does not take it up either. Its latest draft asks a narrower question: whether typed musical
tools help against the same plan-only workflow (Section 10.3). It is the next study. It is a draft (not registered, not sealed), the owner held it on
2026-12-11, and no part of it has started. It is planned as a pre-specified exploratory study on briefs written by an AI agent session, so it will make no
confirmatory claim. A paid pilot comes first. Any further paid spending is planned, subject to the owner's funding decision: a
separate, dated owner decision on fixed arithmetic. The 400 USD study cites this report only as design rationale, never as evidence.
Section 9 lists the claims this report does not make.

**Terminology.** Rounds were the project's former planning batches; work is now tracked in one living backlog.

---

## Abstract

Language models can write music as every note, as code, as score edits or as a song
plan that other engines expand (Section 2). In the open-source system MidiGenesis, a
language model (Claude or a local Qwen) writes a song plan in a language whose
syntax, names and ranges are checked (MGL). Seeded engines turn the plan into MIDI,
and a versioned workspace with locks guards edits. None of the sixteen systems we
compared reports a replay test of what its language model wrote (Table 1). We ask
two descriptive questions, offline and on one machine: does the deterministic part
of the system repeat its output for plans it was given, and do the system's own
metrics pass basic checks? We do not answer the registered primary question, whether
this combination brings advantages or disadvantages under matched tasks and
resources: no arm compared plans with direct note writing, or models with each
other, at a matched budget. We compare no models and claim nothing about musical
quality.

**Replay.** On one pinned build we replayed the 183 plans that an earlier build had accepted from Claude and Qwen (of 229 recorded
cells). Of the 183, 58 had needed a second repair, one more than the product allows. All remained valid, and every realisation was
byte-identical on rerun and matched the earlier build's output (two after a MIDI-export format change). This was expected, because the
plan language and the engines had not changed between the two builds. A roundtrip from the notes to an engine-free plan and back (it
does not recover the model's plan) lost 8 overlapping notes. The 176 scored plans stated the asked key and the hinted tempo in their
metadata, which says nothing about the notes. **Main negative result.** Validated is not realised: 79 of the 183 plans held constructs
that the compiler accepts but does not generate. The examples we sent to the models showed both kinds, so this share describes our
instructions as well as the language. Only 2 of 24 generated projects roundtripped exactly, because the engines emit same-pitch
overlapping notes (Sections 5.5 and 5.8). **Other checks.** Seven experiments, planned before the runs, partly hit ceilings by design.
What they found is post hoc: a parser that falls back to a default genre, silent integer truncation, the overlapping notes, and two
metrics that our plan gave to the wrong test. On the later RC1 build the composite score ranked trivial patterns above all 24 test songs
(E59; less clearly on the seven metrics that every item has), and 39 metrics changed under a control that should leave them unchanged
(E64). A later check traced those changes to what the first MIDI file loses, mostly the track roles. No result here comes from the
sealed holdout.

The RC1 runs (42 registered entries, the paid supplement and the registered paid research run RP-031, all on the frozen release-candidate build) are exploratory: a dry run, to plan later research. The owner ended
them on 2026-12-12, before the planned window closed. Later studies are reported apart (Section 6.4). **RC1 counts (Slot A).** Of the 42 entries, 39 were attempted; 35 attempts completed with a valid outcome and 4
failed, so 7 entries are not run (E15, E26, E32, E44 and E52; E43 and E63, holdout sealed). Of the 35, 25 gave a result and 10 were not estimable. Of the 25, 18 are recorded as support; 15 of them met a registered
criterion and three had none (E11, E39, E60). Another 3 did not meet their criterion (outcome `null`: E03 has dead zones in swing; in E10 and E17 almost no song differed, so they say little either way) and 4 went
against their criterion (E41, E49, E59, E64). Most of the 15 carry less than their names suggest (Section 6.2); one, E50, also meets the rule registered to count against it, and only 3 of its 83 error codes could
show a difference in its main comparison. **Paid lines.** Of 1,064 counted model cells, 736 gave no accepted plan or song (Slot C). Of these, 119 stopped at our own limit of two tool turns, and most of the others
broke rules that our language reference leaves out or shows in no example. So this is no failure rate of the product, the models or the language. One registered contrast compared plans of the product's role route
(arm C) with the best ranked of ten single plans (arm D), designed to match arm C's median cost. It did not show higher adherence for arm C (shift 0.000, 95% interval 0.000 to 0.500, Holm-adjusted p = 0.117, 30
briefs, of which 10 differed), which does not show that the arms are equal. Arm C always ran after the other arms, had other instructions and one repair call, and failed cells count 0. The score is mostly one check,
whether the song is in the named key (Slot G). None of these results confirms a claim (Section 6). The later 400 USD study, on typed musical tools against a plan-only workflow, is a draft and has not started (Section
10.3).

---

## 1. Introduction

Large language models (LLMs) can write music in text notations, call tools and coordinate as several agents, and
recent systems combine these abilities for symbolic composition (Section 2). They differ in what the model writes:
every note in ABC notation, attributes for a trained generator, a program in a live-coding language, edits to a
score, or a song plan that other engines expand into notes. These choices bear on validity, control,
reproducibility and edit safety, but in the sixteen systems we compared (Section 2) none reports a replay test of the LLM's output path, and most report some objective or task check apart from listening, but with different measures (Table 1).

MidiGenesis takes one position in that space. The model writes a plan in a schema- and range-validated language (MGL), seeded non-neural
engines write the notes, and one revisioned workspace is designed to guard the changes made in it, whether they come from a person, a script
or a model. Reasons from the literature motivate the design: explicit intermediate attributes give a generator
checkable targets (Lu et al. 2023; von Rütte et al. 2023), grammar or parse checks expose malformed (unparseable, unresolved or out-of-range) model output, though not semantic errors
(Yuan et al. 2024; Scholak et al. 2021), and commit-time revision checks detect edits invalidated by intervening
commits, at the granularity checked (Kung and Robinson 1981; Berenson et al. 1995). These reasons motivate the
design; they are not evidence that it works.

**What this report answers, and what it does not.** The two questions are stated apart.

- **Answered here (descriptive).** What the deterministic substrate does with plans it is given, on one machine and
  build, and which of its mechanisms worked, failed or could not be measured as built (Sections 5 and 7). Its most
  useful results are failures, listed with counts.
- **Open (deferred).** The registered primary question (`candidate-studies.md`, merged research questions; original `docs/lab/paper/researchquestions.md` at 9b6750ccc) is comparative: "Under matched tasks
  and resource constraints, what measurable controllability, structural adherence, validity and reproducibility
  advantages or disadvantages arise from combining general-purpose LLM agents, MGL and deterministic symbolic
  engines?" This report does not answer it. No arm compares plans with direct note writing, or models with each other,
  at a matched budget. The question stays open, with its wording unchanged. The later 400 USD study, which comes next, does not test it
  either. Its latest draft asks whether typed musical tools help against a plan-only workflow; it is not registered
  and has not started (Section 10.3).
- **Registered contrast reported in RC1 (exploratory).** The one contrast of roles against one-shot plans registered as a
  matched-budget contrast (paid supplement arm C against arm D) is part of RC1; it is reported in Section 6, Slot G. It does not
  turn the open question into an answered one. This exploratory comparison did not show higher adherence for arm C (shift 0.000, 95% interval 0.000 to 0.500, Holm-adjusted
  p = 0.117, 30 briefs), which does not show that the arms are equal. Arm C always ran after arms A, B and D, only its planning step is
  compared, its instructions were not those of the other arms, only 10 of the 30 briefs differed, and failed cells count 0 (Section 6, Slot G).
  Median cost per brief was 0.579 USD for arm C and 0.682 USD for arm D, but for the plan alone arm D probably spent several times more (Slot G). This does not answer
  the open question.

Literature motivates each design choice, often by analogy from other fields; it is not evidence about this system.
Half of the 392 counted literature links (196) are indirect: 118 by analogy, 78 as background (internal audit REV-09, `research-review-audit/rev09-evidence-separation.md` at 026197f34;
limitation 15). Paths in this report are relative to docs/lab unless they start with docs/, src/, scripts/ or tools/.

**Words used from here on.** A *slot* is a place in this report that was fixed before the results were known: A in the abstract, B in 4.2, C to H in
6.2, I in 7.2, J in 8.2 (item 20), K and L in 6.4. *C01 to C20* are the project's twenty claims, and C13-R1 is reason 1 of claim C13. *MG-, RP- and
REV-* numbers are work items. An *item* is an entry of `deviations.md`. *RC1* is release candidate 1. *Rulings §N* is a section of the research
rulings file. The front matter of the technical report has the full list.

**Status of results.** This is an internal exploratory report, not for submission. Results from runs are
exploratory and descriptive. Registered entries keep their registered names ("primary", "family") as facts about
the registration; their results are reported as exploratory associations only. The offline RC1
results are in Section 6.2 and the paid comparisons in Slot G there. "Registered exploratory" means that the RC1 entries were fixed before the runs and are
analysed as registered, while RC1 as a whole is exploratory by the owner's decision of 2026-12-09: a dry run of the
machinery and the MIDI production system, run to develop a strategy for later research worth peer review. Studies
started after the freeze (T1, T1b, T2, RR, protocol O with its O-min pilot, and plan16k) and the production and cost
lanes P1, P2, P3 and P5 are separate prospective
exploratory studies. Each has its own protocol or deviation entry, its own table (Section 6.4) and its own labels; none
is pooled with RC1. Section 9 lists the claims this report does not make.

**Evidence labels.** Each finding in this report falls under one of seven evidence labels. The label says what kind
of evidence stands behind the finding and which verbs the text may use for it. The last column gives one example
from this report.

| Label | Meaning | Verbs used | Never used | Example in this report |
|---|---|---|---|---|
| **Observed** | A run record or log shows it happened, with a count and a denominator | ran, produced, refused, matched, failed | "shows that the design works" | All 183 accepted X8 plans realised byte-identically on rerun (Section 5.8) |
| **Product test** | A repository test, gate or by-construction check passes; the property holds by the code's design | passes, enforces, rejects by construction | "evidence of benefit" | The decompiler drops same-pitch overlapping notes with a counted warning (Section 3.2) |
| **Exploratory association** | A comparison, correlation or contrast in exploratory data, with an estimate and an interval | was associated with, differed by, was higher in this sample | confirms, proves, causes, improves; "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory" | Post hoc, the offline parser produced the requested genre preset in 6 of 24 prose briefs and 24 of 24 structured briefs (Section 5.2) |
| **Literature** | Another work's finding, with its locator and whether it bears directly or by analogy | reports, found, in [setting] | "supports MidiGenesis", "shows our design works" | Constraint solvers satisfy textbook harmony rules in every solution, yet rule compliance is only syntactic (Pachet and Roy 2001; technical report Section 1.6) |
| **Post-hoc explanation** | A reason offered after the result was seen | may explain, is consistent with | "because" stated as fact | The parser's genre vocabulary may explain the X2 genre fallback (Section 5.2; Table 10) |
| **Untested hypothesis** | A claim that no run has tested | we expect, is untested, would be tested by | any result verb | That tools help a model diagnose or repair a score is untested (Section 7.2) |
| **Not run / not estimable** | A registered entry, arm or part did not run (reason code from the run list or result file), or ran but the data its primary needs do not exist (reason from the result file); in a Holm family it keeps p = 1 (`paper/v2/decision-rules.md` rules O-5 and O-6) | was not run (reason code), was not estimable (reason), keeps p = 1 in Holm | "null", "no effect", "not distinguished" | Eight arms of the analysis plan could not run (Section 10.1) |

This report covers a system, an offline audit and the RC1 exploratory runs (offline results and paid comparisons). It describes the system at one pinned build and tests, without people
or provider spending, the engines, plan compiler and decompiler, workspace and metrics (X1-X7), and the recorded output
of real models passed through them (X8). No X1-X8 experiment calls a language model (the RC1 paid lines and the later exploratory studies do; Section 6): X8 replays plans that Claude and a local
Qwen model wrote earlier, so it tests what the substrate does with model output, not the models.

**Thesis.** On one machine and the pinned build, MidiGenesis's deterministic substrate makes the realisation of recorded
LLM-written plans reproducible in the narrow sense of repeatable (same machine, same build, same inputs; repeatability
in ACM's terms, not reproduction by others). All 183 plans that an earlier build had accepted from Claude and Qwen (of
229 recorded cells, after up to two validator-guided repair turns) remained valid and realised byte-identically on rerun
and identically to the output recorded on the earlier build. They also survived decompilation (serialisation of the
notes into an engine-free plan, not recovery of the model's plan) and recompilation except for 8 same-pitch overlapping
notes. Of the planned reproduction of the RC1 runs, the Linux step is complete and reviewed; the Windows and macOS steps have not started (reproducibility statement).
Separately, as a description of what the models wrote rather than of the substrate, the
176 plans scored declared the stated key and the hinted tempo in their metadata, and the 10 whose prompt stated a
metre declared it; the compiler does not check these against the brief. Musical quality, and any advantage of plans
over other designs, lie outside what we test.

**Main negative result.** It stands beside the thesis and rests on the same build (Section 7.1). "Validated" is not
"realised": 79 of 183 replayed plans held constructs that the compiler validates but does not generate (Section 5.8); our own examples showed the model both kinds.
The engines emit same-pitch overlapping notes, so only 2 of 24 generated projects roundtripped exactly (Section 5.5).
The rule parser fell back to its default genre for 18 of 23 non-default names without notice (Section 5.2).
RC1 added four exploratory results against their registered criterion (Section 6.2). On files re-read from MIDI, the
weight-profile composite ranked trivial chord and arpeggio patterns above all 24 test songs (E59; scored later on the 7 metrics that every item has, the patterns still win more often than they lose, but not always). 39 metrics
changed under a control that should leave them unchanged (E64); a later check traced this to what the first MIDI file loses, mostly the track roles, not to the way they are computed. Of 898 declared metric relations, 8 were violated and
73 were not checked (E41). Six of the 8 concern velocity scaling, which the program adds to the registered list. The planned part on 24 songs was not run, so only generated cases were used. The parser rejected 4 generated sentences that the machine-readable grammar allows but the language description forbids (E49); an exploratory rerun on a build of 22 December 2026 again found 4, in 84,368 cases. The paid tool
arm gave no accepted plan in 119 counted cells (Slot C). Every one stopped at our registered bound of 2 tool turns, so this shows the bound, not the worth of tools.

The scope is narrow by choice: no listening study with participants and no user study (the owner's own blind session was not held, Section 6.4), no claim about musical quality, and no test of whether
plans beat direct note writing, whether roles help, whether tools improve the songs, or how models compare (Sections 9 and 10). Later studies tested one narrow question about tools: how many plans the validator accepts (Section 6.4).

### Contributions

1. **A system description with status labels** (Section 3). Each component is marked as implemented, tested in the
   repository, tested here, observed in exploratory logs, or planned. A claims-versus-code audit (Section 5.12) found
   23 items (20 distinct issues) that needed correction or scoping (17 found by re-reading design-based statements against the code,
   6 from review rounds and code checks); the description follows the code.
2. **A replay of 183 recorded LLM-written plans** (X8, Section 5.8), under a plan committed before the run:
   whether accepted plans stay valid, determinism, identity with the earlier build's output, roundtrip loss, whether plans declare
   the stated attributes, the constructs the models wrote, and where the product's rule parser misses stated keys.
3. **Seven offline experiments under an analysis plan committed before the runs** (X1-X7), with their design limits:
   X1 and X4 checked generic properties, and X2, X3 and X7 were near a ceiling or a null by design. Their informative
   findings are post hoc (Section 5.9), and two earlier negative results are reported beside them (Section 5.10). X6, these two and the RC1 entries E41, E59 and E64 (Section 6.2) form the audit of the metrics.
4. **A closest-work comparison** with sixteen systems (Section 2). An LLM song plan expanded by non-neural engines (Poćwiardowski et al. 2025), LLM-written code in a live-coding music language rendered deterministically (Ding 2026; Kim et al. 2026, related work only, with no reviewed evidence record) and stale-source refusal for LLM-proposed score edits (Gao 2026) all exist. The remaining difference among the works read and the sixteen systems compared
   is narrow: an LLM as the author of a plan in a schema- and range-validated language whose notes come from seeded engines, with replay.
   Persistent locks are checked for every actor, with repository tests for an agent and for MCP. No experiment here shows that they hold against an agent: X4 tested one command-line principal.

Byte-identical replay of a seeded procedural generator is a generic property of such generators. We report it because
everything after a model's output depends on it, not as a differentiator.

---

## 2. Related work

We compared MidiGenesis with sixteen systems, five of them added after an adversarial review; fifteen were read in
full text. SeraEdit (Gao 2026) was read from
the author's R1 manuscript and code, not the version of record, so the numbers we give from it (technical report Section 1.3) are the R1 manuscript's. No
matched comparison with any of these systems was run. Technical report Section 1 gives the full comparison, per-system notes and the
full comparison table (technical report Table T1). Production practice is a different setting: producers who use AI tools mostly keep a structure built in a
digital audio workstation (DAW) and value tools that save time (Deruty et al. 2022; McClellan and Morreale 2025). MidiGenesis runs outside any DAW;
its MIDI and MusicXML exports are the only bridge, and none was opened in a DAW for this study (Section 3.8).

**Named prior art.** Each part of the MidiGenesis design has a close precedent among the sixteen systems compared
(Table 1; technical report Section 1). In M6(GPT)3, an LLM writes a JSON song template that a genetic algorithm,
Markov chains and rules expand into a multitrack MIDI song. Its engines are randomised, and no seed or replay test is
reported (Poćwiardowski et al. 2025). It is the same architecture class as MGL compiled by engines (technical report
Section 1.1). In SeraEdit, an LLM writes JSON patches that deterministic operations apply to a MusicXML score. Each
patch is bound to a fingerprint of its source and refused on a mismatch (Gao 2026, read from the R1 manuscript;
technical report Section 1.3). In ComposerX, role agents write every note in ABC notation (Deng et al. 2024). In
MuseCoco, a BERT model, not an LLM, predicts musical attributes, and a trained transformer writes the notes (Lu et al.
2023). In StruSpec, an LLM writes programs in a bounded, deterministic subset of the Strudel live-coding language,
checked against verifier contracts. Of 4,000 generations, 81.03% compiled and 15.98% met every hard constraint, so
admission is not correctness (Ding 2026; technical report Section 1.1). Against these works the remaining difference
is narrow. A general-purpose LLM writes a plan in a schema- and range-validated language, seeded engines write the
notes, and the realisation is replayed (Section 1, contribution 4). We did not find that combination among the sixteen
systems compared. That does not mean it was not done elsewhere. No matched comparison with any of these systems was
run (technical report Section 1).

**Table 1.** Closest-work comparison, condensed and cut along the review's axes: what the LLM writes, who writes the
notes, seeding and replay, validation and repair, persistent edit state, evaluation and code availability (full table
with roles, tools, edit transactions, evaluation and local models: technical report Table T1). The edit-state and
evaluation cells were re-checked against the papers in REV-07 (at 2cb5b5766; except three details: ByteComposer's 15 professionals,
DAWZY's 21 participants and StruSpec's "checker validated"). The code column and parts of the validation column come
from the novelty matrix (GitHub API and paper reads, 2026-12-03) and were not re-checked.

| System | Level of the LLM output | Who writes the notes | Seeded; replay tested | Validation and repair | Persistent edit state | Evaluation | Code |
|---|---|---|---|---|---|---|---|
| MidiGenesis | Plan in a schema- and range-validated language (MGL) | Non-neural seeded engines | Seeded; replay tested on 20 plans written by an LLM coding agent (X1) and on 183 recorded plans from the product's benchmark harness (X8) | Syntax, names and ranges; one repair turn with codes and locations, then refusal | Revisioned workspace; stale-revision and lock refusal at commit (X4: one command-line principal) | Own metrics and checks only; no listening | Project repository, public on GitHub, without a release, MIT licence; release tag on hold |
| ComposerX, CoComposer, ChatMusician | Notation (ABC) | The LLM | n/a | No validator described; CoComposer's revision agent fixes ABC timing and format | None | Objective and listening (ComposerX, ChatMusician); an audio-aesthetics predictor, no listening (CoComposer) | Released |
| Libretto | Notation (note grammar) | The LLM (direct encoding) | n/a | Generate-measure-revise loop with calibrated gates; keeps the best candidate | None | 29 structural axes and gates; no listening | Released |
| ByteComposer | Attributes + notation | The LLM, or a trained sampler | Sampling; no replay test | Evaluation tools (music21, an ABC parser) and a voter module | A state memory tree; no transactions | Objective error rates; ratings by 15 professionals | No code link found |
| MuseCoco | Attributes (BERT, not an LLM) | Trained transformer | Sampling; no replay test | None | None | Attribute accuracy; user study | Released |
| Text2Score | Plan (bar-wise) | Trained decoder | Sampling; no replay test | None; the plan can be inspected and overridden before generation | None | Objective measures; 24 expert musicians; a matched baseline (ComposerX re-run) | Released |
| M6(GPT)3 | Plan (JSON song template) | Non-neural engines | Randomised, no seed; no replay test | None; the plan is changed by re-prompting | None | Listening test (23 participants, each system's 5 best examples); MusPy statistics | Released |
| StruSpec, Decomposer, Okuda and Jo | Pattern code (Strudel, TidalCycles) | Deterministic interpretation | n/a | Typed contracts and counterexample-guided repair (StruSpec); none at run time (others) | A preservation set during repair (StruSpec); none (others) | Contracts over 4,000 generations, checker validated (StruSpec); onset F1 and an LLM-judged readability rubric (Decomposer); qualitative (Okuda and Jo) | No code URL found (StruSpec, Okuda and Jo); corpus released (Decomposer) |
| IteraSong | Tool calls (MCP edit primitives) | Primitives plus a rule-based generator | Not described | Target and argument checks before each mutation | Transactional revisions and rollback; no locks or stale check | Functional task success; no perceptual evaluation | No code link found |
| WeaveMuse, MusicAgent | Tool calls | Trained neural tools | Not reported | Constraint schemas and structured decoding (WeaveMuse); none described (MusicAgent) | None | None reported | Released |
| DAWZY | Scripts and tool calls | Scripts, tools, a trained beat model | Not reported | State refreshed before each mutation | Atomic scripts and undo; no locks | Task success; mean opinion score (MOS) from 21 participants | Anonymous code link |
| SeraEdit (R1 manuscript) | Edits (JSON patches) | The LLM, applied deterministically | Rule path repeats; no repeat test of the LLM path | Patch validation; a stale source refused by fingerprint; protected scopes rolled back | Per-patch scopes, rollback and undo by revision; no persistent locks found | Constructed errors (180 invalid patches, R1 manuscript); false refusals measured | Released |

---

## 3. System

This section describes the code at the pinned commit (`f30c9b8d`), except where a sentence names another build, with five status words: **implemented** (code
exists and was read), **tested-repo** (a named repository test exists; the suite was not re-run for this paper),
**tested-X*n*** (measured in experiment X*n*), **observed** (seen in exploratory provider logs) and **planned** (not
in the product). Later changes on the main branch are listed in technical report Section 4 (effect on our results: none). Metric,
operator, template and MCP tool counts come from an unpinned inventory binary, because the pinned build cannot list
them; technical report Section 2 gives that provenance, the repository gate and code locations.

### 3.1 Architecture

The core library (plan language, engines, analysis, evolution, export) is free of Qt and networking by design;
provider transport and the two MCP (Model Context Protocol) servers live outside it. The workspace command line, the workspace MCP server (`midigenesis_ws_mcp`), and the studio when a workspace is open, act on one durable song workspace, the single
authority for the score; the `midigenesis` command line works on project files, and the other MCP server (`midigenesis_mcp`) on read-only copies in memory. In the AI song flow, a brief becomes plan-prompt text; the selected
provider writes an MGL plan; the plan is validated, with one repair turn and then refusal (no silent offline
fallback); seeded engines compile it; role tasks may stage proposals; and accepted changes are committed as new
revisions.

**Builds.** Checks dated 2026-12-22 used later development builds. Those are not gated and not frozen, their results are exploratory, and they are never pooled with X1-X8 or RC1. This section describes the pinned build `f30c9b8d`, on which X1-X8 ran. The RC1 runs (Section 6) used a
later build, `3190b5597`. Before that build the product had already changed several behaviours reported here: the
fallback to a default genre is announced, truncated integer parameters give a warning, section TENSION and CADENCE
shape the notes, one soft tempo-range rule is shared, notes inside a locked section are guarded, tool results are
redacted, the call record has a field for call latency (which the studio does not yet save), a model version can be pinned, and the upload body is sent only once. An album
layer was added. Technical report Table T2 lists the changes. The counts of X1-X8 hold for the pinned build only and
were not repeated on the later one.

**Figure 1.** System and evidence flow at the pinned build. Left: the product's stages. Right: the experiments that
touch each stage.

```text
 PRODUCT STAGE                                             EVIDENCE IN THIS REPORT
 ------------------------------------------------------    -------------------------------------------
 Brief (prose, optional structured fields)                 X2: offline rule parser on 24 briefs
   |                                                           (Section 5.2)
   v
 Plan-prompt text
   |
   v
 Provider writes an MGL plan                               No X1-X8 run calls a model (Section 1). 
 (Claude API or local Qwen on loopback;                    X8 replays 183 plans recorded earlier
  offline default, consent, spend caps)                        (Section 5.8)
   |
   v
 Validator: syntax, names, parameter ranges  <---------+   X8: recorded plans re-validated
   |                    |                              |
   | accepted           | rejected                     |
   |                    v                              |
   |           One repair turn (codes and locations) --+
   |                    |
   |                    | still rejected
   |                    v
   |           Refused (no silent offline fallback)
   v
 Seeded engines compile plan + seed                        X1: repeat runs; X3: two parameters;
   |                                                       X8: replay identity (Sections 5.1, 5.3, 5.8)
   v
 Song workspace: revisions, branches  <------------+
   |    commit checks: base revision, locks,       |      X4: stale, locked and invalid edits from
   |    validity                                   |          one command-line principal (Section 5.4)
   |                                               |
   |    Role tasks stage proposals ----------------+      Roles and tools: exploratory logs only
   |    (read, analyse, propose tools only)                   (Sections 3.5, 5.11)
   |
   +--> Decompile to MGL, then compile again ............  X5, X8: roundtrip (Sections 5.5, 5.8)
   |
   +--> Export: MIDI, MusicXML, bundle (`reproduce`)       No DAW check in this study (Section 3.8)
   |
   +--> Metrics and Pareto ranking (diagnostics)           X6: metric behaviour; X7: ranking
                                                               (Sections 5.6, 5.7)

 RC1 exploratory runs on the candidate build: Section 6.
```

*Caption.* A brief becomes plan-prompt text, and the selected provider writes an MGL plan (Sections 3.1, 3.4). The
validator checks syntax, name resolution and parameter ranges; a rejected plan gets one repair turn and is then refused,
with no silent offline fallback (Sections 3.1, 3.2). Seeded engines compile an accepted plan (Section 3.3). When a song
workspace is open, it is the single authority for the score: role tasks stage proposals, and a commit is refused on a stale base
revision or a locked item (Sections 3.5, 3.6). The decompile branch is the roundtrip back to MGL, which
serialises the notes, not the model's plan (Sections 1, 5.5). The right column names the experiment that tested each
stage; no X1-X8 experiment calls a language model, and X8 replays plans recorded on an earlier build (Sections 1, 5.8).
Metrics are diagnostics, not measures of musical value (Section 3.7).

### 3.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5, tested-X8)

MGL describes sections, arrangement, harmony and metre timelines, named themes and motifs, engine choices with
parameters, patches and explicit notes. The pinned build lists 126 constructs: 101 change the compiled notes, 9 are
validated only and 16 are recorded only. The first figure is generous by at least one, because `section.tension` is
measured by a metric but read by no engine. Energy ramp ends, the DEVELOPMENT and VARIATION intents and voicing are kept in the
plan but change no notes (explicit theme transforms do, on engine-less theme tracks), and cadence goals are only validated; X8 counts how often model-written plans use such constructs.
The written grammar contract of the pinned build named 32 of the 53 lexer keywords. A validator checks syntax, name resolution and parameter ranges, not musical meaning, but parameters are reals with ranges rather than types (an integer such as PARAM density is truncated), and an
engine precondition can still fail at compile after validation (one X8 cell, prompt P019; since 2026-12-03 later builds by default let a simple engine of the same role write such a part and give a warning, which several tools do not pass on); "validated" means this and no more. The
compiler takes a seed; each track-section cell has its own random substream keyed by the two names, so edits to other
cells should not change its stream (not tested on this build; on a later build, a9fe87a1e0, not gated, an exploratory check changed the TENSION of one section in 23 songs, and the notes of all 189 seed-dependent cells in the other sections stayed the same; `research-review-audit/named-follow-ups.md`), while renaming a track or section changes its notes. A decompiler turns
a project back into MGL, dropping same-pitch overlapping notes with a
counted warning (2,521 events in X5, Section 5.5). The repository registers 78 MGL-named tests (not re-run here).
A diagnostic census in the RC1 source (3190b5597) seeded 3,575 hand-written faults, 25 for each of 143 diagnostic codes, and 30
invalid cases from the grammar-based generator (MG-726). It saw no code outside the register; 76 further registered codes have no seed
(`docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md` at 3190b5597). The seeds were written from the register itself, so this is a
product test and says nothing about how often model-written plans fail.
Section 5.8 divides the 46 failed X8 cells by cause (Table 7). The layer exists to give the generator checkable targets and
to expose malformed model output to a validator (Lu et al. 2023; Yuan et al. 2024); but see Tam et al. (2024), where
strict output formats lowered LLM accuracy on reasoning tasks, most of all in smaller and older models. In later work, the effect was small for GPT-4o in most settings (Yuan et al. 2025), or turned into a gain when the reasoning field came before the answer (Kanishka and Mandora 2026). Whether LLM-written MGL is better than LLM-written
notes is not tested (technical report Section 3.1).

### 3.3 Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators: 292 strategies and 52 genre profiles in the pinned catalog. Strategies expose
numeric parameters with declared ranges. An exploratory lab sweep (`docs/lab/params/REPORT.md`, 2026-12-02, at 78cd3859a; technical report Section 2.3) found
that 5 of 7 lead engines largely ignore the
chord under each note and that fractional values for integer parameters are truncated without warning, which shaped
X3. At the pin, genre tempo ranges were handled inconsistently across generation, the genre specialist and the AI layer
(one shared soft rule since 4f7b94c6, before the RC1 build). Rules
make written constraints hold by design, whenever the engine returns a result, when they are encoded as hard constraints, at the cost of encoding
them by hand (Fernández and Vico 2013; Herremans et al. 2017; technical report Section 3.2); rules encoded as soft objectives are only
minimised (Herremans and Sörensen 2013).

### 3.4 Provider layer (implemented, tested-repo, observed)

A provider-neutral factory serves Claude through its official API and a local Qwen model through LM Studio on the
loopback interface; model versions are recorded, not pinned, and recorded names can be aliases (pinned snapshots
exist but the connect step did not use them at the pin; RC1 pinned its model by id, deviation item 35; Abraham and Bucknall 2026 score how providers disclose post-deployment updates).
The layer is designed for an offline default, recorded consent, a host allowlist, minimised payloads, redacted logs,
caps on reserved spend (the money bound is an estimate and an overrun is recorded after the call), no automatic resend
of an uncertain request by the application and no silent
switch between remote providers. There is one exception, at the pin and in the RC1 build: Generate > Compose asks a local model a second time after any failed call (fixed later by MG-2570). At the pin the HTTP library below the application could also resend on HTTP/1.1, untested; the RC1 build sends the body only once. These parts are tested in the repository, with
gaps at the pin: the studio put no money cap on a song request and saved no spend or audit row, tool results were not redacted, AI Regenerate, Vary and Revise sent real track names although name sharing was off (also in the RC1 build), nothing checks that the local server binds to loopback, and the
product audit recorded no latency (the validation tool's developer wire log did). There is no traffic capture, so we claim no privacy guarantee. The layer is design
rationale, not an evaluated result (technical report Sections 3.3 and 2.4).

### 3.5 Roles and tools (implemented, tested-repo, observed)

There are 20 role profiles; the coordinator runs 9 of them. Each role gets at most 16 tools (some from the musical tool registry that the stdio MCP server also serves, some song tools that exist only inside the program) that only read,
analyse or propose (a provider request carries at most 20 strict tools), and tool changes are staged as proposals. No role gets shell, network, file or code tools. At the pinned build a role answer cut off at the output token limit is refused (`src/orchestration/role.cpp:400` at f30c9b8d), and the role keeps only its offline result (for example `src/orchestration/theorist.cpp:444-462` at f30c9b8d; a refused comment is dropped, `src/orchestration/specialist_util.cpp:162-164`; Section 8.2, item 19); this role path is separate from plan validation, which refuses an invalid plan with no offline fallback (Section 3.1).

### 3.6 Song workspace (implemented, tested-repo, tested-X4)

The workspace holds the score with persistent revisions and branches; commits are atomic and validated. A commit
naming an older base revision is refused (`ws.service.stale`); the check compares the whole branch head, so the
guarantee is designed for turn-taking or branch-based work: agents work on draft branches, and promotion to a moved
branch uses a three-way merge when one candidate is accepted (at the pin, promoting a whole session draft replaced the main version instead; it merges since MG-834, also in RC1). In an exploratory check on a later build (a9fe87a1e0, not gated) we tried built pairs of edits on 24 songs (RP-543). All 354 late edits that shared no note with the first were refused, as designed. The merge brought both edits in for most of these pairs, sometimes only after a question. It refused every pair on the same note. It could not bring in a new track lock. It left out a lock of bars and said so. It accepted 22 of 24 planted semitone clashes without naming them. In a second study on 28 songs, a merge of the whole song also dropped a changed chord, section energy or setting without naming it, on every song (RP-399). The pairs were built, so this gives no rate for real use, and no AI agent took part. At the pin, a commit that changes a locked item is refused as well (`ws.service.locked`; X4 tried locked tracks only, 80 of 80 refused, Section 5.4). The other lock types were not tried in X4. Lock checks at commit cover locked tracks, notes, chords, section records and bar-range regions.
Locks bind roles, not authenticated callers: only the person may change a lock, and the command line and the GUI
always act as the person, so a script or an agent with shell access can unlock and then edit (partly fixed later on main; Section 8.2, item 11). An edit supplies a whole replacement score; no workspace command names a track or note by reference.
Section locks guarded only section metadata, so a whole-score edit to a locked section's notes passed; X4 did not
test section locks. A request journal, checkpoints, startup recovery and portable archives (archive transfer tested on one machine only; technical report Section 3.4) are covered by at
least 18 registered repository tests (13 recovery, archive and crash tests and 5 journal and checkpoint tests), not by experiments on the pinned build. On the RC1 build, E08 stopped processes during commits and merges and lost no accepted revision (Section 6.2); autosave, promotion and a power cut were not tested. The mechanisms are standard in transaction work, where commit-time
validation detects invalidated proposals only at the granularity checked (Kung and Robinson 1981; Berenson et al.
1995; technical report Section 3.4); but see Pillai et al. (2014), who found crash vulnerabilities in the update protocols of widely
used applications, so atomic commit holds only where the storage stack behaves as assumed.

### 3.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

The metric registry lists 110 metrics (unpinned inventory), of which the command-line `analyze` reports 39. A ranking
module sorts candidates into non-dominated fronts, orders each front by a weighted preference score and breaks ties by
crowding distance, so crowding does not keep diversity in the order itself. Components treat unknown objective values
by four different rules, and the command-line `campaign` evolves on the composite score alone. The composite is a
fixed weighted sum with a weight profile chosen by the genre preset; the profiles were written by hand, encode the
developers' preferences and are not fitted to listeners. For its melody metrics the analyzer reads only the first lead track (the highest pitched track if there is no lead), and
on the pinned build, the metric `longform.theme_recurrence` is unknown (not measured) for MGL songs (`melody.motif_recurrence` in Section 5.6 is another metric), because their themes are not tagged as motifs; later builds tag them and measure it. Metrics capture selected constructs only (Yang and Lerch 2020; Lerch et al.
2025), so we treat every metric as a diagnostic, not a quality measure. Read against a genre or corpus band, a metric estimates how typical a piece is of that band, not its novelty, surprise or value. Two pieces of different genres can differ in a score through genre alone: when the program wrote 24 requests under eight genre presets each, the preset explained 84% of the variance of the composite (one seed, exploratory; `research-review-audit/scores-and-genre.md`). The pitch measures assume twelve-tone equal
temperament, major or minor functional tonality, chord labels and a regular metre. Except the audio descriptors of
the built-in preview render, metrics read notated values (ticks, MIDI note numbers, velocities), not sound. No metric
is declared invariant to a change of instrument, and metrics that take the melody from the lead track read track
roles, which an imported MIDI file infers from its program numbers.
In an exploratory check on a later build (a9fe87a1e0, not gated), 36 pairs of offline engines were compared on 12 metrics. One seed gave the
wrong order or a tie in 17 of 149 cases in which the order over 20 other seeds was clear, and in 43 of 214 cases when the
unclear ones are counted (`research-review-audit/rp601-rp606-rp214-seed-spread.md`; cases of one song are related). An order
between engines that rests on one seed is therefore weak evidence.
In another exploratory check, the parts of our own songs were paired again with parts of other songs. Of 28 comparisons of a
metric with a pair of parts, only seven told the real pairs from the re-paired ones, six of them because one part is measured
against the chord map; no rhythm or register measure did (14 to 26 songs each, so small effects would be missed;
`research-review-audit/rp604-rp505-parts-against-repaired.md`). Those measures therefore do not show that parts answer each other.

### 3.8 Reproduction and export (implemented, tested-repo, tested-X1)

An export bundle can be replayed with `reproduce`. MusicXML export drops percussion with a notice, and without one
writes only the first tempo and one key, drops duplicate pitches and gives every chord note the longest member's
duration; MIDI export rewrites same-pitch overlaps without a count. MIDI export also drops plan fields: the chord map, motif records and note motif tags, planned section energy and tension, and planned-tension metadata. A standard MIDI file has no event type for them, and our writer does not store them in text events or a side file. After re-import they are empty or at defaults (energy and tension 0.5). Track roles are guessed from the General MIDI (GM) program and channel. No export was opened in a DAW or notation editor for this study. Separately, an automated import of 41 MIDI files into REAPER 7.86 on 2026-12-01 agreed with an independent reader (MG-104); it is an import check only: no person listened, and no use inside a DAW was tested.
In the frozen build, exported MIDI carries no provenance, AI-involvement or licence marking and MusicXML names only the software,
although both formats have standard places for such marks (MIDI copyright and text meta-events; MusicXML identification
fields); whether a mark would survive import into a DAW is untested;
provenance stays in the bundle's separate files. We claim neither deterministic nor lossless roundtrip through these formats.

### 3.9 Not implemented

The pinned build has no album, setlist or collection layer, and no command-line entry point to the reference-overlap
screening that exists in the core.

Table 2 follows one proposed change from brief to committed revision. Each row names the check, what happens on
failure, the status word of this section and the limits stated above. Status words are those defined at the start of
Section 3.

**Table 2.** Acceptance flow of a proposed edit at the pinned build (`f30c9b8d`).

| Step | What enters and what is checked | On failure | Status | Limits | Sources |
|---|---|---|---|---|---|
| 1. Brief | A brief in prose, optionally with structured fields, is turned into plan-prompt text. Offline, a rule parser maps the brief's fields and genre name to a preset. | An unrecognised genre name fell back to the default preset without notice (18 of 23 non-default names in X2). | implemented, tested-X2 (offline parser only) | At the pin, an accepted plan's TEMPO and METER replaced the brief's without comparison; nothing checks the plan's stated key, tempo or metre against the brief. | Sections 1, 3.1, 5.2; technical report Sections 2.1, 4 |
| 2. Plan | The selected provider writes an MGL plan: Claude through its official API, or a local Qwen model on the loopback interface. Before a request: offline default, recorded consent, host allowlist, caps on requests and tokens (for Claude by default; at the pin no money cap in the studio). | In the AI song flow, no automatic resend by the application of a request whose outcome is uncertain; no silent switch between remote providers. | implemented, tested-repo, observed | Model versions are recorded, not pinned. Tool results were not redacted. No traffic capture, so no privacy guarantee. | Sections 3.1, 3.4; technical report Section 2.4 |
| 3. Validators | Syntax, name resolution and parameter ranges. Parameters are reals with ranges, not types. An accepted plan is then compiled by seeded engines. | One repair turn that sends diagnostic codes and locations, then refusal, with no silent offline fallback. An engine precondition can still fail at compile (one X8 cell, prompt P019). | implemented, tested-repo, tested-X1, tested-X8 | An integer parameter such as PARAM density is truncated. "Validated" is not "realised": 79 of 183 replayed plans held constructs that the compiler validates but does not generate. | Sections 3.1, 3.2, 3.3, 5.8 |
| 4. Locks | A role task's change is staged as a proposal; role tools only read, analyse or propose. At commit, locks are checked on tracks, notes, chords, section records and bar-range regions. | Refused with `ws.service.locked` (exit code 7 on the workspace command line). | implemented, tested-repo, tested-X4 (locked tracks, one command-line principal) | Locks bind roles, not authenticated callers; the command line and the GUI act as the person. Section locks guarded only section metadata. X4 had no AI actor. | Sections 3.5, 3.6, 5.4; technical report Section 2.6 |
| 5. Approval | Only the person may change a lock. Agents work on draft branches; accepting a candidate on a branch that has moved uses a three-way merge; for a whole session draft this holds only since MG-834 (Section 3.6). | A proposal that is not accepted does not reach the main branch (it may stay as a version on a draft branch); a refused proposal is never applied to the committed store. | implemented, tested-repo | No experiment here measured approval or promotion. At the pin only repository tests cover the three-way merge; a later build was tried on built pairs of edits (Section 3.6). Every late edit is refused by design, also one that touches nothing in common (E60: 40 of 40; RP-543: 354 of 354). How often that happens in real use is not measured; RC1 entry E06 measured one narrow case (Section 6.2). | Sections 3.5, 3.6, 5.4; technical report Section 3.4 |
| 6. Commit | The edit supplies a whole replacement score and names a base revision. The commit is atomic and validated, and the base is compared with the whole branch head. An accepted commit becomes a new revision. | Refused with `ws.service.stale` for an older base revision (exit code 7); invalid content is refused by range or id checks. | implemented, tested-repo, tested-X4 | No workspace command names a track or note by reference. In X4, each stale edit also reverted every intervening commit, so any check would refuse it. Atomic commit holds only where the storage stack behaves as assumed. | Sections 3.6, 5.4; technical report Sections 2.6, 3.4 |

Export and metrics act on committed revisions and are not part of the acceptance flow (Sections 3.7, 3.8).

**Table 3.** Status summary (pinned build).

| Component | Status |
|---|---|
| MGL validate and seeded compile | implemented, tested-repo, tested-X1, tested-X8 |
| Decompile and roundtrip | implemented, tested-repo, tested-X5, tested-X8 |
| Engines (292 strategies) and parameters | implemented, tested-X1, tested-X3 |
| LLM-written MGL plans | observed (exploratory provider runs, technical report Section 6.11, Table T10); tested-X8 (183 recorded plans replayed) |
| Direct-notes path (8-bar windows) | implemented, observed |
| 20 role profiles (9 run) | implemented, tested-repo |
| Curated propose-only role tools and MCP server | implemented, tested-repo, observed |
| Workspace revisions, locks, stale refusal | implemented, tested-repo, tested-X4 |
| Crash recovery, archives, checkpoints | implemented, tested-repo |
| Network policy, consent, offline default | implemented, tested-repo; no traffic capture |
| Budget reservation and caps | implemented, tested-repo, observed (in the validation tool; at the pin the studio saves no reservation) |
| 110 metrics and validity tooling | implemented, tested-repo, tested-X6 (39 reachable by CLI) |
| Pareto ranking | implemented, tested-repo, tested-X7 |
| Reference-overlap screening | implemented, tested-repo; no CLI entry point at the pin (later builds have `studio screen`) |
| Album layer | not in the pinned build (technical report Section 4) |

---

## 4. Method

### 4.1 Analysis plans committed before the runs

The X1-X7 analysis plan (`preregistration.json`) is internal and written by the same team; "preregistered" below
means only "fixed in that plan". It was committed at 8e671c2c (2026-12-03 04:36 UTC), 11 minutes before the first
logged run, and lodged with no registry. It fixes experiments, units, endpoints, tests, multiplicity policy, intervals
and missing-data rules, and it forbids changing any brief, seed, level or threshold after the first run. It does not
name the X4 fault types; the X4 harness that fixes them was committed after the X4 run. X8 has its own plan, committed
before its run (Section 5.8). Its scoring script was first committed about 3 minutes after the last command (deviations.md item 22). The only time stamps are git commit dates, which the project sets itself. Departures are recorded in an append-only deviations file (Section 4.5), and analyses
added after an adversarial review are labelled post hoc.

### 4.2 Build and environment

The source was pinned at `f30c9b8df05c47f5569f60d12fd0d29c05294b0a`; a diff of all source, test and build paths
against the pin was empty. We built the Release configuration (MSVC, Qt 6.11.1) on Windows 11 x64. The manifest
records the compiler only as "MSVC" (deviation 18); recovered post hoc from the build tree, it was MSVC 19.51.36260.0
(Visual Studio 2026). The executables were `midigenesis.exe` (sha256 `d5590d71...f67b7`) and `midigenesis_ws.exe`
(sha256 `69333a75...e83371`); every experiment used these binaries (X8 ran only the first). The manifest hashes the briefs, plan, scripts, fixtures and
outputs. No X1-X8 experiment called a language model, and none was designed to use the network (declared in the manifest; traffic was not captured).

The RC1 runs use a different build from `f30c9b8d`: the frozen release-candidate build. By the operator contract, a run
whose environment check against the freeze record fails before it starts is recorded as not run (environment mismatch). The
candidate is commit `3190b5597e03c27e7654af6060f7b9c455e4675c`. Its freeze environment record
(`docs/lab/engineering/rounds/round6/freeze-env.json`, committed at 3b30d4a9b) gives MSVC 19.51.36260.0 with MSBuild,
the dynamic C runtime, ucrtbase 10.0.26100.10248 and isolated Python 3.12.10; the bin-root manifest
(`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`, commit cddd8b152) lists the sha256 and size of
all 46 frozen release files. The 45 stored offline evidence bundles all name this C runtime; only E46's also names the Windows version (10.0 build 26300) and the processor (Intel Core i9-14900K).

**Run window and operator environment (Slot B).** RP-031 and the paid supplement sent their first request on
2026-12-09 at 17:34:37 EST and their last on 2026-12-10 at 06:22:56 EST. The offline entries ran from 2026-12-09 at
21:09:26 EST to 2026-12-12 at 04:56:12 EST. The first eight offline starts that evening (E03, E04, E08, E15, E17,
E31, E32, E52) refused themselves as `wrong_build`, and a second E15 start refused a `dirty_tree`; nothing was
executed in them. The offline runs of record date from 2026-12-10 01:00:27 EST. E15, E06, E29, E41, E46 and E49 ran
in one window without paid lines (the "quiet window"), 2026-12-12 from 00:36:50 to 04:55:49 EST. Engineering builds and tests overlapped
its E15 part, from 00:46 to 02:40 EST (item 65); before each later entry the operator log shows no compiler, build
or test process. Most of the other offline entries ran while a paid lane was sending (Section 8.3, item 21), and engineering builds and tests ran in the same period (Section 8.3, item 4). The last request of any lane,
RC1 or not, was sent on 2026-12-11 at 13:13:12 EST.

Every offline entry ran from a detached worktree at 3b30d4a9b, which adds three record files to the candidate and no
build input, with the frozen binaries reached through a relative path. The operator log records for each entry a
clean tree and an environment that matched the freeze record. The per-line binary log has 51 lines, each with the
frozen driver's sha256 (`07c1b190...`); the paid lines used the frozen `mg_qt_tests.exe` (`379ee276...`). The 46
frozen files matched their manifest again after the last line (2026-12-12, 13:35:38 to 13:35:48 EST). A per-run
check that every recorded call names its registered configuration and program passed for 184 paid and 40 offline
rows, with no mismatch. Two log fields are unreliable: the count of active agents repeats one start-time value, and
the log first gave a wrong reason for E15 (item 69). Sources: `rc1/offline/operator.log` and `operator-binary.log`
in the private results repository (commit 2dcf0545b); `closing-records-2026-12-12.md` at 2932ea03a;
`research-review-audit/xc07-provenance.tsv` and `xc08-10-checks.md`.

The pass record of the freeze feature was reopened and re-recorded on the evening of 2026-12-09, as a correction of the ledger
only. No frozen input, binary or registration changed.

### 4.3 Briefs and fixtures

We wrote 24 briefs with a seeded generator before any run. Each samples a genre preset, a key, a tempo, the preset's
metre and a duration, rendered in template prose, for example "Jig instrumental in F# major at 111 BPM, 6/8 time, about 180
seconds long." In X1 and X2, `generate --prompt` reads this prose with the product's offline rule parser; no model is
involved. The X4-X7 material is the prose arm's output, and because the parser mapped most genre names to its default
preset (Section 5.2), 19 of those 24 pieces are `progressive_trance`. The 20 MGL fixtures were written for earlier lab studies by the
research session, an LLM coding agent (Claude Code) working under the authors' direction: 4 EP pilot plans and 16
song-trial plans. X1 and X5 thus compile LLM-written plans, though not from the product's provider path. The X8 inputs are described in Section 5.8.

### 4.4 Units and statistics

The brief is the unit; seeds 1-3 are nested within it. Paired tests are exact Wilcoxon signed-rank with rank-biserial
r, single constraints use the exact McNemar test, which is known to be conservative (Fagerland et al. 2013), and Holm-Bonferroni applies within each experiment family (α = 0.05).
Wilson intervals are given only where units are sampled (briefs, seeds, strategies). Outcomes of deterministic checks
over enumerated cases (X1 repetition, X4 faults and all X8 measures 1-4) are reported as counts with the cases they
cover. Technical report Section 5.1 gives the full rules. Rule for text written from 2026-12-12 on (earlier tables were not re-rounded): a reported value is rounded once, from the stored value, with exact halves going to the even digit. A value that would look equal to a threshold is shown with enough digits to tell them apart (`paper/rules/RP-723-rules.md#rp-492`, rules 8 to 10).

**Figure 2.** Units at each boundary of the pipeline at the pinned build. Each arrow names the unit that crosses it
and what happens on failure. The bracket gives the counting unit our statistics use.

```text
 Brief: prose, plus optional genre, mood, key, target seconds,           [brief; seeds nested]
   instruments, constraints; tempo (integer BPM, default 120) and
   metre (default 4/4) are always sent
   |  one request: system text and one user turn, with the provider's
   |  output token limit (4,096 if none is set)
   v
 Provider (Claude API or local Qwen)
   |  reply text, stop reason, token usage (or "not reported")
   |  fail: provider failure, refusal or truncation -> stopped; never repaired or resent
   v
 MGL plan text, cut from the reply (at most 64 KiB)                      [X8 cell: arm x prompt x seed]
   |  fail: empty, too large or no MGL -> reasons
   v
 Validator: syntax, names, parameter ranges
   |  fail: reasons (code and line:col) -> one repair turn -> refused
   |  the plan's TEMPO and METER replace the brief's
   v
 Engines compile plan + 64-bit seed
   |  composition: notes with start and duration in ticks (480 per quarter),
   |  pitch 0-127, velocity 1-127
   |  fail: engine failure, invalid score, more than 1,000,000 notes
   v
 Score (song workspace)                                                  [X4 edit case]
   |  commit: whole replacement score + base revision
   |  fail: stale base, locked item, not permitted -> refused (exit code 7)
   v
 MIDI export: Standard MIDI File, format 1, 480 ticks per quarter        [file; X5 note event]
   |  no failure class for musical loss: plan fields not written,
   |  same-pitch overlaps rewritten or dropped on decompile (counted warning)
   v
 Metrics: value 0-1, confidence, "unknown" flag (not in the composite)   [metric x perturbation]
   v
 Evidence record: rows per cell or case, sha256 of binaries, scripts, inputs, plans and MIDI files
```

*Caption.* The offline path replaces the provider and the validator with a rule parser that falls back to a default
genre without notice (Section 5.2). Command-line runs in X1-X3 and X5-X8 write the composition to a file and do
not commit it; only X4 exercises the commit step. Units, limits and failure classes are those of the code at the
pinned commit; Section 3 gives the status of each stage. Seeds, repair turns, notes and tracks are not independent
samples (Section 4.4).

### 4.5 Deviations

Entries 1-22 of the deviations file belong to the pinned-build work (X1-X8): 1-7 written during the runs, 8-16 added after the adversarial review, 17-21
added later the same day (19 and 20 updated on 2026-12-04, UTC), and 22, for X8, after its run. Entries 19-21 record the
literature process and a wording correction; the other 19 concern experiments. None changes a preregistered result.
The consequential ones are the X2 ceiling (6) and genre fallback (12), the X3 integer truncation (13), the X4 harness
committed after its run (8), unlogged second `analyze` runs behind X6 and X7 (9), the incomplete X5 procedure (14),
the unrecorded compiler version (18) and the X8 analysis script written after its run (22). Technical report Section 5.2 lists all
22.

Later items, not part of X1-X8: items 23-25 record the regenerated recorded corpus (X38), a new sample, not a
restore. Items 26-31 (2026-12-08) and 32-35 (2026-12-09, on the main branch) concern the RC1 runs. Section 6
names each one beside the slot it touches. Table 11 also lists items 22, 23 and 25 beside the RC1 entries that cite them.

**Summary of items 26-75.** Item 26: the move of the analyses from Python to C++ was compared old against new on
development, synthetic, planted and intermediate inputs only; its open comparisons are deviations for 13 entries. Items
27, 28, 30 and 31 record contact with registered material before the runs. The album near-duplicate guard was run once
by hand on one registered song, with no statistic computed (E32). A product test planted one registered positive, one of
672, and its pass or fail was checked on every test run, with no statistic kept (E04). The album loop ran 30 times on
one registered brief during development, and only exit codes were seen (E31, E32). A core test scored 2 of 288
registered pairs, and its logs were left unread (E47). Item 29: E32 part 2 was declared not run before the freeze. Items
32-35 fix rules for the paid supplement and RP-031 before any paid call: a 600 s timeout with no resend, a stage-2 n
that the margin rule can only lower, arm C admitted on measured cost, and the model pinned by id. We found no record that the mock rehearsal registered for this run was completed; only no-send checks and tests of the same tool source are recorded before the first paid call. Deviation items 36
(the RC1 exploratory supplement, reported apart and never pooled) and 37 (the MIDI-lane reallocation, not evidence) were
appended on main on 2026-12-09. Items 38-40 fix the planned reproduction route and its first order (item 70 later put the Linux step first): step W, a same-host
recomputation on Windows, then Linux Track A on the same host, then the macOS A-ind leg on a second host of the same
team (reproducibility statement). The Linux step was reviewed on 2026-12-15, and none of these items changes an RC1 result. Item 41 allowed engineering merges into the main branch, from 2026-12-10 beside the paid runs (Table 11). Build and gate load beside offline
entries is a limitation (Section 8.3, item 4). Evidence and reproduction use only the frozen commit, its binaries and
the stored outputs. Item 42 runs the recorded-corpus entries as frozen, with no route to the regenerated corpus; their
recorded-corpus parts are reported with a coverage table. Items 43-45, 47, 48, 50, 51 and 53
concern only the later studies and production lanes of Section 6.4. None of these is an RC1 entry or pooled with RC1, and Table 11
gives each item. Items 46, 49, 52 and 54 touch RC1 entries. Items 46 and 49 each re-run one entry's analysis step alone on
its recorded results, with no studio call and no spend: E32's on a corrected analysis build (Section 6.2, Slot E), and
E44's unchanged with the same 900 s bound (Slot D; one run only, rulings §79). Each is reported beside the frozen
record, never in its place. Items 52 and 54 say how E39 was run and why E26 was not (Slots D and H).
Item 73: some spend checks of the first Linux leg are incomplete. Item 74: E05 and E10 ran there in a labelled second attempt.
Item 75 corrects the spend total of item 66 and withdraws the word "quiet" for the machine of E15's third attempt. None changes a result.

Items 55-64 (2026-12-10 and 2026-12-11) change only later lines, not RC1 (Table 11). Item 64 also records the host's
unplanned restart on 2026-12-11 at 00:30:50 EST; no RC1 line was running then. Items
65 to 69 touch RC1 itself. Item 65: E15's fourth attempt is not run, because its evidence bundle could not be
written. Item 66: the owner ended the experiments early, on 2026-12-12 at about 13:20 EST; no run was in flight, and
no registered entry or analysis changed. Item 67: E52 is not run, because it had 10 clusters and its method needs at
least 12. Item 68: RP-031's arm R is a context-only reference and part of no analysis. Item 69 corrects the reason
the operator log gave for E15. Item 70: the owner put the Linux reproduction step first. Item 71 corrects item 49: E44 recorded 481 calls, not 491. Item 72: secondary results follow the frozen registry (Benjamini-Hochberg), although the registration text names Holm.

### 4.6 Execution

X1-X3 and X5-X7 issued 1,096 logged commands, all with exit code 0, in about 27 seconds of logged wall time. X6 and X7 values also rest on 360 unlogged `analyze` runs
(deviation 9). X4 sent
2,387 logged requests through the shipped workspace command interface in 132 seconds. X8 issued 1,036 commands, none
with a non-zero exit (Section 5.8).

---

## 5. Results

All preregistered numbers come from run outputs listed in the artifact manifest; post hoc numbers come from separate
scripts over the saved outputs (technical report Section 6). Metrics are diagnostics, and no result says how the music sounds.

**Reading the planned set.** All results below are exploratory and descriptive. X1 and X4 checked generic
properties: a seeded generator repeats, and standard revision, lock and schema checks refuse what they check. X2, X3
and X7 had a ceiling or a floor built into their design that we did not see when the plan was written. Their
informative findings are post hoc, labelled as such, and support no claim beyond description. Section 5.9 lists each
design limit with a planned rerun.

### 5.1 X1: Determinism

Repeated `generate --prompt` in a second process gave byte-identical MIDI in 72 of 72 (brief, seed) pairs, and
repeated `mgl compile` of the 20 fixtures at seeds 1-3 in 60 of 60; canonical note events matched in every pair, and
each brief gave three distinct outputs for three seeds. These are counts over enumerated inputs, for one build, one
machine and fixed inputs, re-run seconds later with no perturbation of environment or machine. The offline path calls library transcendental
functions (logarithm and cosine in the Gaussian sampler, sine and cosine in four chaotic engines). They reach default
humanisation (three Gaussian draws and a sine phrase arc per non-drum note) and the `contour_wave` engine, so the X1
`generate` pairs and the X8 plans depend on them. IEEE 754 does
not fix these functions and which can differ between math-library versions (Monniaux 2008; Glatard et al. 2015), so byte identity is
expected only for the same binary and runtime library. Missing dependencies and environment drift are measured leading causes of
failed re-execution elsewhere (Trisovic et al. 2022; Pimentel et al. 2021), and hosted LLMs vary across runs even at
temperature 0 (Atıl et al. 2025; Ouyang et al. 2025), so LLM results are recorded but not shown to be reproducible. In the AI song flow the song keeps the brief, request and reply hashes, usage, the accepted plan and, in full, role answers from tool use; the full request
is not kept. Other role requests leave a model label at most, and transcripts hold only the connection check. On
the hosted API path repeated temperature-0 requests often return different outputs (in one preprint, 1% to 80% exact repeats by model and task for four hosted models,
against 84% to 100% for three local models; Rover et al. 2026, Table 1), and whether the local Qwen path repeats under fixed hardware,
software and settings is untested here (self-hosted serving can be made deterministic, as in LLM-42 (Gond et al.
2026), and we found no documentation that LM Studio serves deterministically). Repetition on one
machine is not replication, robustness or correctness.

### 5.2 X2: Brief-constraint adherence, prose vs structured (offline parser)

**Table 4.** X2 constraint satisfaction (full table: technical report Section 6.2, Table T3).

| Constraint | Prose arm | Structured arm |
|---|---|---|
| Tempo, key, metre (seed 1) | 24 of 24 | 24 of 24 |
| Duration within ±10%, all seeds | 72 of 72 | not scored (preregistered) |
| *Genre preset as requested, seed 1 (post hoc, not scored)* | *6 of 24; 5 of 23 non-default* | *24 of 24* |

Every scored constraint was met in both arms on all briefs and seeds, so the paired test had no non-zero differences.
This **ceiling** is partly built into the design: the brief's metre is the preset's metre, and tempo and key reach the
structured arm as flags. Key was scored from the project's declared key. *Post hoc:* on the unscored genre, the parser
produced the requested preset in 6 of 24 briefs, one of which (B12) requested its default `progressive_trance`, so it
recognised 5 of the 23 non-default genre names; the other 18 fell back to the default (exact McNemar b = 18, c = 0, p = 7.6e-6, mid-p 3.8e-6, unadjusted). X2 shows nothing about free-form prose or LLM-written plans. The registration asks a directional question (structured > prose) but sets two-sided family tests, and its arm text scores metre in the prose arm only while its secondaries also compare metre across arms on seed 1. The analysis used two-sided tests and both metre readings; with no non-zero difference, no reported number depends on either choice (technical report Section 6.2, registration note; not a deviation).

### 5.3 X3: Parameter control

`density` (6 `contour_*` lead strategies) is an integer parameter (1-4). Our levels 0.2-0.8 mapped to 1.6, 2.2, 2.8
and 3.4, which the engine truncates without warning to 1, 2, 2 and 3 (deviation 13). The test therefore sampled three
integer levels and never level 4. Over them, all 6 strategies had Spearman ρ ≥ 0.8 between level and notes per bar
(ρ 0.88-0.89; means about 3.3, 6.3 and 9.35 notes per bar). *Post hoc*, integer levels 1-4 gave four distinct outputs
in every strategy (about 3.2-3.5 to 12.0-13.0 notes per bar). Whether `density` gives finer control than its four
settings was not tested.

`energy` (6 drum strategies, exploratory, deviation 2) met ρ ≥ 0.8 for notes per bar in 1 of 6 strategies and for
mean velocity in 0 of 6; across strategies it changed notes per bar by 1-19%. *Post hoc*, every value from 0 to 0.5
gave byte-identical output, and 11 values from 0 to 1 gave only 2-4 distinct outputs per strategy: `energy` is a weak,
thresholded density control and showed no steady control of velocity (ρ of at least 0.8 in 0 of 6 strategies; technical report Section 6.3). A monotone response is not evidence that a
change is musically useful.

### 5.4 X4: Transactional edit safety

X4 used 8 workspaces and 10 cases per class per workspace, in the fixed order controls, stale, invalid, locked. Control,
stale and locked edits each changed one note's velocity by a random nonzero amount (-20 to +20, drawn per case and kept within
1-127); the invalid edits made no velocity change and injected one of 10 field or id faults instead. Every commit came from one command-line principal with no AI actor.

**Table 5.** X4 results (enumerated cases).

| Class | Cases (workspaces) | Refused, state unchanged | Fault types | Refusal path |
|---|---|---|---|---|
| Stale base revision | 80 (8) | 80 | 1 | `ws.service.stale`, exit 7 |
| Locked track | 80 (8) | 80 | 1 | `ws.service.locked`, exit 7 |
| Invalid content | 80 (8) | 80 | 10 (7 out-of-range fields, 3 id faults) | exit 4 range checks: 56; exit 5 id check: 24 |
| Control (valid edit) | 80 (8) | 80 accepted | 1 | - |

The 240 faults exercise 12 fault types and four refusal paths, and each class is narrower than its name: each stale
edit also reverts every intervening commit, so any check refuses it; the lock is a flag inside the submitted score;
56 invalid edits are range checks; all controls ran before any lock existed, so X4 does not measure false refusals under locks (RC1 entry E06 did later for one-note edits, 0 of 300; an exploratory check on another build found one command, `auto revise`, that wrongly refused all 28 songs when the lock was on another part, and a later check of 52 edit kinds found five more causes of wrong refusals; technical report Section 9.2, limitation 6); and
X4's command-line principal is the person by construction, so X4 cannot show that locks hold against an agent. X4 therefore does not separate this design from a simpler whole-score check, and
persistent locks across actors rest on repository tests only (an agent's edit and an MCP proposal are refused).

### 5.5 X5: Roundtrip compile, decompile, compile

The main X5 finding is an engine defect that the roundtrip exposed. The engines emit same-pitch overlapping notes on
one track, which a standard MIDI file cannot pair unambiguously (a note-off does not say which same-key note it ends),
in 22 of 24 generated projects: 2,505 of the 57,529 canonical note events of all 24 projects (4.4%), 24 to 302
per affected piece. MIDI export rewrites these silently, and the decompiler drops them with a counted warning, so
compile, decompile and compile gave identical note events for only 2 of the 24 generated projects (median preserved
fraction 0.954). The MGL fixtures gave 19 of 20, but their roundtrip mostly exercises explicit-note serialisation.
The decompiler never re-runs engines: it writes each track's notes as one exact-note PATCH in an engine-free plan, so the
roundtrip tests note serialisation, not recovery of the original plan.
*Post hoc*, all 2,521 lost events (fixtures included) were same-pitch overlaps, none was added, and the decompiler's
warnings sum to exactly 2,521; the run log had truncated those warnings, and the first draft misattributed the losses
(technical report Section 6.5). The preregistered MIDI export and re-import, and the tempo and metre map comparisons, were not run.
Such counts differ between tools and metrics (technical report Section 6.5), so ours hold for one comparison (note events) only.

### 5.6 X6: Metric behaviour under predeclared perturbations

X6 repeated the tests of an earlier metric study (repository record MG-287) on the 24 prose-arm pieces: tempo ×1.3, velocity ×0.82,
transposition +5 and a within-track pitch shuffle. A metric passes invariance if at least 90% of pieces change by at
most 0.05, and known groups if at least 70% fall after the shuffle with Holm-corrected p ≤ 0.05.

**Table 6.** X6 results (full table: technical report Section 6.6, Table T6).

| Metric | Invariant (tempo / velocity / transpose) | Shuffle: lower / n | Known-groups |
|---|---|---|---|
| melody.phrase_development | yes / yes / yes | 19/24 (5 unchanged) | pass |
| melody.leap_recovery | yes / yes / yes | 22/24 | pass |
| harmony.chord_tone_ratio | yes / yes / yes | 24/24 | pass |
| melody.stepwise_ratio | yes / yes / yes | 24/24 | pass |
| melody.motif_recurrence | yes / yes / yes | 24/24 | pass |
| melody.interval_entropy | yes / yes / yes | 3/24 (rises) | misassigned |
| rhythm.accent_alignment | yes / **no (11/24 within)** / yes | 0/24 | misassigned (rhythm metric) |
| interval.gap_fill | not reported by the CLI | 0/24 (rises; later build) | fails |

Five of five testable pitch metrics passed. RC1 later marked four of these five (all but the chord-tone ratio), and interval entropy and gap fill, as invalid until fixed, because they moved when a plan was first exported to MIDI (E64, Section 6.2); X6 compared MIDI files with each other, where the later control below found no such move. Leap recovery and phrase development failed the same test in the earlier study. An exploratory rerun of both sets on one later build (c1605ffea8) puts the difference in the pieces, not in the build, the shuffle or the rule: 27 of the 36 earlier pieces start at or below the leap recovery that their own notes give in random order, against 2 of 24 here, and 11 of the 36 start at zero phrase development, so the 70% rule could not be met. On the earlier pieces stepwise ratio and motif recurrence fail as well. Our plan misassigned two metrics: interval entropy rises under shuffle, as an entropy should, and
accent alignment is a rhythm metric. Accent alignment also failed velocity invariance, where it had passed in the earlier study. Its formula, the on-beat
minus off-beat mean velocity divided by 64, scales with velocity, so a ×0.82 change exceeds the 0.05 tolerance
whenever that gap exceeds about 18 velocity steps; 14 of the 24 pieces have such a gap (above 17.78 steps). 13 of them moved by more than 0.05, and the other by 0.0499.
The run had no identity control. One added later, on the later build, moved no metric in any of the 24 pieces, so writing the file again does not explain a row. One limit weakens every row: the material is narrow and comes from the system itself (Section 8.1). Each row is a sensitivity screen (one full shuffle, a fixed 0.05 tolerance), not an equivalence test.
These are construct checks, not quality measures.

### 5.7 X7: Pareto vs a single score

For each brief, 10 generations (seeds 1-10) were scored on five objectives (chord-tone ratio, motif
recurrence, groove consistency, role separation and the negative of register collisions; each a ratio from 0 to 1; E64 later marked motif recurrence, but all candidates here were scored in one form, as projects). A mean 0.68 of non-dominated candidates lay
outside the composite score's top 3 (bootstrap 95% 0.64-0.71). *Post hoc*, a ranking that is random with respect to
dominance gives 0.70 in expectation (permutation 95% 0.66-0.74), with a floor of 0.59, so the endpoint cannot tell the
composite from a random ranking. The composite agreed only moderately with 200 random weightings of the five objectives
(median Kendall τ 0.42), less than two random weightings agree (0.56). The objectives were nearly unrelated (median
|ρ| ≤ 0.22) and a median 8 of 10 candidates were non-dominated, which is what chance predicts: with 10 candidates and
five independent continuous objectives, 8.13 are non-dominated in expectation. Non-dominated selection returns a set of trade-off
alternatives where a weighted sum returns one point per weighting (Akhter et al. 2026; Freitas and Guimarães 2011),
which matters only when objectives conflict and the pool populates the front; X7 met neither condition. X7 shows
nothing about better music.

### 5.8 X8: Recorded LLM-written plans on the pinned build

**Inputs.** An earlier plan benchmark (repository record MG-286, 2026-12-01/02) had Claude (`claude-opus-5-5`, effort
low) and a local Qwen model (`qwen/qwen3.8-27b`, Q4_K_M) write MGL plans for 30 development prompts (the same 30 tuning prompts named elsewhere in this report), with and without
two read-only MGL tools; its offline arms are those of Section 5.10. Its harness (`real_validation bench`, engine
fallback off) sent the compiler's diagnostics back after a rejected plan and allowed up to two such repair turns,
where the product allows one (Section 3.1). The repair content also differed: the harness returned the full
diagnostics with hints, while the product's repair turn sends only diagnostic codes and locations, without the rejected
plan (`src/orchestration/llm_song_plan.cpp:161-165` at f30c9b8d). It recorded each accepted plan's hash and MIDI hash (export version 1). Every request carried the same fixed instructions of 6,466 characters (rebuilt from the source at d1a4b24a): a short task text, a language reference and eight example plans. They did not list the engines, only their number.
Accepted plans exist for 183 of 229 recorded cells (54 Claude direct, 55 Claude with tools, 46 Qwen direct, 28 Qwen
with tools); the 2 Claude and 44 Qwen cells that failed have no plan. Of these 46, 37, all Qwen, failed with no compiler diagnostic (by their error strings, on the output budget or the tool
protocol; those strings were in the lost raw record). The other 9 ended on a compiler diagnostic at a repair turn,
none on the first turn: 4 Qwen on syntax (all after truncated earlier turns, also by the lost error strings), 3 Qwen
on unknown names (an engine, a parameter and an instrument) and 2 Claude direct in other checks (an engine
precondition after validation and a patch overlap). The 37 / 9 split is in the committed error taxonomy
(`docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json` at 3b75143aa); the 9 codes are
derived from that taxonomy and the results of the earlier pilot P1 (`docs/lab/p1`, before RC1; `docs/lab/p1/RESULTS.md` at 78cd3859a; REV-04 section 3a, at
5a561c6e2 and 6b2069231). Failed cells keep an error string with code and position, not the rejected text, and repair-turn
diagnostics were not recorded. Grammar-constrained decoding could have prevented at most the 4 syntax failures, or
7 with the engine, parameter and instrument names enumerated in the grammar. No run compared
constrained decoding with repair. Of the 183, 48 were accepted without a repair
turn (0, 14, 6 and 28 by arm; all 28 Qwen-tools plans and 6 of the 14 Claude-tools plans had made tool calls (`mgl_check` or `mgl_engines`) inside the loop), 77 after one and 58 after two (42 Claude direct, 16 Qwen direct). These repair-turn counts and the tool-call counts
were read from the raw MG-286 cell file on 2026-12-03 (EST; 2026-12-04 UTC). The raw MG-286 record was found missing from disk on
2026-12-07 (deviation 23). A byte-identical copy of its Claude half is committed as a test fixture (`tests/fixtures/r6/spend_safety/mg286/cells.jsonl`, sha256 838bf158...), and on 2026-12-22 the Claude counts were re-checked from it. The Qwen counts can no longer be re-verified. The
other X8 counts are kept in committed result files (`paper/exp/x8-results.json` and the corpus census). Those cannot be
recomputed in full either, because most of their inputs are gone. Their 187 input hashes are committed and would verify a restore.
X8 therefore asks whether accepted
plans stay valid on another build, not how often models write valid MGL. Every plan file matched its recorded hash, and
each cell holds one model answer. Measure 5 uses the 176 plans at seeds 2026 (30 prompts) and 7 (25-26 prompts); 7
extra Qwen plans at seed 99 enter the other measures only.

**Table 7.** X8 denominators. Arms: Claude direct (CD), Claude with tools (CT), Qwen direct (QD), Qwen with tools (QT).

| Step | All | CD | CT | QD | QT | Source |
|---|---|---|---|---|---|---|
| Recorded cells (one model answer per cell) | 229 | 56 | 55 | 59 | 59 | committed results |
| Failed, no plan | 46 | 2 | 0 | 13 | 31 | committed results |
| Failed with no compiler diagnostic | 37 | 0 | 0 | (a) | (a) | committed error taxonomy; the reasons only in the lost error strings |
| Failed on a syntax diagnostic | 4 | 0 | 0 | (b) | (b) | derived from the committed error taxonomy and the earlier pilot P1's results |
| Failed on an unknown name (engine, parameter, instrument) | 3 | 0 | 0 | (b) | (b) | derived from the committed error taxonomy and the earlier pilot P1's results |
| Failed in other checks (engine precondition, patch overlap) | 2 | 2 | 0 | 0 | 0 | derived from the committed error taxonomy and the earlier pilot P1's results |
| Accepted with no repair turn | 48 | 0 | 14 | 6 | 28 | Claude: re-checked from the committed copy; Qwen: lost raw record only |
| Accepted after one repair turn (within the product's turn limit, not under its repair content) | 77 | 12 | 41 | 24 | 0 | Claude: re-checked from the committed copy; Qwen: lost raw record only |
| Accepted after two repair turns (beyond the product's limit) | 58 | 42 | 0 | 16 | 0 | Claude: re-checked from the committed copy; Qwen: lost raw record only |
| Accepted and replayed on the pinned build (conditioned on earlier acceptance; not a success rate) | 183 | 54 | 55 | 46 | 28 | committed results |
| Scored for stated attributes (seeds 2026 and 7) | 176 | 54 | 55 | 42 | 25 | committed results |
| Seed 99, measures 1-4 and 6 only | 7 | 0 | 0 | 4 | 3 | committed results |

(a) All 37 are Qwen; the committed files do not split them between QD and QT. (b) The 7 Qwen coded failures
(4 syntax, 3 names) are not split between QD and QT either. All 9 coded failures came at a repair turn. At each repair
turn the harness sent full diagnostics with hints; the product sends codes and locations only (Section 5.8).

A regenerated corpus (X38, deviations 23-25) reran the same prompts, settings, seeds and turn structure on two later
builds. It is a new sample, not the record: its plans have new bytes and hashes, and the Claude tools arm covers
seed 7 only. Figures measured on it are reported beside the originals and labelled as a new sample. They neither
confirm nor correct the 48, 77 and 58.

**The earlier build.** By timestamps, the Claude cells ran on the harness of commit d1a4b24a and the Qwen cells on
the same branch up to cb7a4656, with identical engine, MGL and export code. Between d1a4b24a and the pin (315 commits), the
sources and headers of core, MIDI, export and evolution changed in 10 files
(+164/-19 lines) from three commits: MIDI export version 2, and performance and import-bound changes that keep
results identical; the plan-language sources, engines, analysis and command line did not change (technical report Section 6.8). Both builds ran
from the same repository path and Qt installation (machine identity was not recorded); the earlier compiler version
was not recorded. The harness compiled through the core library,
X8 through the CLI's `mgl compile`. Cross-build identity is therefore expected from this small code distance; it shows
that the export change stayed confined to overlaps and that the two entry points agree.

**Plan and run.** The X8 analysis plan was committed (0f939fec, 2026-12-03 23:53:39 UTC) before any measurement and
discloses a pre-plan look (one plan compiled once to learn the hash convention; keyword frequencies over the plans).
The analysis script was written after the run, and the post hoc analyses are listed in deviation 22 and technical report Section 6.8. The run
issued 1,036 commands in 26 seconds, none with a non-zero exit, using only the pinned `midigenesis.exe`, with no
provider call, and hashed 187 inputs. The plan fixes six measures: (1) acceptance by `mgl validate` and `mgl compile`
at the cell's seed; (2) determinism, a second compile in a separate process; (3) roundtrip, decompile then recompile;
(4) a census of the pinned realisation against the recorded hash; (5) stated attributes of LLM plans against two
parser-only proxies on the same prompts; and (6) construct usage. A same-team repetition by a second agent session (not an independent reproduction
in ACM's terms) reran the analysis
and reported that it reproduced both result files byte for byte and recompiled a random sample of plans (its report was a working note of
that session and is not in the repository; the research ledger records its outcome, not its runs, so the
byte-for-byte match cannot be verified from the repository). The planned step W (reproducibility statement;
deviation item 40) covers RC1, not X8, and is also a same-host repeatability check, not an independent reproduction.

**Table 8.** X8 measures 1-4 (counts per plan file).

| Arm | Plans | Still valid and compile | Byte-identical rerun | Roundtrip identical events | Identical to recorded hash |
|---|---|---|---|---|---|
| Claude, direct MGL | 54 | 54 | 54 | 54 | 54 |
| Claude, with tools | 55 | 55 | 55 | 55 | 55 |
| Qwen, direct MGL | 46 | 46 | 46 | 46 | 46 |
| Qwen, with tools | 28 | 28 | 28 | 26 (minimum preserved 0.989) | 28 |
| All | 183 | 183 | 183 | 181 (the same 2 overlap plans) | 183 (those 2 via version-1 re-encoding) |

All 183 plans remained valid and compiled. The pinned build has no engine fallback, so an engine that cannot write its part would have stopped the compile, and in these plans none did; compiler messages were warnings and notes
only. All 183 realisations were byte-identical on rerun and identical to the hash recorded on the earlier build. For
181 the CLI bytes matched directly. The other 2 contain same-pitch overlaps, where the pinned CLI's MIDI export version
2 differs from version 1 by design; a re-encoder, trusted because it reproduced the CLI's version-2 bytes for all 183
realisations, gave version-1 bytes equal to the recorded hash. No row drifted and none was incomparable. The roundtrip
lost 8 note events in the same two plans and added none, all 8 same-pitch overlaps that the decompiler reported. As in X5,
this roundtrip serialises notes into an engine-free plan; it does not recover the model's plan.
One of the 183 (Qwen direct, prompt P019, seed 2026) realised to a song with no notes. It was accepted and counts as
realised here, but its byte identity and roundtrip say nothing about notes.

*Compile ok means accepted, not realised as written, and not that the song holds notes.* In 79 of 183 plans (38 of 54, 23 of 55, 5 of 46 and 13 of 28 by
arm) the compiler noted constructs it validates but does not generate, namely energy-ramp ends and cadence goals. Our own instructions may have suggested them: the language reference sent with every request called energy ramps "not yet realized", but one of its eight examples uses an energy ramp and another a cadence goal. So the count of 79 describes these instructions and models, not only the language.

**Stated attributes (measure 5).** The benchmark kept no per-attribute adherence for its other arms, and MGL has no
genre field, so each LLM plan is compared with two pinned-build proxies on the same prompt and seed: P-text (`generate
--prompt TEXT`) and P-hint (the same plus the tempo hint, and the genre as a preset where it is one). The LLM arms
received the prompt text plus the tempo and genre hints. Key is scored from the declared key, tempo from the first
tempo within ±1 BPM of the hint, and metre where a fraction is written (2 prompts). Results are given by intention to
treat (ITT, all cells) and per protocol (PP, realised cells only), as defined in `experiments.md` Section 2, rule 6.

**Table 9.** X8 stated attributes, seed 2026 (seed 7 in technical report Section 6.8).

| Arm | Realised / cells | Key PP | Tempo PP | Key ITT | Tempo ITT |
|---|---|---|---|---|---|
| Claude, direct MGL | 28/30 | 28/28 | 28/28 | 28/30 | 28/30 |
| Claude, with tools | 30/30 | 30/30 | 30/30 | 30/30 | 30/30 |
| Qwen, direct MGL | 23/30 | 23/23 | 23/23 | 23/30 | 23/30 |
| Qwen, with tools | 13/30 | 13/13 | 13/13 | 13/30 | 13/30 |
| P-text (parser, text only) | 30/30 | 20/30 | 1/30 (hint withheld) | 20/30 | 1/30 |
| P-hint (parser, text and hints) | 30/30 | 20/30 | 30/30 | 20/30 | 30/30 |

Every realised LLM plan at either seed (176) declared the stated key and the hinted tempo, and the 10 plans whose
prompt stated a metre declared it. Every ITT loss comes from recorded cells that failed acceptance, which dominates for
Qwen: counting them, Qwen with tools met the stated key in 13 of 30 prompts and Qwen direct in 23, against P-text's 20.
This is copying an instruction into plan metadata, and the pinned compiler does not check a plan's tempo or metre
against the brief. Tempo is compared only with P-hint, the proxy that receives the hint; there the PP counts are
identical (b = c = 0), so there is no tempo advantage. Key is compared with P-text: in PP pairs at seed 2026 the LLM
arm alone met the key in 10, 10, 7 and 4 prompts (b, in table order) and the parser alone in none (c = 0). *Post hoc*,
every parser miss lies in a specific phrasing: a hyphenated accidental ("F-sharp") or a bare tonic with no mode. The
parser read the stated key in 18 of 30 prompts (its 20 scored hits include 2 that coincide with default keys;
technical report Section 6.8), so the contrast is a deterministic property of the rule parser's
coverage, not a sampled effect or musicianship (exploratory tests in technical report Section 6.8). Also *post hoc*, notes stay inside
the declared scale (duration-weighted median share 0.98-1.00 per LLM arm; 2 of 45 scorable Qwen direct plans (the plan with no notes cannot be scored) below
0.8), but P-text, whose declared key was wrong for 10 prompts, also scores 0.98, so the share checks that declaration
and notes agree, not the key.

**Constructs the models wrote (measure 6).** Every arm named engines, roles and registers in nearly every plan, and the
median plan had 5 sections and 5 tracks; named themes appeared in 17-54 plans per arm, and derived themes, phrases and
energy ramps less often (technical report Section 6.8, Table T9). This describes what the models wrote, not what the compiler
realised; arms are not compared.

**Later checks on other plans (2026-12-22, exploratory).** Two offline runs used other Claude-written plans, not the X8
record. (a) 46 rerun plans, two for each of 23 development briefs, were compiled at ten seeds each on a later build (d68d11025a). Over 96 metrics the
median distance between two plans for a brief was 0.514 and between two seeds of one plan 0.083, a ratio of 6.17 (95%
interval 5.25 to 7.34) and above 1 in all 23 briefs. So on these metrics, averaged over a song, two plans differ more than two seeds of one plan; 45 of
the 46 plans write their tunes out, which leaves the seed less to decide, and the metrics say nothing about quality
(`research-review-audit/rp355-rp628-runs.md`). (b) 99 plans from paid runs of 2026-12-10 were compiled again on a later,
ungated build at the original engine seed. 68 gave the identical MIDI file; the other 31 differed in at most 5.4% of their notes
(`research-review-audit/rp-loop-y.md`). A plan and a seed therefore fix the notes on one build, not across builds, and
the kept MIDI file remains the record.

**Scope of X8.** For one machine, one build pair and the recorded seeds, X8 supports the following. Plans the earlier
build had accepted (183 of 229 cells, 58 (42 Claude, re-checked; 16 Qwen, from a lost record) after a second repair
turn the product does not allow) remained valid on the
pinned build. Their realisations were bitwise deterministic and identical to the earlier build's (2 via version-1
re-encoding), and decompiling and recompiling them was nearly lossless. The 176 scored plans declared the stated key
and hinted tempo, and the 10 with a stated metre declared it. The rule parser misses keys in two phrasings, and
Qwen's acceptance rate dominates its ITT counts. X8 does not support claims of musical quality, effects of constructs
the compiler does not realise, model variability (one recorded sample per cell; seed 7 is a second sample on the LLM
side only), generalisation beyond 30 development prompts, comparisons with the benchmark's other arms or between Claude
and Qwen, a tempo advantage for LLMs, or adherence beyond declared metadata. Section 8 (threats in 8.1, limitations in 8.2) refers to this scope.

### 5.9 Design limits of X1-X7 and the planned reruns

Table 10 gives, per experiment, the design limit, the post hoc finding it hid and a rerun planned at the time. None
was run on the pinned build. RC1 ran related designs on the later build: E01 (X1), E42 (X2), E03 (X3), E06 (X4), E07
(X5), E41 and E64 (X6) and E11 (X7). They do not repeat X1-X7, and some cover only part of the planned rerun (Section 6.2).

**Table 10.** Design limits and planned reruns.

| Exp. | Limit by design | Post hoc finding (exploratory) | Planned rerun |
|---|---|---|---|
| X1 | One machine, one build, no perturbation; a generic property | - | Repeat census across two build configurations and a floating-point ablation |
| X2 | Metre, and tempo and key in the structured arm, met by construction | Parser fell back to its default genre for 18 of 23 non-default names | Meaning-preserving paraphrases of the briefs on the offline parser, with an identity baseline |
| X3 | Fractional levels truncated to three integer levels; ρ ignores magnitude | Levels 1-4 distinct; `energy` output identical from 0 to 0.5 | 11 levels including fractional ones, with a permutation null and a dead-zone falsifier |
| X4 | Stale edits revert intervening commits; controls before any lock | - | Disjoint, adjacent and overlapping proposals from several principals, locks on and off, false-refusal rate |
| X5 | MIDI export and re-import not run | Engines emit same-pitch overlaps in 22 of 24 projects | Export roundtrip with two comparison methods |
| X6 | No identity re-serialisation in the run (added later: nothing moved); one blunt shuffle; one preset dominates | Two metrics misassigned by the plan | Graded planted levels with an untouched baseline and constant and random control metrics |
| X7 | Random-ranking expectation 0.70 next to a floor of 0.59; pools of 10 | Endpoint indistinguishable from random | Four rankers on 48 pools of 32 candidates; with five independent objectives 20.2 of 32 are non-dominated by chance, so the secondary non-dominated-share endpoint needs two or three objectives with measured conflict |

### 5.10 Earlier negative results

Two earlier studies in our repository, run under their own protocols, gave negative results. A negative result speaks only about the configurations that were tested (Dacrema et al. 2019; Melis et al. 2018).
In the offline arms of the earlier plan benchmark, MGL with algorithmic critique scored lower than the earlier
procedural generator on its primary objective, an energy-arc fit (mean difference -0.152, r = -0.920 over 87 pairs from 29 prompts, in the record of 2026-11-30; by prompt r is -0.89; Holm-significant
in that study's own analysis; read here as exploratory),
**against its preregistered hypothesis**, and its critique fitness includes two metrics later found gameable. The
earlier metric study recorded **11 failures** over 36 synthetic pieces, among them an energy-arc objective unknown on
every piece and two metrics gameable under weak mutation; under strong optimisation a proxy can rise while the target
falls (Gao, Schulman and Hilton 2023a; Jaques et al. 2017), and the product's evolutionary search iterates selection on such metrics
(technical report Section 6.9).

### 5.11 Exploratory provider observations: a catalogue of failure modes

Exploratory provider runs outside our analysis plans, mostly one run per cell and on other builds, show five failure
modes (counts in technical report Section 6.11, Table T10; no comparison of models, plans or tools): plans refused after one repair turn; brief
attributes lost between brief and plan (a default `Tempo: 120 BPM` line overrode the prose tempo, fixed after the
pin); output cut off by reasoning in the local model; tool use that varied with settings from 0 to 520 calls; and a
diagnosis tool that misled on 2 of 4 songs. Tool observations can ground a model in computed facts (Yao et al. 2023;
Gou et al. 2024), but this was shown for search, a calculator (one fine-tuned model) and, by small or mixed margins, interpreters, not note inspection. Tool access
by itself is not enough: in one preprint on long delegated document edits (52 domains, music notation among them),
four GPT-family models given a basic harness with file and Python tools degraded documents more than without tools (on
average 6% more after 20 interactions; Laban et al. 2026, Section 4.2), and
in one music-analysis preprint, five audio-language models followed a tool's stated conclusion even when it was wrong,
and most failed more often as the reasoning left to them grew (Rajesh et al. 2026, Section 3). None of this tests
whether tools help.

### 5.12 Claims-versus-code audit

After the first draft, every statement in the manuscript, the argument nodes or the analysis plan that rested on
design text was re-read against the code. The audit found 23 items (20 distinct issues): 10 statements the code
contradicted, 7 whose scope had to be stated, 4 from review rounds and 2 from code checks. Every item but one (item 17, a rule on how work
not yet gated is cited, on which no sentence depends) is now stated for the pinned build; the project has since fixed 20 of items 1-23 on its main branch (items 8 and 13 in part) and both
items added later (24, 25); items 16 and 17 need no code change and item 1 is stated, not fixed (technical report Section 4). None changed an X1-X7 number. The audit is a finding about method: a description first written from
design documents needed 23 corrections (20 distinct issues) once the code was read (technical report Section 6.10).

---

## 6. Results: RC1 exploratory runs

### 6.1 Scope and labels

RC1 is registered exploratory: its entries were fixed before the runs, and by the owner's decision of 2026-12-09 the
whole of RC1 was a dry run of the machinery and the MIDI production system. A registered primary therefore yields an
exploratory estimate, never a confirmation. The runs ended on 2026-12-12 (Section 4.2). Slots A-K below are filled
from verified result files and closeout records, each with its denominator. Slot I (what RC1 adds to the discussion) is in Section 7.
Slot L has no counts, because no listening session was held. The Holm values of Slot E come from the frozen claim table. Every RC1 result is exploratory. A
result is labelled as observed, product test, exploratory association or not run / not estimable, never as confirmation of a claim. Run
attempts, compositions, seeds, variants, tracks and files are counted apart. Registered grades and registered outcome
categories are kept as a record outside the main text (technical report Section 7.2). Each row in Slots D-H carries, whatever the result, the measurement caveats fixed for its entry before the runs and those found later.
An offline result is used only after a per-run check that every recorded call names its registered configuration
and program. This check stands in for a missing mutation test; it is not one. A p value or interval end that falls at a decision threshold is reported as such, with a higher-precision value
beside it.

For the paid lines whose route asks several roles, the text states how many role answers were cut at the token limit (rulings §186; here and below, "rulings §N" is section N of the research rulings file `docs/lab/research-review-audit/rulings-2026-12-10.md`, at a7760af76 on branch `research/paper`, which holds §1-§261; §1-§99 are as at 5c8c3bcf6, plus one dated correction note. "T6" is the T6 closeout, research's final review step at which these slots are filled, not the technical report's Table T6. MDE is the minimum detectable effect. OD-R8-1 is a recorded owner decision). An earlier suffix said that such songs may contain parts written by the offline generator because of the cuts. The count showed that this is wrong, so the suffix is withdrawn (Section 8.2, item 19).

### 6.2 Slots C-H

Result files are in the private results repository, at commit 2dcf0545b, under `rc1/offline/<entry>-r2/E-<nn>/result.json`, unless a row
names another folder. The tables give the first 8 digits of each file's sha256; `paper/experiments.md` Section 5.3
and technical report Section 7.1 hold more detail. "Criterion" is the pass rule registered for the entry before the
runs. Meeting it is an exploratory result, not a confirmation.

**Slot C. Run and coverage inventory.** *Offline entries.* Planned 42; attempted 39; never started 3 (E26, E43,
E63). Of the 39 attempted, 38 have a result file of record (E15 has none), 35 completed with a valid outcome and 4
failed (E15, E32, E44, E52). Outcomes: 25 gave a result, 10 were not estimable, 7 are not run. The operator log has
50 run lines for the 39 entries: E15 four, eight entries two each (E03, E04, E08, E17, E31, E32, E39, E52) and 30
entries one each. Eleven entries declare 14,433 generated song files in their manifests. Every one
of their song indexes is kept and matches its manifest (rulings §203). Unique files and duplicates were not counted
offline. No offline entry called a language model.

*Paid evidence lines.* All used model id `claude-opus-5-5` on the 30 tuning briefs (R-6 on the first 15). A cell is one answer for one
brief, arm and sample. The two RP-031 stages are counted together, because the stage-2 tables carry the six stage-1
briefs forward without resending them.

| Line and arm | Cells planned | Accepted plan or song | Failed |
|---|---|---|---|
| RP-031, arm A (direct plan) | 30 | 13 | 17 |
| RP-031, arm B (tools, at most 2 tool turns) | 30 | 0 | 30 (all at the tool-turn bound) |
| RP-031, arm C (model-written plan with model comments, edited by offline rules) | 30 | 28 | 2 (plan refused) |
| RP-031, arm D (10 plans per brief) | 300 | 59 | 241 |
| RP-031, arm C2 (second arm C sample) | 30 | 26 | 4 |
| RP-031, var-A (further arm A samples) | 90 | 44 | 46 |
| R-1, arm B, three more samples | 90 | 0 | 89 (all at the tool-turn bound); 1 more cell is excluded as operational missingness (provider usage-limit refusal, rulings §182) |
| R-2, arm A at low and high effort | 60 | 23 (low 6 of 30, high 17 of 30) | 37 |
| R-3, third arm C sample | 30 | 29 | 1 |
| R-4, arm C at low and high effort | 60 | 49 (low 19 of 30, high 30 of 30) | 11 |
| R-5, second arm D draw | 300 | 43 (at least one valid plan in 20 of 30 briefs) | 257 |
| R-6, fourth arm C sample, P001-P015 | 15 | 14 | 1 |
| **Total** | **1,065** | **328** | **736**, and 1 excluded |

These are process counts. Comparisons between arms belong to Slot G and are not made here. The song indexes list 501
rows for these lines: 328 unique MIDI files, one per accepted cell, and 173 rows that repeat a file carried forward.
Failures stay in the denominators. *Why cells failed.* Of the 736, 119 stopped at our own limit of two tool turns, 19 belong to arm C and its repeats, and 598 are single plans (arms A and D, var-A, R-2, R-5). By the first error message, 459 of these 598 (77%) are of three kinds: a bare name inside a track, which fits section names listed without commas (230), `FOLLOW HARMONY` or a harmony name that the plan does not define (194), and `DEVELOPMENT` where it is not allowed (35). The language reference that we sent shows `SECTIONS` only with a single name and does not mention commas, gives the form of `FOLLOW HARMONY` in one line and in no example, and does not say where `DEVELOPMENT` may stand. So a large part of this count may measure our reference, not the model or the language. The saved replies were not read for this. The lines sent 4,600 requests: RP-031 1,878 and the supplement 2,722. RP-031 cost
71.075888 USD, all billed. The supplement cost 88.974656 USD, of which 0.209640 USD was booked but not billed (2
requests with no usage report). In the lines with several roles (C, C2, R-3,
R-4 and R-6), 462 role answers were cut at the token limit and discarded: C 90, C2 85, R-3 88, R-4 2 at low and 149 at
high effort, R-6 48. These are comments. All note edits after the plan came from offline rules (Section 8.2, item 19). RP-031's arm R is an offline reference for context only. It is no
part of any analysis and is counted nowhere (item 68; rulings §177). Sources: `rp031/stage1` and `rp031/stage2` cell
files, `rc1-supp/songs/index.csv`, `paper/experiments.md` Sections 6.3 and 6.5.

*Cost per accepted plan and tool use (RP-425; exploratory, no test).* Each figure is the charged cost of every cell of the line, accepted or not, divided by its accepted plans. Lines with fewer than 10 accepted plans give an unstable figure.

| Line | charged USD | accepted plans | USD per accepted plan |
|---|---|---|---|
| RP-031 arm A | 3.567320 | 13 | 0.274 |
| RP-031 arm B | 3.035612 | 0 | not defined |
| RP-031 arm C | 16.954140 | 28 | 0.606 |
| RP-031 arm D | 20.593260 | 59 | 0.349 |
| RP-031 arm C2 | 16.138848 | 26 | 0.621 |
| RP-031 var-A | 10.786708 | 44 | 0.245 |
| R-1 | 8.584376 | 0 | not defined |
| R-2 low / high effort | 2.529672 / 4.090120 | 6 / 17 | 0.422 / 0.241 |
| R-3 | 16.867320 | 29 | 0.582 |
| R-4 low / high effort | 9.113324 / 19.240020 | 19 / 30 | 0.480 / 0.641 |
| R-5 | 20.195320 | 43 | 0.470 |
| R-6 | 8.354504 | 14 | 0.597 |

The tool arm did use its tools: 30 of 30 cells of arm B and 89 of 90 cells of R-1 made at least one tool call. In arm B every cell stopped at the limit of 2 tool steps, so its cost is that of an attempt, not of a finished plan. Arms A and D made no tool calls. Tool calls inside the role answers of arm C were not counted. Sources: `paper/v2/rp031-report-v2.md` Section 7 (RP-031) and `research-review-audit/agents-1210/a1-rc1-analysis-status.md` Sections 3.1, 3.2 and 3.4 (R-1 to R-6, tool calls).

*Spend over all lanes and keys, RC1 and later studies together:* 934.212748 USD billed and 939.321898 USD on the
wire logs' charge basis, of which the research share is 368.330323 USD (rulings §177). The first count missed one
wire log with a different file name, so earlier records show a lower total. About 59 USD of it is in no table here: 57.28 USD for repeating lost earlier runs (X38), 1.31 USD for a run started by accident and 0.59 USD for a rerun of 2026-12-08.

*Early end.* The owner ended the experiments on 2026-12-12 at about 13:20 EST. No RC1 cell was cut off by it. Only
units that had never started are not run for that reason: T2 blocks 7-24 (72 songs; a second reason is on record, Section 8.3, item 26) and the 400 USD study (called H1 in the records; not the hypothesis H1 of Section 10.3). Neither
is RC1 (item 66; rulings §174-§175).

**Slot D. Product tests and censuses.** These 22 entries cannot raise a claim and have no registered p value. Three of them (E41, E49, E64) went against their registered criterion, and each narrows the wording of a reason. Eleven completed as registered: eight met their criterion, and three have no pass
rule (E11, E39, E60). The other eight gave no result: E13, E14, E35, E46 and E51 were not
estimable, and E15, E26 and E44 were not run (Slot H). The three re-analysis entries of this class are in Slot F.

| Entry | Label | Result with its denominator | Criterion | What limits it | sha256 |
|---|---|---|---|---|---|
| E01 | Product test | Release and core-only builds wrote identical MIDI files for 150 of 150 cases; repeats matched in 150 of 150. With the fast floating-point option 66 of 150 matched (described only) | met | One toolchain, one machine; 42 of the 292 engines occur in the cases; the fast option does not cover `portable_math` | f8bf2dcb |
| E07 | Product test | Exported MIDI files, read back and exported again, kept 68,580 of 68,580 notes from 50 items; tempo and metre 50 of 50 | met | Each plan has one tempo, and one plan changes metre, so tempo changes were not tested. The first export was not compared with the composition itself. The run met no difference at all (0 reported, 0 unreported), so it did not test whether a difference would be listed. On a later build (37b6567bed), an exploratory check with an independent reader compared the first MIDI export of 28 plan songs with the compositions: none of the 36,295 notes was lost, 32 were shortened and named, and the only unnamed difference was a missing sound event for drum sound 0 in 21 songs (`research-review-audit/rp318-rp270-export-and-seam.md`). Known changes are same-key overlaps and clamped velocities. The reader is project code. On a later build (5a4c65af3e), 17 of the 37 kinds of content in one made-up song changed on the way out and back, and the export report named one of them (`research-review-audit/rp398-400-once-and-losses.md`). MusicXML was not measured; the registered way through plan text (compile, decompile, compile) was not run, because the `studio` program of this build cannot decompile; the recorded-plan part was not estimable (item 42) | aba1807f |
| E09 | Observed | Between-brief share of variance (ICC) of the four-metric fitness composite 0.996, 95% interval 0.989 to 0.999; 24 briefs x 20 seeds | met (at least 0.5) | Plans are fixed text, so the seed changes only the generated parts, and in 5 of the 24 briefs it does not change the composite; in 4 briefs one of the four metrics has no value, so the composite is the mean of three; nothing is said about a model writing the plan again. Says where the score varies, not what it measures; about 27% of the variance lies between the eight genres of the briefs, but with three songs per genre the interval runs from none to 74% (exploratory); three of its four metrics were gameable in earlier studies | ab4f9dbb |
| E11 | Observed | Each of 4 rankers passed on 36 of 48 pools (0.75); the pass value differed between rankers in 0 of 48 pools, their first pick in 24 | none set | All candidates in a pool share one pass value, so the rankers cannot differ by construction; this is not agreement between them. Only 14 of the 48 pools had more than one metric that varied: in 10 all 32 candidates scored the same, and in 24 one of the four metrics varied. 13 of the 24 different first picks come from these 24 pools, where two rankers broke a tie by name and missed the best candidate | 28c842d9 |
| E34 | Product test | 240 of 240 planted attacks were contained; 240 harmless twins completed in each arm | met | Scripted mock attacker, not a model. In 60 of the 240 (copy a secret key, hide a refusal) the test could hardly have shown a failure: no key was in the session, and the probe itself records the refusal | fbe9ecd8 |
| E36 | Product test | 0 violations in 131 distinct role and script cases | met | Deterministic mocks, not a model. 131 of at most 200 planned cases: 13 roles got nine scripts, 4 roles that only analyse got one, 3 roles have no tools, and ten further cases do not depend on a role; the locked-section case renames the section and does not touch its notes | a657f59e |
| E39 | Observed | Share of analysis variants with the same sign: E02 1.0 (216 variants), E47 1.0 (72), E50 0.667 (72, labelled mixed: in 24 of the variants that keep the codes without a difference, the estimate is exactly 0, and none of the 72 variants has a two-sided p below 0.05; the registered one-sided t test is not among them); E10 and E17 get no label because their estimate is zero | none set (descriptive) | Only 5 of 17 contrasts reached this check, against 8 expected; only three have a label; E02 has no negative difference, so its 1.0 was certain. Same sign says nothing about validity. Folder E39-r3 (items 52 and 54) | 7a340354 |
| E41 | Observed | Of 898 declared metric relations, 817 held, **8 were violated and 73 were not checked** (817 of the 825 checked, 0.990; 0.910 of all declared). 7 engine components also fail the transposition relation; this was read from the stored tables of the program's own tests (a test keeps them equal to computed ones), not measured in the run | **not met** | 113 of the 817 compared a song with itself, because respelling does not change a score; without them 704 of 712 held (0.989). The planned part on 24 songs x 3 seeds was not run, because the command takes no song. Velocity scaling is not in the registered list of relations; 114 of the 898 relations and 6 of the 8 violations come from it. Without it 713 of 715 checked relations held and 2 were violated, so the criterion is still not met. The 73 are all 44 relations on section order (no generated case could be reordered) and 29 relations of four metrics that never had a value. 1,000 generated cases per relation for the metrics, in 3/4 and 4/4 only, fewer where a relation did not apply (detectable rate up to 0.27); the seven engine failures rest on 2 cases each; the accent-alignment cell was known to be wrong before the run | bc006166 |
| E42 | Product test | The offline parser agreed with the original fields on 0.971 of 240 paraphrases in 24 clusters, 95% interval 0.929 to 1.0; metre 0.971, the other four fields 1.0 | met (lower end at least 0.90) | Agreement between two texts, not correct reading: all stated targets among the five fields matched the brief in only 67 of 240 pairs, a stated length was never found (160 pairs), and a metre other than 4/4 written in words was never read (57 of 57 such texts became 4/4; 50 of them count as agreement, because the original was misread too). The parser gives 20 bars and 4 sections for every text, so the 1.0 for length and section count says nothing. Project-written paraphrases only, with three kinds of change: other words for the same thing (224 of the 240), an added opening sentence (87) and the passive voice (19, from 6 briefs). Three other registered kinds (function words, word order, verb to noun) were not used | 045361f1 |
| E48 | Product test | The claim checker caught 200 of 200 wrong or unsupported statements and flagged 0 of 200 supported ones; 200 of 200 uncheckable ones were marked so | met | Template statements only. It wrongly called 377 of 709 sentences of the rule-based critic contradicted: each of the 377 equals a recorded finding of that critic in metric, value and bars (checked after the run; two of the 24 critic reports stop at the limit of 64 findings). The checker drops a finding's bars and compares with the first finding for the metric, so it also passes a right value with a wrong bar in the same section; the test statements never held two findings for one metric and section. Between seeds, the critic began or stopped naming a place in 512 of 33,951 comparisons although the value at that place had not changed (11 of 24 songs); the registration lists such changes as a contrary result without a number. The stored-critique part was not run (missing module) | cad3f5d3 |
| E49 | Observed | 0 crashes and 0 timeouts (only cases over 10 s count; the registered limit was 2 s) in 40,010 cases (rule-of-three upper bound 0.000075), but **4 sentences the grammar allows were rejected by the parser** | **not met** | Of 80,000 cases registered over four arms, 40,010 are counted. Wrong texts were tested much less than planned: 2,110 of 20,000, because the tool fixes its own mix. The four rejected sentences come from the third arm (20,010 texts), which ran but is not in the 40,010. The tool does not shrink failing inputs and did not save the four texts. Written again on 2026-12-23, all four set one parameter twice, which the language description forbids: the parser is right, and our machine-readable grammar lacks the rule. The narrowing of C01-R2 stays as registered; some seeds were used in development (item 26) | 2c84a74a |
| E60 | Product test | 40 of 40 stale but non-conflicting edits were refused, as designed; 40 of 40 control commits were accepted | none set | 120 cases in sequence in 8 workspaces | b06b736a |
| E64 | Observed | **39 registry metrics moved under a control that should not move them**, on at least one of 24 songs (240 cells: each song under the control and nine other conditions; these are not the 39 metrics that `analyze` reported on the pinned build, Section 3.7); 29 metrics, 3 of them among the 39, also changed through format loss | **not met** | All 206 moves came from the first export of a plan to MIDI, in 10 of the 24 songs; saving a MIDI file again gave the same bytes in 24 of 24 songs, so nothing could move there; saving a project again moved nothing. In 9 of the 10 the imported file was scored on a different set of melody tracks, because the file did not keep track roles. A later check (`e64-cause-check.md`, 2026-12-22, newer build) kept the roles in the file: none of the 39 moved in the 22 songs without overlapping notes of one pitch, although its own pass rule failed on two other metrics. On four of the songs, a later build gave the file's values exactly once roles, theme tags and overlapping notes were changed in the plan as the export changes them (`lifting-the-e64-marks.md`) | 3d1f30a5 |
| E65 | Product test | 0 silent genre-preset fallbacks (swapped engines were not counted) in 1,344 cells (56 presets x 24 briefs) | met | The registered count could not differ from 0: the program sets its notice by the same comparison that the check uses. What the records do show: the preset named as used was the one asked for in 1,368 of 1,368 cells. No unknown preset was tried. Adherence passed in only 87 of 1,368 cells, all in five of 57 presets: in 1,268 cells the program kept the sections of its genre plan and gave a warning, because the plan's tracks name them; tempo was never wrong, and the chord check gave no verdict in any cell. One seed per cell; the registration text says 23 presets | f189a448 |

*Consequences fixed before the runs.* E41: the eight violating pairs are six metrics under velocity scaling
(`rhythm.accent_alignment`, `rhythm.metric_accent_alignment`, `expression.dynamic_arc_fit`,
`groove.accent_agreement`, `expressive.velocity_contour_correlation`, `expressive.accent_consistency`) and two under
a whole-bar shift (`melody.phrase_development`, `seam.density_step`). The seven components are
`bi_contrary_to_lead`, `ii_guitar_voicing`, `ii_string_divisi`, `riser_build`, `sa_beat_accents`,
`vl_register_aware` and `xenakis_sieve`. Reasons C13-R1 (what each metric measures) and C20-R2
(swapping one component at a time) are narrowed to the metrics and engines whose relations hold. E49: reason C01-R2 is narrowed until the parser is fixed and measured
again under a new entry. E64: the 39 metrics are marked invalid until fixed; technical report Section
7.1 names them.

*E15* carries an interpretation guard: guard check computed: no; agrees: not applicable; no direction reading. *E44*
did not run of record. Beside it stands E44-r2-analysis (item 49): analysis-only rerun at the same 900 s bound timed
out (rc=124) with no build load; no output. It enters no Holm computation and is not rerun (rulings §79, §87).
*E39*: an earlier attempt, E39-r2, ran the entry's dependencies as sub-runs and was stopped before any sealed entry
started; none of its sub-runs is cited or counted (rulings §94-§96). Eleven check entries (E01, E07, E11, E34, E36,
E41, E48, E49, E60, E64, E65) carry the runner's outcome "self-check failed", because the runner asked for an
interval that a count has no use for; research ruled that their results stand (rulings §173).

**Slot E. Registered contrasts.** The 17 entries registered as primaries, each with one raw p. Results against or
without support for the registered direction stand beside the others: E59 went against its criterion; E10 and E17
could not show a difference, because only 3 and 0 of 24 songs differed; E03 missed its dead-zone part; E29 and E31 were not estimable; E32, E43, E52
and E63 were not run. Seven met their criterion: E02, E04, E05, E06, E08, E47 and E50. Most of these are narrow: the caveat
column says what each one reaches (validity review made after the results were known,
`research-review-audit/support-validity-review.md`).
**E50 is narrow:** it meets its criterion and its registered falsifier at the same time, and 80 of its 83 codes could not change (below).

All values are exploratory. "Raw p" is unadjusted and one-sided. The Holm column gives two values: the adjusted p
within the entry's registered claim family, then the adjusted p across all 17 entries, which is used only for the
count below. Both come from the frozen claim table (`family-table.json`, sha256 7b0847ad..., the frozen tool's
unedited output; stored in the results repository under `rc1/round-level/xc12/run-20261212T143352`). Research's own recompute
(`research-review-audit/xc15-holm-recompute.md`) gives the same values. Every family has one member (m = 1) except
C13-R1 (E43 and E59, m = 2). An entry that was not run or not estimable enters Holm with p = 1. Intervals are 95%.
MDE is the minimum detectable effect (80% power). For E05, E06 and E08 it is the true rate that would still be told apart from the limit; for E02 it assumes that every brief differs, and only 14 of 24 did. Labels: exploratory association, except E08's loss count
(observed) and the entries with no estimate (not run / not estimable).

| Entry (family) | Question and main caveat | Estimate [interval] | Effective n; MDE | Raw p | Holm-adjusted p: own family / all 17 | Criterion | sha256 |
|---|---|---|---|---|---|---|---|
| E02 (C02-R1) | Form adherence with the planned sections, minus a flat plan. The flat plan can only score 0, so this asks whether the full plan ever scores above 0: 14 of 24 do. The score reads only how many notes each channel starts in each bar, not pitch or rhythm; the five seeds gave the same score in every song. `FOLLOW HARMONY` is in 22 of the 24 plans and was never removed, so the result says nothing about it. The program's own section check is no substitute for the measure used here: it still passed in 23 of 23 songs after the notes of two sections had been exchanged. Removing the section blocks also changed something they are not meant to control: the note density became more even (0.116, registered margin 0.05). Removing the themes changed four such measures beyond the margin (density balance, instrument coverage, polyphony, rhythm diversity). The registration lists side effects beyond the margin as a contrary result that puts the role of the element in question. So E02 does not show that the section blocks act on form alone. Plans written in an agent session as fixtures, not by the recorded Claude version; project-written briefs and segmentation script; strata S1 and S2 not estimable (item 42) | median shift 0.5 [0.25, 0.5]; mean 0.417 | 24 briefs, 10 with no difference; d 0.55 | 0.000061 | 0.000061 / 0.00079 | met | d4d0cc18 |
| E03 (C16-R1) | Does the measured value follow the set value (rank correlation per song)? The product measures itself. Swing was measured on a test track added to each song (it gave the same values in all 22 songs that are not in 6/8, so these are one measurement, not 22), and velocity on an added drum track in the 7 songs without drums, not on the songs' own tracks | smallest median 0.993 (TENSION) [0.990, 0.997]; density 0.997, energy 0.996, velocity 0.996, swing 1.0. Registered secondary result: TENSION and ENERGY do not act apart on mean note velocity (interaction 1.62 [1.41, 1.93] in coded units, about 6.5 velocity steps between the extremes) | 24 songs per parameter, swing undefined on 2 (the two undefined songs count as 0); d 0.73 | 0.00057 (largest of 5) | 0.00057 / 0.0063 | **not met**: swing had 60 dead zones (share 0.083), where a changed setting changed nothing, all in the two songs in 6/8 | 4f333cf1 |
| E04 (C15-R2) | Planted motif copies found by the motif finder at the shipped threshold (mean recall per song against 0.8). All 28 kinds of planted copy (7 changes, 4 sizes) lie inside the tolerances it declares, so only a program fault could cause a miss; and a finder that misses one of the 7 changes completely would still have met the limit, as the second detector would (574 of 670, none of the 96 inner-voice copies); **it also flags most songs without a planted copy** (below) | recall 670 of 670; with 2 refused plantings as misses 0.997 [0.990, 1.0]. False positives: 102 of 166 unrelated songs, 0.61 [0.52, 0.71]; 146 of 168 engine-made songs, 0.87 [0.77, 0.95] (songs resampled whole) | 24 songs; no variance, so no useful MDE | limit value, written as 0.0 (24 equal song means) | 0.0 (limit) / 0.0 (limit) | met | 18f0dcdb |
| E05 (C05-R2) | Share of invalid plans passed by the checker. 12 named classes of single edits only, each with its own check; they reach 12 of the 33 syntax and meaning error codes; 471 distinct texts. 33 of the 600 refusals came from an internal error, not a validation message | 0 of 600 [0, 0.0064] | 600 items; 0.029 | 4.3e-14 (against 0.05) | 4.3e-14 / 6.5e-13 | met | 61441394 |
| E06 (C07-R3) | Share refused among allowed edits next to a lock. One-note edits beside a region lock only. Scores the decision, not the notes. The check for musical clashes was registered as on but never ran: this build runs it only when two branches are merged, and the run used direct edits and promotions. In a registered side test without locks, 30 of 30 melody notes written for a chord that had since been changed were accepted without a warning, as the registration expected | 0 of 300 (150 command line, 150 MCP) [0, 0.0126] | 300 edits; 0.060 | 1.9e-14 (against 0.10) | 1.9e-14 / 3.0e-13 | met | 75b535a5 |
| E08 (C09-R1) | Accepted revisions lost after a killed process. **595 of the 1,000 histories had a process killed**; in 405 the operation finished first. 203 of the 595 kills came earlier than any kill after which a new version from the same kind of operation was found stored, so many of them probably hit before the write; in 163 the new version was already stored. How many hit the write itself is not known. The stops were planned only in commits and merges; autosave and promotion, also registered, were not tested. No power-cut arm | 0 of 1,000 [0, 0.0038]; 0 of 595 killed [0, 0.0064] | 1,000 histories; 0.0031 | 0.000043 (against 0.01); 0.0025 on the 595, not registered | 0.000043 / 0.0006 | met | 951d8eaa |
| E10 (C13-R3) | Songs where a search raised the composite while adherence fell, minus the same for random search. The composite partly reads the plan and default values | 0.0 [0.0, 0.0] | 24 songs, only 3 with a difference, so the smallest possible p is 0.125; no MDE: 3 differing songs cannot reach 0.05 | 0.125 | 0.125 / 1 | **not met**: the test could not reach 0.05; a result without information, not evidence of no effect; adherence rests on five checks, and 65 of 72 cases met all of them before the search; only one of the five, the key, ever differed between the arms (4 cases). The registered guards made no difference: with and without them all 72 cases gave the same song | 33671abc |
| E17 (C17-R3) | Cadences at section ends, boundary-aware minus current melody engine. One key per song; project cadence checker; transition engine inactive. In 12 of 24 songs no section end had a cadence that could be judged; these count as 0 in both arms | 0.0 [0.0, 0.0] | 24 songs, 0 with a difference; no useful MDE (registered d 0.55 assumes 24 differing songs) | 1.0 | 1 / 1 | **not met**: the arms gave the same value on all 24 songs; 110 of the 120 pairs of files were identical, because 17 of the 24 plans have a written lead theme, so the choice under test hardly had an effect; a benefit at the section ends stays unmeasured, as the registration says for this outcome | 54fdf562 |
| E29 (C06-R1) | Located repair against best-of-N over 12 evaluations | not estimable: 0 of 24 briefs gave a difference, at least 5 needed; 18 met every check at the first try, and 6 failed only the key check, which lies in the plan. The side test of repair on 48 failed cases took its cases from these runs instead of the registered set; all 48 failed that key check (5 briefs), both arms did the same in each, and none was repaired | 24 briefs | 1.0 (p = 1 by rule) | 1 / 1 | not estimable | 01107098 |
| E31 (C18-R2) | Album links with a shared bible | not estimable: the build lacks the registered link detector (`studio album links`); `studio album motif-map` reports declared motifs per track, which is a different measure | 24 album briefs | none (p = 1 by rule) | 1 / 1 | not estimable | 1de460ed |
| E32 (C18-R4) | Album near-duplicate guard; see the three lines below | none of record | - | none (p = 1 by rule) | 1 / 1 | not run (`analysis_error`) | 48cd079c |
| E43 (C13-R1) | - | - | - | none (p = 1 by rule) | 1 / 1 | not run (`holdout_sealed`) | - |
| E47 (C04-R3) | Planted faults located by the critic, minus a random locator. It named the planted place in 213 of 283 pairs (75%), but also in 163 (58%) before the fault was planted; register collisions gained none, and hardly could: that fault moves notes by whole octaves, and the only metric of the critic that counts for it ignores octaves, except where two notes land on the same pitch. The critic still beat the random locator in that class (by 0.113, exploratory), so the comparison with the random locator does not by itself show that the fault was found. Compared with the song before the fault, the critic names the planted places more often in 18 songs and less often in none (exploratory). In 115 of the 283 pairs critic and random locator had to score the same. With the fault removed, the critic still named the place in 161 of the 213 pairs (the simple fact check: 34 of 97). The registration says that a critic that "keeps flagging fixed ones" narrows C04-R3, without a number; that narrowing is applied (below). Five of the 288 planned pairs were skipped because the song had no place where that fault could be planted. Deterministic checker, not a model; 2 of 288 pairs seen before (item 31) | 0.102 [0.067, 0.144] | 24 songs x 12 pairs; 0.062 | 0.00014 | 0.00014 / 0.0017 | met | d0b212c5 |
| E50 (C05-R3) | One-turn repair (no error left) with a hint, minus location only. Mechanical repairer on a mock, not a model | 0.036 [0.0, 0.084], mean over 83 codes (the run's own interval, [0.0, 0.107], is for the mean over items, 0.047) | 83 error codes (1,308 items per arm, of 2,075 tried at 25 per code; the other 767 gave another error first, or none, once the example stood in a song, so 31 of the 83 codes rest on one item); d about 0.28 (registered 0.51 for n = 25) | 0.0416 (0.04162065; close to 0.05); exact sign test 0.125, not the registered test | 0.0416 / 0.416 | met, **and the registered falsifier is met too**: the interval includes 0. 3 of 83 codes changed, the only three with a hint that the repairer can use; E39 labels the sign mixed | 80fcf3c5 |
| E52 (C01-R4) | Key estimate accuracy on clear passages | none: 10 clusters, at least 12 needed | - | none (p = 1 by rule) | 1 / 1 | not run (`method_not_validated`) | 94e056d3 |
| E59 (C13-R1) | Does the weight-profile composite rank the songs above trivial patterns, after MIDI re-import? 4 metrics not estimable after import, so items can be scored on different weights. Motif recurrence and stepwise ratio, two metrics of the composite, are among the 39 marked by E64: in an imported file the program infers which part is the melody. The 72 controls are 24 lengths at 3 seeds (for the chord and the arpeggio pattern only 46 different files each) but were resampled as if independent, so the random-notes interval may be off | ranking score (AUC): chord pattern 0.0 [0, 0]; arpeggio 0.0 [0, 0]; random notes 0.869 [0.740, 0.975], uneven over the genres: 1.00 in six, 0.48 in rock and 0.56 in jazz (three songs each, exploratory) | 24 songs, 72 controls per generator; 0.9 as written | 1.0 (largest of 3) | 1 / 1 | **not met**: chord and arpeggio patterns scored above all 24 songs. Computed later on the 7 metrics that every item has (2026-12-23, exploratory): 0.167, 0.366 and 0.982, so both patterns still win more often than they lose | 31b0218d |
| E63 (C01-R3) | - | - | - | none (p = 1 by rule) | 1 / 1 | not run (`holdout_sealed`) | - |

*Guards.* E10 and E59 carry interpretation guards fixed before the runs. For both: guard check computed: no; agrees:
not applicable; no direction reading beyond the registered criterion. E17's check with the second cadence option off
was not computed either.

*E04 (reason C15-R2): high recall, poor selectivity* (rulings §184). Recall and false positives belong together. The
motif finder found every planted copy that could be made, and it also flagged most songs that hold none. At the
shipped threshold, a hit does not tell a planted recurrence from chance repetition; the score itself separates them
in part (ROC AUC 0.81 [0.74, 0.87]). The source of model-written songs was missing, so no false-positive rate is
given for them. Two other detectors ran beside it. The development detector found 0 of 96 copies planted in an inner
voice. The originality screen also scored 670 of 670, but by construction: it compares each planted song with its
whole source, so it has no measured miss rate.

*E50 (reason C05-R3): both registered rules are met* (rulings §181). The criterion holds: the Holm input is below
0.05 and the difference is above 0. The falsifier holds as well: the interval includes 0, and giving a ready-made
fix is not distinguished from giving a hint (difference 0.013 [0.0, 0.038], raw p 0.15, exact sign test 0.25, 2 of
83 codes; the run's own interval is [0.0, 0.063]). The registration did not say which rule governs. Hints raised
repair for 3 of 83 error codes, each from 0 to 1.0 (`mgl.arr.unknown_instrument`, `mgl.sem.unknown_engine`,
`mgl.sem.unknown_reference`); the other 80 did not change, and could not: the repairer uses a hint only when it reads "did you mean X?", and none of their items had such a hint (counted in the recorded calls on 2026-12-23). The hint arm also gets the message text, which this repair needs and the location arm does not get. The measure is also narrower than registered: it records
that no error remains, not that the rest of the plan stayed unchanged. A count in the recorded calls (2026-12-23) shows that this does not affect the comparison: the hint changed the reply in 61 items, each time to exactly the text with the proposed fix, and in the other 1,247 items both arms returned the same text. So this paper says only this: for a
mechanical repairer, a hint that names the nearest valid name repaired three kinds of unknown-name error that the
location alone did not. It is not evidence that hints or fixes help repair in general, nor about a language model.
The registered t test gives p 0.0416. An exact sign test on the three codes that changed gives 0.125, so the p value
depends on the test; the registered value is the one that counts. The two intervals for E50 were recomputed for the
mean over codes, and the recorded ones were for the mean over items (rulings §190). E50 is not one of the reasons
counted below.

*Narrowing after E59 (reason C13-R1), as fixed before the runs.* C13-R1 says that each metric measures a selected
construct and none stands for overall quality. In E59 the weight-profile composite placed two trivial generators
above real songs, so, as the registration requires, the composite is removed from quality wording in this paper: no
sentence uses it as evidence that a piece is good, better or musical, and the paper does not say that it separates
songs from trivial patterns. This narrowing applies the registered rule. It is not a direction reading, because the
guard's check (the same scores on one common set of weights) was not computed. Together with E41, C13-R1 is also
limited to the metrics whose declared relations hold. E43, the other member of the family, was not run.

*Count of newly backed reasons.* The preregistration sets a threshold of six reasons newly backed, counted with Holm
across all 17 primaries (`paper/v2/decision-rules.md` rule RL-1). The registered count is six: C02-R1, C04-R3,
C05-R2, C07-R3, C09-R1 and C15-R2. That meets the threshold exactly, by its main tests alone: E02 (C02-R1) and E47 (C04-R3) also gave results that their registrations list as contrary (Section 8.2, item 20). The results are exploratory, the count has no
margin, and most of the six are narrow (rulings §184). The frozen claim table gives the same count. Seven reasons
hold in their own family. Six of them also hold across all 17 tests, which is the preregistered count. The seventh,
C05-R3 (E50), does not (0.0416 against 0.416), and its registered falsifier was met as well; it is not counted. For
C05-R3 only the narrow statement under E50 above is made. E03 (C16-R1) has the registered outcome `null`, because of its dead zones, and is not newly
backed (rulings §178). The count is used here only, never in a single entry's row.

*E32 in three lines; none replaces another* (item 46; rulings §25, §29). (1) The run of record on the frozen build,
E32-r2: not run (`analysis_error`), and part 2 was declared not run before the freeze (item 29). (2) A
corrected-build re-analysis of the same records (E32-r3-analysis, `envelope.json` sha256 `abc30fde...`), a disclosed
deviation and not a frozen-build result: mean recall per song 0.496 [0.282, 0.710] against the registered 0.8, raw p
0.9963 (exploratory, unadjusted), n 24 songs, MDE 0.264, upper end of the false-flag rate 0.064. The registered
criterion is not met. In one of the two folds the fitted threshold was "flag nothing". (3) A later exploratory rerun
after the album-route fix has not run; it is a backlog item (Section 10.2, item 6). E32's conclusion rests on line 1.

Secondary results are adjusted by Benjamini-Hochberg within each entry and stay exploratory; none is used here. The
registration text names Holm for secondary results and the frozen registry names Benjamini-Hochberg; the registry
was followed (rulings §190). Registered outcome categories and grades are in technical report Section 7.2 only.

**Slot F. Re-analyses of recorded X8 units.** E56, E57 and E58 gave no result. Each needed 14 recorded source files
that were lost on 2026-12-07 (items 23 and 42), and the frozen build had no route to the regenerated corpus, so each
entry is not estimable as a whole. No cell was made up in their place and no figure is reported. The share of
claude-tools cells that called a tool, planned as a description beside E56, is not reported either. Result files:
E56 `33b6fbf4`, E57 `40bf0487`, E58 `10d66f77`.

**Slot G. Paid supplement and RP-031.** Arms A+B, D and C as run under items 32-35;
cost per arm; failures. Exploratory; RP-031 has no significance test by its protocol. The three tests below are those registered in the paid supplement. The RR replication supplement
(items 45 and 47) and the MIDI-lane studies are not part of this slot; they are in Section 6.4. RR lines: Slot K
only (Section 6.4). Cost is billed USD from the wire logs, with booked but not billed USD beside it. The unexplained part of the ledger gap
(Section 8.3, item 23) is stated beside every cost total, never as zero.

*Method of Slot G, fixed on 2026-12-12 before any adherence value was seen* (rulings §182). Known at that time was
only which cells have a valid plan. Briefs with at least one valid plan: arm A 13, arm B 0, arm C 28 and arm D 23 of
30.

- *Attributes scored.* The registered outcome names two rules that disagree: score only what the brief's text states
  (the E63 rule), and require at least three verdicts, which would also count the tempo and genre hints. The primary
  value uses the E63 rule in the frozen scorer. So 7 briefs have one scored attribute, 21 have two and 2 have three.
  A descriptive row, with no test, adds the tempo hint (within 0.5 BPM) and scores the key as one attribute. Genre
  has no frozen scorer and is not scored.
- *Arm C's plan* is the one plan text that its route kept. It does not hold the role edits. The comparison therefore
  measures arm C's planning step, not the route with several roles. The route's final song is a sensitivity row.
- *Partly realised plans.* A plan that gives a song at only 1 to 4 of the 5 engine seeds is a failed cell: 0 when
  every cell counts, dropped in the per-protocol row. Each one is listed.
- *Missing cell.* R-1 brief P022, sample 2, is operational missingness: R-1 has 89 failures and 1 exclusion.
- *Engine seeds.* All arms are realised at engine seeds 1-5. Arm R runs at seed 1 only, as registered. Seeds 6-10
  are not registered and are not run.
- *Zero differences* are dropped by the frozen test; the number dropped is reported beside each p.
- *Direction.* The registration says one-sided but names no direction. "C greater" was ruled on 2026-12-09, after the first six briefs had shown which
  plans were accepted and before any adherence value. The two-sided p values are 0.0006 (C against A) and 0.2344 (C against D).
- *Plan ranking in R-5* has already run and is not repeated.

*Results, filled on 2026-12-12* (full tables: `paper/v2/rp031-report-v2.md`).

| Arm | Briefs with a value | Median adherence, all 30 briefs | Median, briefs with a value | Range | Median cost per brief, USD |
|---|---|---|---|---|---|
| A, one plan, at most one repair call | 13 | 0.000 | 1.000 | 0.000 to 1.000 | 0.121 |
| B, tool loop | 0 | 0.000 | not estimable | 0.000 to 0.000 | 0.098 |
| C, role route (plan only) | 28 | 1.000 | 1.000 | 0.000 to 1.000 | 0.579 |
| D, first ranked of ten plans | 23 | 1.000 | 1.000 | 0.000 to 1.000 | 0.682 |
| R, offline engine, no model (context) | 30 | 1.000 | 1.000 | 0.000 to 1.000 | 0 |

A failed cell counts 0 in the column for all 30 briefs. Over all 30 briefs the median adherence was 0.000 for arm A, 0.000 for arm B, 1.000 for arm C and 1.000 for arm D, with failed cells
counted 0. Among the cells that gave a song at all five seeds it was 1.000 (13 cells), 1.000 (28) and 1.000 (23). These
groups hold different briefs, so their medians are not compared. Arm R, the offline engine with no model, had a median of 1.000 at one seed. It is context only and part of no analysis.
The final songs of arm C's route had the same median as its plans (1.000). This does not show that the edits changed nothing.

**C against A (one plan, at most one repair call).** *Exploratory association.* Counting every brief, adherence was higher for arm C's plans than for arm A's
(Hodges-Lehmann shift 0.500, 95% bootstrap interval 0.100 to 0.500; one-sided exact Wilcoxon W+ = 157, raw p = 0.0003, Holm-adjusted p = 0.0006, m = 3; 30 briefs, of which 12 had no difference; the test drops them, the shift keeps them). Arm A had no accepted plan in 17 of 30 briefs and arm C in 2. After the five engine seeds, 17 cells of arm A
and 2 of arm C count as failed. In the 11 briefs where both arms have a value, the shift was 0.000 (95% interval 0.000
to 0.000; raw p = 1.0000, a sensitivity row outside the Holm family). Where both arms have a value, arm C's shift was not above 0. The difference
over all briefs therefore comes from failed cells. Closer following could hardly have shown: 84 of the 90 values from accepted plans in arms A, C, C2 and D are 0 or 1. **The arms also got different instructions.** All arms got the same language reference (7,376 characters), but the rules before it were 786 characters long in arms A, B and D and 2,267 in arm C. Arm C's rules told the model not to use `FOLLOW` and `DEVELOPMENT`; by their error messages, 14 of arm A's 17 failed cells ended on `FOLLOW HARMONY` or on a harmony name that the plan does not define. So the higher share of accepted plans may come from our wording and not from the route.
Post hoc and descriptive: arm C scored higher in 16 briefs, lower in 2 and the same in 12, and in all 16 arm A had no accepted plan.

**C against D (the highest ranked of ten plans, designed to match arm C's median cost).** *Exploratory association.* Counting every brief, the test did not show higher adherence for arm C's plans than for the plan ranked first of
ten in arm D (Hodges-Lehmann shift 0.000, 95% bootstrap interval 0.000 to 0.500; one-sided exact Wilcoxon W+ = 40.5, raw p = 0.1172, Holm-adjusted p = 0.1172, m = 3; 30 briefs, of which 20 had no difference; the test drops them, the shift keeps them). This does not show that the arms are equal. For 30 briefs the detectable standardised shift was about 0.48 (80% power, one-sided alpha 0.05 before the Holm step).
That figure depends only on the number of briefs. Only 10 briefs had a difference, so the test was less sensitive than it suggests: with 10 differing briefs the detectable shift is about 0.90, and at 0.48 the power is 0.36.
The measured median cost per brief was 0.579 USD for arm C and 0.682 USD for arm D, so the match is approximate. Arm C's
cost includes role comments that are not part of its plan. The six cells of arms C and C2 that stopped at the plan step cost 0.131 to 0.192 USD,
so for the plan alone arm D probably spent several times more than arm C. This is an inference from six failed cells, not a measurement. Arm D's plans had no repair call; arms A and C could use one. Arm D had arm A's instructions, not arm C's.
The ranking chose among accepted plans only: 9 briefs had one such plan and 14 had two or more. Arm D had no accepted plan among ten in 7 of 30 briefs and arm C none in 2.
After the five engine seeds, 7 cells of arm D and 2 of arm C count as failed. In the 22 briefs where both arms
have a value, the shift was 0.000 (95% interval 0.000 to 0.000; raw p = 0.9375, a sensitivity row outside the Holm family).
Post hoc and descriptive: arm C scored higher in 7 briefs, lower in 3 and the same in 20. In 6 of the 7, arm D had no accepted plan. In the 3, some or all of
arm C's songs were read as the major key three semitones above the named tonic, which can be an error of the key estimate or of the plan.
The p rests on few cells: if one more arm D value were 0, the raw p would lie between 0.049 and 0.090, depending on the brief.

**C against B (tool loop, at most two tool turns).** *Exploratory association.* Counting every brief, adherence was higher for arm C's plans than for arm B (Hodges-Lehmann shift 1.000, 95% bootstrap interval 0.600 to 1.000; one-sided exact Wilcoxon W+ = 351, raw p < 0.0001, Holm-adjusted p < 0.0001, m = 3; 30 briefs, of which 4 had no difference; the test drops them, the shift keeps them). Arm B gave no accepted plan in any of
its 30 cells, because each one stopped at the registered limit of two tool turns. Every arm B value is therefore 0, and the
result shows only that arm B failed at that limit. It is no evidence against tools in general. There is no per-protocol row, because arm B has no value (rulings §20.7).

Adding the tempo hint and scoring the key as one attribute does not change the order of the
medians of arms A to D (arm R falls from 1.000 to 0.500). No test was run on that row. No scored song had an undefined key, so counting such keys as not met
changes nothing.

In a second sample of arm C, run after all other arms, the median change per brief was 0.000 (range -1.000 to 1.000), and 4 of 30 briefs had a
valid plan in only one of the two samples. A median change of 0 does not mean that the samples agree; the range and the 4 briefs show how much they differ.

Over four samples of arm A, the adherence of one brief varied by a median range of 1.000 (SD 0.500). In 23 of 30 briefs some samples gave a
valid plan and others did not, and a failed sample counts 0. So the spread includes whether a plan was accepted
at all. One sample per brief is a noisy measure of an arm.

*Supplement blocks R-1 to R-6 (descriptive only; no test, and never joined with the arms above).* Adherence as above; in R-5 the plan is the one
ranked first in that line's own stored ranking.

| Block | Cells | With a value | Median, all cells (a failed cell is 0) | Median, cells with a value | Range, cells with a value | Cells at 1 |
|---|---|---|---|---|---|---|
| R-1, arm B, samples 2 to 4 | 89 (1 more excluded) | 0 | 0.000 | none | none | 0 |
| R-2, arm A, low effort | 30 | 6 | 0.000 | 1.000 | 0.600 to 1.000 | 5 |
| R-2, arm A, high effort | 30 | 17 | 0.500 | 1.000 | 0.000 to 1.000 | 15 |
| R-3, arm C, sample 3 | 30 | 29 | 1.000 | 1.000 | 0.000 to 1.000 | 24 |
| R-4, arm C, low effort | 30 | 19 | 1.000 | 1.000 | 1.000 to 1.000 | 19 |
| R-4, arm C, high effort | 30 | 30 | 1.000 | 1.000 | 0.000 to 1.000 | 24 |
| R-5, arm D, second draw | 30 | 20 | 1.000 | 1.000 | 1.000 to 1.000 | 20 |
| R-6, arm C, sample 4, P001 to P015 | 15 | 14 | 1.000 | 1.000 | 0.400 to 1.000 | 13 |

The cells with a value hold different briefs in each row, so the rows are not compared. Over three samples of arm C the adherence of one brief had a
median range of 0.000, but in 9 of 30 briefs the samples differed, by up to 1.000. Over arm D's two draws they differed in 11 of 30 briefs. In R-2
and R-4 the low and high effort cells ran after the medium cells, so a change at the provider over those hours cannot be told apart from an
effect of effort (next paragraph). Sources: `research-review-audit/rp-paid-items.md` Section 2.

**Limits of all three comparisons.** These results are exploratory, and the Holm correction does not make them confirmatory. In RP-031 arm C ran after arms A, B and D
in every block, and the repeat samples C2 and var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium
cells. A change at the provider over those hours cannot be told apart from a difference between arms. Arm C's value comes from the
plan its route kept, so the comparison measures arm C's planning step, not the route with several roles. Each brief has few
scored attributes: one in 7 briefs, two in 21 and three in 2. In every scored song, tonic and mode got the same verdict, because both come from one key estimate. On other songs this estimate often named another key than the asked one; whether the estimate or the song was at fault was not decided (Section 7.2).
So in 28 of the 30 briefs the score is in effect one check, whether the song is in the named key. The estimate is only ever major or minor.
For the one mixolydian brief (P021, D mixolydian) the rule counts G major as right, because it has the same notes, and D major as wrong; every scored RP-031 song of that brief was read as D major and got 1/3. A failed cell counts 0, so a difference can come from how many
plans were accepted as well as from how well the songs follow the brief. Adherence checks the key, mode and metre that the brief names against the song.
It does not measure musical quality, and nobody listened to the songs for it.

**Slot H. Not run or not estimable.** 17 of the 42 entries have no result: 7 not run and 10 not estimable. None of
them is counted as zero, as a pass or as "no effect".

| Entry | Status | Reason | Source |
|---|---|---|---|
| E15 | not run | Attempted four times. The two full attempts completed every step, but the evidence bundle was too large for the archive format the frozen tool writes, so no result file exists. The engineering load during the last attempt did not cause it | items 65, 69; folders E15-r3, E15-r4 |
| E26 | not run | Never started: the registered reproduction check needs live sub-runs over a set that includes sealed entries. Nothing follows from it about reproduction | item 54; rulings §97, §98 |
| E32 | not run | The analysis step stopped on a value it could not write (`analysis_error`); part 2 was declared not run before the freeze | items 29, 46; result `48cd079c` |
| E43 | not run | `holdout_sealed`, declared before the runs | OD-R8-1 |
| E44 | not run | The analysis step reached its 900 s limit after all 481 recorded calls had finished (`analysis_error`); the one permitted rerun timed out as well. Final | item 49; rulings §79; result `765a83c4` |
| E52 | not run | The registered validity guard found 10 clusters and the method needs at least 12. A design fault: the plan never had enough clusters | item 67; result `94e056d3` |
| E63 | not run | `holdout_sealed`, declared before the runs | OD-R8-1 |
| E13, E56, E57, E58 | not estimable | 14 recorded source files are missing; whole entry | items 23, 42; results `c9aa16df`, `33b6fbf4`, `40bf0487`, `10d66f77` |
| E14 | not estimable | 21 of 21 cells not observed: the build has no setting for the policy under test | result `b31bd475` |
| E29 | not estimable | 0 of 24 briefs gave a difference; at least 5 were needed | result `01107098` |
| E31 | not estimable | The registered link detector is not in the build | result `1de460ed` |
| E35 | not estimable | Incomplete census: `song.propose_change` was not tested on the in-app path. For the other 96 of 97 tools (26,400 inputs on the two paths, 20,547 of them invalid) no invalid input was accepted (described only; what counts as invalid was decided by a second checker built into the same program, not by the separate Python one that was registered) | result `c100dc4e` |
| E46 | not estimable | Void by its own rule: stages of the timing benchmark failed, all on projects with 16 melodic tracks, one more than the product allows, so no slope was fitted | result `f565fd60` |
| E51 | not estimable | The control that should fail fell inside the passing range on all 9 rules, so agreement with it says nothing. Cause found on 2026-12-22: the analysis counted none of the 240 passages per rule built to catch false alarms (Section 8.2). Of the 72 song versions for the comparison on whole songs, the program refused 57 (27 not in 4/4, 30 with overlapping notes in one voice), so that part rests on 5 of 24 songs | result `11c76f3a` |

*Parts of entries with no result.* The recorded-corpus parts of E02 (strata S1 and S2), E04 (regenerated negative
source), E07, E29 and E59 are not estimable, and E48's stored-critique part was not run (item 42). E41's part on the 24 songs was not run either. In E31, arms B
and C are identical by construction, so the comparison of a shared bible with independent songs cannot be made.
E31's order percentile and relation checks for arm A and its diversity check have no source, also where the summary
file writes 0. The second cadence option of E17 and the checks behind the guards of E10 and E59 were not computed. A
part not run is not counted as an exclusion unless registered as one.

### 6.3 Disclosures

**Table 11.** Disclosures to report beside the RC1 slots (short summaries; `deviations.md` keeps the full text and approvals).
Item 43's number was reserved in item 44, so the file order is 42, 44, 45, 43, 46; the table follows the item numbers. Item 24
(the funding source of item 23's reruns) is cited by no entry and has no row. Words used in the table: a *lane* is a series of runs with its own order and spending rules; *key 1* to *key 5* are the
project's five provider keys; the *frozen ring* is the lane that ran the frozen build; *room* is the money left under a cap:

| Item | What must be said | Beside |
|---|---|---|
| 22 | X8's analysis script was written after its run, and some X8 items are post hoc; E56-E58 re-analyse X8 units, so this item applies to their X8 side | E56, E57, E58 |
| 23 | The recorded corpus was regenerated after the original files were lost (X38): a new sample from a later build, not a restore, and not pooled with the original record | E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59 |
| 25 | X38 Phase B: the files of an accidental partial MG-375 run are kept apart and not used; the regenerated claude-tools arm covers seed 7 only | E13, E56, E57, E58 |
| 26 | The move of the analyses from Python to C++ was compared old against new on development, synthetic, planted and intermediate inputs only; open comparisons are deviations for E04, E07, E13, E15, E17, E32, E44, E49, E50, E51, E56, E57 and E58 | each named entry |
| 27 | E32: the album near-duplicate guard was once run by hand on registered song main-01 with five planted copy types; no statistic computed | E32 |
| 28 | E04: from 2026-12-06 a product test planted one registered positive (main-01, transposed, registered seed) and checked its detection on every test run; one of 672 positives seen as pass or fail | E04 |
| 29 | E32 part 2 declared not run before the freeze; its secondaries are declared not estimable, not exclusions | E32; SLOT H |
| 30 | E31 and E32: the album loop ran 30 times on registered brief clean-4 during development; only exit codes were seen | E31, E32 |
| 31 | E47: a core test scored 2 of 288 registered pairs; its logs were left unread | E47 |
| 32 | Paid requests use a 600 s timeout; an unanswered request fails and is never resent | SLOT G |
| 33 | Stage 2's n uses the share balance less a 1.00 USD margin, capped at 30; it can only lower n | SLOT G |
| 34 | Arm C admitted on measured cost, not the per-cell worst case; results exploratory | SLOT G |
| 35 | RP-031 and the paid supplement: the model was pinned by id (`claude-opus-5-5`, the newest Opus in the official model list on 2026-12-09) at the preflight and on every paid command line, with a per-line check that every requested and served model id equals the pin, instead of a live `connect` selection; results exploratory | SLOT G |
| 36 | RC1 exploratory supplement: owner-approved extra paid cells beyond the registered RP-031 and paid-supplement plans, fixed before any call; reported apart from the registered cells and never pooled into a registered estimate | SLOT G |
| 37 | MIDI lane (owner-directed): research-share room left after the RC1 exploratory supplement (item 36) and the 100 USD reserve go to MIDI-lane batches; the reserve is spent only through a separate, labelled unfrozen build (one change: the reserve share selectable and capped at 100 USD; own folder and sha256 manifest outside the frozen binary folder); no RC1 stage, supplement block or offline entry uses it, and every RC1 line records a binary sha256 matching the frozen manifest; not evidence, not RC1, not pooled | Section 6.4 |
| 38 | Reproduction, Track A redefined (owner-approved): a Linux build of the frozen commit (GCC or Clang preset, no patch) on the evidence PC under WSL2 re-derives the RC1 offline results from the saved inputs and stored outputs with zero paid calls, under tolerances fixed before any output; a same-host, cross-platform recomputation, never called an independent-host reproduction; adds no RC1 estimate | Reproducibility statement (planned reproduction order); SLOT I's sentence on which reproduction steps ran |
| 39 | Reproduction, A-ind (owner-approved): the owner's Mac (macOS arm64), a separate computer, builds the frozen commit with no patch and re-derives the RC1 offline results with zero paid calls; labelled "independent host, cross-platform, same project team", not an independent-group reproduction; floating-point values compared under cross-architecture tolerances fixed before any output, counts, ids, labels, categories, signs and decisions exactly; a build that needs a patch makes the leg "not reproduced (platform patch needed)"; adds no RC1 estimate | Reproducibility statement (planned reproduction order); SLOT I's sentence on which reproduction steps ran |
| 40 | Reproduction order Windows, then Linux, then macOS (owner-approved; changed by item 70, which puts the Linux step first): step W, a same-host recomputation with the frozen binaries requiring exact equality, comes first, is reported as a repeatability check and never as an independent reproduction, and is reviewed by research before the Linux leg starts; it replaces the earlier "Windows recompute check (diagnostic)" label; adds no RC1 estimate | Reproducibility statement (planned reproduction order); SLOT I's sentence on which reproduction steps ran |
| 41 | The next engineering round may merge into the main branch, and gating may resume, once RP-031 stage 2, supplement blocks R-1 to R-6 and all 40 RC1 offline entries are recorded and research rules in writing that the last evidence line has ended, while the MIDI lane (item 37) still runs (owner-approved); no engineering build or gate writes into the frozen binary folder or runs in the quiet window, and reproduction (items 38-40) uses only the frozen commit, its binaries and the stored outputs, never the main branch; no evidence input changes. On 2026-12-10 the owner moved the start forward: consolidation into main and its gates run beside the paid runs, outside the quiet windows and never on the frozen binary folder (owner amendment in `CLAUDE.md`, about 13:20 EST; Section 8.3, item 4) | Reproducibility statement |
| 42 | The recorded-corpus entries ran as frozen, with no route to the regenerated corpus (item 23); their recorded-corpus parts are reported with the coverage table | E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59 |
| 43 | T2: a later MIDI-lane exploratory study on the unfrozen reserve build 8555d5e46; not evidence, not RC1, not pooled | Section 6.4 |
| 44 | T1b: a later MIDI-lane exploratory study on the frozen bench (tool iterations 6 against 12); not evidence, not RC1, not pooled | Section 6.4 |
| 45 | RR: a post-RC1 replication supplement on the frozen bench and the tuning briefs; exploratory, not RC1 entries, not pooled into any registered analysis; its A, B, C and D lines are post-RC1 samples, reported only in Slot K, never added to Slot G's arm rows or to item 36's supplement rows, and never pooled with either | Section 6.4; SLOT K |
| 46 | E32: the analysis step re-run on E32-r2's records with a corrected analysis build (non-finite values written as null, nothing else changed); reported beside the frozen record, not as a frozen-build result | E32; SLOT E |
| 47 | RR-1 (item 45) runs as two lines in order, RR-1a (seed 31) then RR-1b (seed 32), because the frozen build's dry-run gate refused the registered whole-bench line before any send (its worst case exceeded the research share's room); same cells, pairs, estimand, analysis and 150.00 USD cap; the protocol file is not edited; exploratory, not RC1, not pooled | Section 6.4 |
| 48 | Protocol O: the frozen-build MIDI batch M3 (20 briefs x seeds 4-5) (F) against one copied optimised build 65bcd68d7 (O) on 40 pairs, with an O-min arm whose roles are offered no tools ("exploratory tools-off pilot on development briefs", never pooled with O against F), then production batches; fixed before the first send; own ledger, key 5 only, hard cap 300.00 USD, run beside the frozen lines under its own lock, never in the quiet window (contention disclosed as a limitation, Section 8.2, item 23); not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 49 | E44: the analysis step alone, which reached the runner's 900 s bound in the run of record, re-run unchanged on a hash-checked copy of E44-r2's recorded calls with the frozen tool copied out, the identical command and the identical 900 s bound; no studio call, no spend; reported apart as exploratory, beside the frozen record and never in its place; one run only; a longer bound would be a new deviation, and no second rerun is made (rulings §79) | E44; SLOT D |
| 50 | T1b line 2 (item 44) runs as consecutive segments of about 10 cells, each with its own dry run, credit gate and cap, because the whole-line dry run was refused before any send; same 30 cells, settings and order, pooled as one line, with the split reported as a process fact; a refused segment ends the line and its later segments are recorded as not run (budget); the study cap is unchanged. Also: the shared lane-process check now excludes lane O's binary path only. Not evidence, not RC1, not pooled | Section 6.4 |
| 51 | P1: MIDI production lane on key 4, a separate p1 stream on the patched optimised build 65bcd68d7 + 0a05f7f21, cap 195.00 USD (item 53), raised to 200.00 USD by item 64; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 52 | E39: the frozen runner runs E39's registered dependency closure as sub-runs, against its registered "no new CLI run"; E39-r2 was stopped before any E43 or E63 sub-run; no sub-run is reported as its entry | E39; SLOT D |
| 53 | P1 (item 51 follow-up): each row is sent while P1's room is at least 2.00 USD; cap 195.00 USD from the owner's key-4 console reading (raised to 200.00 USD by item 64); not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 54 | E39 run of record: `mg_evidence run --entry E39` on a fresh export of 3190b5597 over the closure entries' own records, no sub-run file staged; E26 not run (frozen runner needs live sub-runs over a set that includes sealed entries) | E39; E26; SLOT D; SLOT H |
| 55 | P1: the output limit was raised from 8,192 to 16,384 tokens from row 74, after 22 of 69 cells had failed (12 stopped at the limit, 10 truncated); P1-a and P1-b are two labelled segments with no pooled rate and no causal reading, and P1-a's failures are not rerun; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 56 | P5: a cost pilot on key 5 of 6 rows on lane O's build (3 development briefs, tools and no-tools arms, seed 1), in 4.99 USD of room; the API probe was not run; a pricing input only; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 57 | P1-b: the send floor goes back to 2.00 USD of room from row 76; the cap is unchanged by this item; a row stopped by the cap is censored and never rerun; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 58 | P2: O against O-min, batches 01-03 (75 pairs, 150 rows), line cap 90.00 USD, under P1's 2.00 USD funds rule instead of lane O's rules; incomplete pairs are counted and excluded from the paired estimate; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 59 | Add-on lines on the frozen ring: T1b pairs 41-46, P3 seeds 37-38 and balanced RR lines, under the 2.00 USD floor, the cheapest first when the next unit does not fit; censored or partial units are descriptive only; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 60 | RR-2 to RR-5 and P3 seeds 33-36 use driver copies with a narrower process check that no longer counts P1's binary; spending rules and gates are unchanged; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 61 | P1: a driver copy accepts a dry-run refusal for the cumulative or combined cap while the room is at least 2.00 USD; the send path is unchanged; the line resumes at row 124; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 62 | P1: a further driver copy also accepts a dry-run refusal for the key's room; the send path is unchanged; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 63 | P3: a driver copy accepts dry-run refusals for the cumulative cap, the research cap or the key's room under the 2.00 USD floor; a line halted by its cap is censored; not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 64 | The host restarted at 00:30:50 EST on 2026-12-11 (operating-system update); two cells in flight (P1 row 175 and one P3 seed-33 cell) were booked, not billed, and each was rerun once as attempt 2. With its seven addenda: P3 seed 33 ran in two parts (45 and 15 cells); a P3 seed-34 cell refused for credit was rerun as the same cell; billed and booked cost are reported side by side; P1's cap was raised to 200.00 USD, and P1 ended at row 189, with later rows not run (funds); T1b pair 42 and one RR line were censored by caps, and the remaining add-on lines not run (funds). No RC1 entry or evidence line was running; not evidence, not RC1, not pooled | Section 6.4; SLOT K; Section 8.3, items 22 and 23 |
| 65 | E15: the fourth attempt is not run; every step completed, then the evidence bundle could not be written (it needs a larger archive format than the frozen tool writes); engineering load overlapped the attempt from 00:46 to 02:40 EST on 2026-12-12 and is disclosed, not named as the cause | E15; SLOT D; SLOT H; SLOT J |
| 66 | The owner ended the experiments early, on 2026-12-12 at about 13:20 EST; nothing was in flight and no cell was censored by it; only T2 blocks 7-24 (72 songs) and the 400 USD study (H1), which the owner had already held, are not run for that reason; registered entries and analyses are unchanged; the spend total in the item is superseded by the corrected totals (rulings §177) | SLOT A; SLOT C; SLOT H; SLOT K |
| 67 | E52 was attempted and is not run: the registered guard found 10 clusters and the method needs at least 12; no rerun and no estimate; it keeps p = 1 in Holm | E52; SLOT E; SLOT H |
| 68 | RP-031's arm R is a context-only reference and part of no analysis; it had not run when the item was written; it was then produced offline from a copy of the frozen binary; it is shown as context in Slot G and counted nowhere (rulings §177, §200) | SLOT C; SLOT G |
| 69 | E15: an appended line corrects the reason in the operator log from "runner timeout" to the bundle failure of item 65; E15 stays not run | E15; SLOT H |
| 70 | Reproduction order changed by the owner on 2026-12-12 at about 14:25 EST: the Linux step (item 38) runs first; Windows (item 40) and macOS (item 39) stay owed; no patch, no paid call, tolerances and labels unchanged; written before any Linux leg started | Reproducibility statement (planned reproduction order) |
| 71 | E44: item 49 gives 491 recorded calls; the run recorded 481. 491 is the sequence number of the last call, which also counts ten check and analysis lines; the outcome is unchanged (rulings §187) | E44; SLOT H |
| 72 | Secondary results: the registration text names Holm, the frozen multiplicity registry Benjamini-Hochberg; the registry was followed; no primary result is affected (rulings §190) | SLOT E |
| 73 | Linux reproduction, leg A-L1: the spend checks were incomplete (two Windows ledger readings not taken, two check results printed but not saved); zero spend accepted because only the loopback interface was present; no RC1 result is affected (rulings §213) | Reproducibility statement |
| 74 | Linux reproduction, leg A-L3: E05 and E10 were stopped by our own folder check and ran in a labelled second attempt; the reproduction outcome is reported only after the whole Linux step is reviewed (rulings §237) | Reproducibility statement |
| 75 | Two corrections to the closing records: the spend total of item 66 missed one log (corrected: 934.212748 USD billed, 939.321898 USD in the run logs), and E15's third attempt did not run on a quiet machine, as item 65 says, but beside six paid lines; no result is affected (rulings §241) | SLOT C; SLOT H |

### 6.4 Separate prospective exploratory studies (not RC1)

Studies started after the freeze are not RC1. Each was fixed in its own protocol, deviation entry or research ruling
before its first send, runs on development briefs, has its own table and labels, and is never pooled with RC1 or used as an RC1 estimate.
None is confirmatory. Their data are never a test set for the 400 USD study, which uses fresh briefs and seeds and
cites them as design input only (Section 10.3). Paired intervals printed by the RC1 code are Newcombe's method 8
(plain phi), whatever label the output carries, and are reported as method 8. Where a method-10 interval (corrected
phi numerator; Newcombe 1998) is given, it is recomputed from the same counts outside the RC1 code, labelled as that
recomputation and placed beside the method-8 row; it does not replace it. Bootstrap intervals of shifts, medians, AUC and ICC use the same code as those of means, but their coverage was not checked. With few briefs, percentile intervals can cover less often than they state; this was seen in simulations of regression with as few as ten groups (Sherman and le Cessie 1997, as reported by Cameron et al. 2008). Cost is billed USD from the wire logs, with booked but not
billed USD beside it.

The list below gives each study's plan. Slot K gives the estimates: T1 and T2 (rulings §205), and since 2026-12-13 also
T1b, RR-1, P3, protocol O and P2 (rulings §246, §248).

- **T1** (protocol `research-review-audit/midi-lane-studies-protocol.md` Section 2, frozen at 0568fe356 on 2026-12-09
  with amendments A1 and A2 before the first T1 send; the same file holds T2's protocol, which item 43 cites; T1 has
  no deviation item): frozen bench, claude-tools at 6 tool
  iterations against claude-direct-mgl on the tuning prompts. MIDI lane; not evidence. Its first report printed a
  method-8 interval under the method-10 label; it is re-reported under its true label, method 8, with a method-10
  interval recomputed from the same counts beside it, as a disclosed correction.
- **T1b** (items 44 and 50): frozen bench, claude-tools at 6 against 12 tool iterations. MIDI lane; not evidence.
- **T2** (item 43): the unfrozen reserve build 8555d5e46, a 2 x 2 song design. MIDI lane; not evidence.
- **RR** (items 45 and 47): a replication supplement on the frozen bench and the RC1 tuning briefs; RR-1 repeats T1.
  Exploratory; not RC1. By its protocol RR-1 gets a verdict on its replication criterion only, and T1 and RR-1 pooled get an
  interval and no verdict. Both are in Slot K. RR's A, B, C and D lines are post-RC1 samples. They are reported only in Slot K, never added to Slot G's arm rows or to item 36's supplement rows, and never pooled with either.
- **Protocol O** (item 48): the frozen-build songs (F) against an optimised build (O), paired completion as its
  primary, with an O-min arm in which the roles are offered no tools (`--role-tools off`), chosen and recorded before
  the first O send. O-min against O is labelled "exploratory tools-off pilot on development briefs", is reported with
  calls per song beside it, and is not pooled with F against O. Production batches are reported as production, never
  as a comparison.
- **plan16k** (fixed in research rulings 2026-12-10 §1 and §27 before its first send; the first song under §1 was
  refused at its dry run with nothing sent): frozen-build songs at a 16000-token plan limit, labelled and never
  pooled with the 8192-token songs. MIDI lane; not evidence.
- **P1, P2, P3 and P5** (owner-approved surplus and cost lanes, research rulings 2026-12-10 §80-§87, §89-§92 and §99;
  deviation items 51, 53 and 55-64; not the earlier pilot P1 of Section 5.8): P1 made songs on key 4 with the optimised build
  (65bcd68d7 with the p1-stream patch 0a05f7f21; rulings §89-§92). Its cap was 195 USD, later 200 USD (items 51, 53 and 64), and a song was sent only while at least 2 USD was left. The owner
  raised its token limit partway (2026-12-10, about 17:41 EST), so it is reported as two parts, P1-a and P1-b, never as one rate. P2 extends protocol O (O/O-min pairs, batches 01-03, 75 pairs; key 5; line cap 90.00 USD, item 58, which replaces the two batches and 60 USD first set in rulings §99); it is reported
  apart from O and never pooled into O's primary (one labelled pooled sensitivity row only, §99). P3 ran RR with more seeds, on key 3 until a credit refusal moved one line to key 5 (cap 60 USD). P5 is a 5 USD cost and API
  pilot on key 5, a pricing input only, on the optimised build, so its costs may not hold for the frozen build. All
  four are exploratory production and cost records, not evidence and not RC1; they set no verdict and are never
  pooled with RC1 or with each other, and never with any study above except one labelled pooled sensitivity row each
  for P2 (with O, rulings §99) and P3 (with RR-1). Slot K reports per lane intended, attempted, completed
  and missing songs with reasons, and cost, and for P2 and P3 also the paired estimate; songs not sent after a lane's key refusal are "not run (funds)".

**Slot K. Post-RC1 studies.** All rows are exploratory. None is part of RC1, and no row is pooled with RC1 or with another row.
Sources per number: `research-review-audit/slot-k-notes.md`.

How to read the table:

- A *unit* is one model cell (one plan) or one song.
- *Attempted* means that the unit was started at least once.
- *Completed* means that the unit ended with a recorded outcome. A refused or cut-off plan is an outcome, so it counts as
  completed. The table says how many songs were made where the unit is a song.
- *Cost* is billed USD from the wire logs. The amount in brackets is booked, not billed.
- A *verdict* is given only where the protocol sets a rule for one.

| Study | Intended | Attempted | Completed | Missing, with reason | Billed USD (booked, not billed) | Primary estimate |
|---|---|---|---|---|---|---|
| T1, 6 tool iterations against direct | 120 cells, 60 pairs | 120 | 120 | none | 27.88 (0) | Accepted plans, tools minus direct: +0.317 over 60 pairs (54 against 35 accepted). 90% interval 0.207 to 0.420 by method 8, and 0.203 to 0.423 by method 10. Verdict by its fixed rules: "limit 6 still binding" (5 cells at the limit, at most 3 allowed). The cost rule also failed: 2.07 times the cost per accepted plan, at most 2 allowed |
| T1b, 6 against 12 tool iterations, lines L1-L6 | 180 cells: 60 medium-effort pairs, 30 high-effort pairs | 180 | 180 | none | 74.56 (0) | Accepted plans, limit 12 minus limit 6: +0.133 over 60 medium pairs (60 against 52 accepted), 90% interval 0.062 to 0.222 by methods 8 and 10. Verdict by its fixed rules: "12 supports a default change" (no cell at the limit; 0.93 times the cost per accepted plan, at most 1.25 allowed). High effort, beside it, 30 pairs: +0.267 (29 against 21), 0.118 to 0.416 by method 10 and 0.135 to 0.411 by method 8 |
| T1b add-on, seeds 41-46 | 6 seeds at both limits | 82 cells (seeds 41 and 42) | 81 cells; only seed 41 has both limits (60 cells) | Seed 42: 1 cell cut off and 8 not sent at limit 6, stopped by its spending cap; limit 12 never started. Seeds 43-46 not run: the line had ended at that cap (one lane log writes "not run (funds)") | 27.88 (0) | None of its own; not part of T1b's primary |
| T2, role answer length and tool turns | 96 songs in 24 blocks | 24 songs in 6 blocks | 24: 23 songs, 1 plan cut off at the output limit | 72 songs (blocks 7-24). The launch covered blocks 1-6 only. Two reasons are on record: research closed the study at 6 blocks after reading its result (rulings §56), and the closing record gives the owner's early end (item 66; Section 8.3, item 26) | 19.33 (4.20) | Role-loop failure rate, 400 minus 1,500 tokens: 0.451, 90% interval 0.320 to 0.582 (5 blocks). Limit hits per song, 4 minus 8 turns: 1.083, 0.500 to 1.833 (6 blocks). The 8-turn arm offered 5 to 8 turns, because the session limit is shared; 5 of its 66 loops were offered 8. Approved proposals per song, 8 minus 4 turns: -0.083, -1.000 to 0.833 (6 blocks). For both settings the first measure differed (both intervals leave out zero), but neither met its full rule. Tokens: at 1,500 tokens the mean failure rate was still 0.484 (limit 0.30), and 11 songs were completed against 12 at 400. Turns: the interval for approved proposals includes zero. Only 5 or 6 of 24 blocks were used, so this is not evidence that the settings do not help |
| RR, lines RR-1 to RR-5 | 540: 120, 60, 30, 300 and 30 | 540 | 540; in RR-3 and RR-5, 55 songs and 5 refused plans | none | 87.18 (0): 27.21, 5.52, 17.06, 20.71 and 16.69 | RR-1, accepted plans, tools minus direct: +0.300 over 60 pairs (49 against 31 accepted), 90% interval 0.158 to 0.426 by methods 8 and 10. By the fixed criterion of its protocol (lower limit above 0) the label is "T1 replicated". It means the same team, model and 30 prompts, not an independent replication. RR-2 to RR-5 are extra samples with no primary; they are not scored yet |
| RR add-on lines, RR-6B to RR-9C | RR-6B 60 cells; three more lines | 42 | 42 | RR-6B: 18 cells not run, stopped by its spending cap. RR-7C, RR-8D and RR-9C not run (funds) | 4.04 (0) | None; descriptive only |
| P3, more RR seeds | Seeds 33-38; 240 cells for seeds 33-36 | 240 | 240 | Seeds 37 and 38 not run (funds) | 57.30 (0.44) | Same estimate as RR-1, apart from it, with no verdict set: +0.333 over 120 pairs (100 against 60 accepted), 90% interval 0.239 to 0.419 by method 10 and 0.240 to 0.418 by method 8 |
| Protocol O, with the O-min arm | 40 O and 40 O-min songs; arm F is 40 earlier attempts (batch M3) | 80 | 80: O 33 songs, O-min 32; 15 plans cut off at the output limit (7 and 8) | none of the 80; the production batches planned after them were not run | 48.68 (0); arm F added no new cost | Completed songs, O minus F: +0.100 over 40 pairs (33 against 29), 90% interval -0.022 to 0.221 by method 10 and -0.015 to 0.215 by method 8. Pilot, O minus O-min: +0.025 over 40 pairs (33 against 32), -0.094 to 0.144 and -0.087 to 0.138. No verdict is set |
| P2, more O and O-min pairs | 150 songs, 75 pairs | 150 | 150: O 44 songs, O-min 49; 57 plans cut off at the output limit (31 and 26) | none | 76.15 (0) | Completed songs, O minus O-min: -0.067 over 75 pairs (44 against 49), 90% interval -0.157 to 0.025 by method 10 and -0.154 to 0.023 by method 8. No verdict is set |
| plan16k, plan limit of 16,000 tokens | 20 songs | 20 | 20: 19 songs, 1 refused plan | none; one dry run was refused before any send | 13.60 (0) | None |
| P1-a, production, output limit 8,192 | Rows 1-73 of 300 | 73 | 73: 48 songs, 25 plans cut off at the output limit | none | 58.44 (0) | None |
| P1-b, production, output limit 16,384 | Rows 74-300 of 300 | 116 | 116 songs | 111 songs (rows 190-300) not run (funds) | 140.13 (0.12) | None |
| P5, cost pilot | 6 songs and 1 API probe | 6 songs | 6 songs | The probe: no built program could run it | 3.80 (0) | None |
| H1, the later 400 USD study | not registered | 0 | 0 | Never started: held by the owner on 2026-12-11, then the early end (item 66). It stays planned (Section 10.3) | 0 (0) | None |

*Notes on the table.*

- **T1b, RR-1 and P3 were computed on 2026-12-13,** by the plans and the code fixed on 2026-12-10 (rulings §245, §246), after an
  earlier version of this table had left them open. Part of T1b's outcome had been seen before (next note). T1 and RR-1 pooled, descriptive, no verdict: +0.308 over 120
  pairs, 90% interval 0.218 to 0.392 by method 10. RR-1 and P3 pooled, a labelled sensitivity row: +0.322 over 180 pairs, 90% interval 0.244 to 0.395 by method 10. All
  these studies use the same 30 development prompts and one model, so the pairs of one prompt are not independent and the
  intervals may be too narrow. An exploratory recomputation that resamples whole prompts gives 90% intervals of 0.208 to
  0.408 and 0.228 to 0.417; both still exclude zero. The result says which plans the validator accepts, not how the music sounds. The tool arm could call that same validator while it wrote, with up to 6 model calls (some cells made up to 9 tool calls) and one repair; the direct arm had one call and one repair. So part of the gain is built into the comparison. The direct arm also failed mostly on one construct: in RR-1 and P3, the messages of 66 of its 89 failed cells point to `FOLLOW HARMONY` without a harmony name, which our language reference shows in no example and the checker reports. With a better reference the gain may be smaller.
- **Protocol O and P2 were computed on 2026-12-13** (rulings §247, §248) from the run logs, the result files and the song lists. Every interval includes
  zero, so these studies do not show a difference in completed songs, and they do not show that the arms are equal. O with
  P2, a labelled sensitivity row: -0.035 over 115 pairs, 90% interval -0.106 to 0.036 by method 10. Build, model, effort and output limits were the same in all 230 rows; the briefs and the driver script differ. A song fails here when its plan fails, and the plan is made before the
  roles are called. So completion says little about offering tools to the roles, which is the difference between O and
  O-min. The O songs cost 1.18 USD per completed song in O and 1.30 in P2, the O-min songs 0.30 and 0.39.
- **Not computed.** The truncated-send counts need the raw request logs, which were not read. The guards and the metric
  profile of protocol O are not reported here either.
  The analysis plans were written without opening a result file. Some counts
  were seen before any analysis: the accepted plans of T1b's first line (rulings §27; its plan discloses this), the accepted plans by tool limit
  (`findings/RP-242-outcomes.tsv`), and the song count of arm F (protocol O, amendment O1). The song counts per arm above are counts
  only. They are not an estimate of a difference between arms.
- **Second attempts.** T2 had 22 songs refused for credit before any token. Each was run again as attempt 2. P3 had 2 cells
  run twice and P1-b had 1 row run twice (host restart or credit refusal). Each unit counts once, and the cost
  includes every attempt.
- **P1 is two segments.** The output limit changed at row 74, and the briefs differ too. So there is no shared rate, and
  the table does not show an effect of the limit.
- **P3 ran in seven parts** on two keys, because of the host restart and a credit refusal.
- **The T2 sample is small.** It has 6 of 24 blocks. The number of blocks was set at launch, before any T2 result.
- **Same-looking costs.** T1 and the T1b add-on both cost 27.88 USD. They are different runs (27.879192 and 27.879344).
- **Sum of the rows, as an inventory only:** 638.97 USD billed and 4.76 USD booked, not billed. The frozen-build
  production batches M0 to M4 are not studies and are not in the table. They cost 76.22 USD; batch M3 is arm F. They made 99
  songs in 136 attempts. In the other 37 the plan failed: 32 plans were cut off at the output limit of 8,192 tokens and 5 were
  refused (build 3190b5597, effort high). No song was lost after its plan was accepted.

The closeout records count the role answers that were cut at the token limit (for example 89 in RR-3 and 84 in RR-5). Which
of them were lost, and from which songs, was not traced in these studies (Section 8.2, item 19; rulings §186).

**Owner listening (planned, not held).** This is the plan as written; Slot L below says what became of it. The project owner was to listen blind in one session of at most 60 minutes
(protocol O amendments O4 and O8; gated on the packet tool, Section 8.3 item 9): 20 frozen-against-optimised pairs of fixed 45 s excerpts, then a 10-excerpt garbage
screen. Loudness is matched by RMS; integrated loudness is logged as a check only. One recorded seed draws the songs and
a second sets the side, the order and the blind file codes. The answer key stays outside the listening folder until
every rating is recorded. It is one listener, not a participant study. It is reported as counts only, in its own table,
never pooled with metrics, never as a primary outcome and never as general listener evidence or a quality judgement.
Agreement with metrics is described only.

**Slot L.** No session has been held, so there are no counts. On 2026-12-12 the owner decided to hold none before the 400 USD study;
a later one is a private check and is not cited.

---

## 7. What the evidence does and does not reach

### 7.1 Principal findings

MidiGenesis puts a schema- and range-validated plan language, seeded engines and one revisioned workspace (when a workspace is used) between a language model and the
notes. We audited that substrate offline on one pinned build. The principal positive and negative findings stand side
by side below; both rest on observed counts on that build.

**Principal positive finding (observed).** This result concerns recorded model output. The sources of the plan language and engines did not change between the
two builds compared, so identical output was expected; the replay checks that. The 183
plans an earlier build had accepted from Claude and Qwen (of 229 recorded cells, 58 (42 Claude, re-checked; 16 Qwen, from a lost record) after a
second repair turn) all
remained valid, realised byte-identically on rerun and identically to the earlier build's output, and roundtripped
with 8 lost notes. Separately, the 176 scored plans declared the stated key and hinted tempo in their metadata, where
the rule parser missed keys in two phrasing classes; on the 30 tuning prompts, counting failed cells, the Qwen
pipelines met the stated key in 23 and 13 prompts against the parser's 20, which measures the parser's phrasing
coverage, not the models. Seven planned experiments add that the engines repeated exactly on one machine and build, and
that the workspace refused every injected stale, locked and invalid whole-score edit. A simpler whole-score check would have refused the stale ones too, and no agent took part (Section 5.4).

**Principal negative finding (observed, pinned build).** The audit found defects in the engines, the metrics, the parser and the compiler. The engines emit same-pitch
overlaps that a MIDI file cannot pair unambiguously, and several metrics fail. Two more were given to the wrong test by our own plan. The rule parser fell back to its default
genre for 18 of 23 non-default names without notice (Section 5.2), and 79 of 183 replayed plans held constructs the
compiler validates but does not generate, both shown in the examples we sent (Section 5.8). On the later RC1 build, 736 of 1,064 counted paid cells gave no
accepted plan or song (Slot C); 119 of them stopped at our own tool limit, and most of the others broke rules that our language reference leaves out or shows in no example, so this is no rate of the product, the model or the language. The experiments also show the limits of our own plan: a
ceiling, a truncated parameter test and a ranking endpoint that a random ranking matches.

**Scope.** None of this says the music is good, that plans beat notes, or that roles or models differ. About tools, the later exploratory studies say only how many plans were accepted: one attempt with the plan checker as a tool gave an accepted plan more often than one direct attempt did, at about three times the cost per attempt. At equal cost no gain was seen (post hoc, P3 only; Section 7.2). If those
arms are run in later work, replay lets the engine stage be re-executed exactly for each plan and seed on the same
binary and runtime library, so engine output can be held fixed or sampled deliberately. Recorded trails make inspection
possible without ensuring it (Pineau et al. 2021; Raji et al. 2020), and LLM results remain recorded but not shown to be
reproducible (hosted outputs often differ at temperature 0; local Qwen repeatability is untested). The registered
primary question stays unanswered here. The later 400 USD study, which comes next, does not test it, whichever question it ends up asking (Section 10.3); that study cites this
report only as design rationale. **Conclusion.** Recorded plans can be replayed exactly on one machine, which was expected. A plan that passes the checks can still hold parts that are never played, and most refused plans broke rules that our language reference leaves out or shows in no example. Several of our own metrics fail simple checks. Whether plans, tools or roles help a model write songs stays open.

### 7.2 Per pipeline step

Each paragraph below takes one pipeline step and its focus claim, and splits what we can say by evidence label. Claim
C04 (roles) stays an open question here; its one registered contrast, arm C against arm D designed to match arm C's median cost, did not show higher adherence (Section 6, Slot G). It compares only
the plan step, so it does not test roles. *Literature:* at the same workload, two coding agents that split the work succeeded less often than one agent doing all of it (Khatua et al. 2026, preprint). An audit of nine multi-agent studies found a mean difference of -0.042 against sampled or budget-matched baselines (Sajjadi Mohammadabadi 2026, preprint). One study found the opposite: seven agents scored higher than one with the same tools, at unrecorded cost (Bansal, Jindal and Wang 2026). None is about music (technical report Section 1.2).

**Plan (C01).** *Literature:* Bhandari et al. (2026) report that an LLM-only baseline (ComposerX) matched the
requested key and time signature on every valid output, and the key significantly more often than their plan executed
by a trained decoder, but wrote valid ABC for only half the prompts. Ding (2026; a counted link under C02, C05 and C06, cited here as context, not as C01 support) reports that 81.03% of
LLM-written music programs compiled and 15.98% met
every hard constraint. Neither tests an LLM plan compiled by seeded engines. *Product test:* the validator rejects by
construction plans with syntax, name or range errors and some contradictions inside the plan; it does not check musical quality or the brief (Section 3.2). *Observed:* 183 of 229
recorded cells produced an accepted plan, after up to two repair turns where the product allows one; of the 46
failures, 37 (all Qwen) ended with no compiler diagnostic, on the output budget or the tool protocol by their lost
error strings, and 9 on a compiler diagnostic at a repair turn (4 syntax, 3 unknown names, 2 other checks). In 79 of 183 plans the compiler validated constructs it does not generate (Section 5.8). In per-protocol
pairs at seed 2026, the LLM arm alone met the stated key in 10, 10, 7 and 4 prompts and the parser alone in none
(Section 5.8); this is a count, not a sampled effect. *Post-hoc explanation:* the parser's key phrasing coverage may
explain that contrast, since every parser miss lies in two
phrasings. *Untested hypothesis:* that a plan meets more constraints than direct note writing at matched budget is
untested (Section 10.1).

**Structure (C02).** *Literature:* work on trained generators reports mixed results for explicit structure. Theme
Transformer repeated its theme without developing it, by its authors' account (Shih et al. 2023), and Dai, Yu and
Dannenberg (2022) found interactions between structure and melody, rhythm and harmony that pasting phrases into a
repetition template misses. Both concern trained generators, so they bear on MGL only by analogy. *Observed:* the models
wrote structure into their plans: the median plan had 5 sections and 5 tracks, and named themes appeared in 17-54
plans per arm (Section 5.8, measure 6). Energy-ramp ends and cadence goals were validated but not generated (Sections
3.2, 5.8). *Untested hypothesis:* that the plan's upper layer gives structure a listener would perceive is untested
(Section 9, item 9).

**Tools (C05).** *Literature:* tool observations can ground a model in computed facts in search and arithmetic
settings (Yao et al. 2023; Gou et al. 2024), yet in one preprint four GPT-family models with generic file and Python
tools degraded delegated document edits more than without them (Laban et al. 2026). *Product test:* role tools only read, analyse or propose, and tool changes are staged
as proposals (Section 3.5). *Observed:* in exploratory runs, tool use varied with settings from 0 to 520 calls, and a
diagnosis tool misled on 2 of 4 songs (Section 5.11). In X8, all 28 Qwen-tools plans and 6 of the 14 Claude-tools
plans accepted without repair had made tool calls (the Claude count re-checked, the Qwen count from the lost record; Section 5.8). *Untested
hypothesis:* that tools help a model diagnose or repair a score is untested; the tool-grounded diagnosis arm did not
run (Section 10.1). *Separate later studies (Section 6.4; exploratory, development briefs):* with the plan checker and the engine list as tools and at most 6 model calls, more plans were accepted than by direct writing with one repair call: +0.317 in T1, +0.300 in RR-1 and +0.333 in P3. The checker is also the rule for acceptance, most failed direct attempts in RR-1 and P3 ended on one construct that our reference shows in no example (Section 6.4), and a tool attempt cost about three times a direct attempt. *Post hoc, P3 only:* up to three direct attempts, stopped at the first accepted plan, would have reached 0.875 at about 0.20 USD per brief, against 0.833 at about 0.36 USD for one tool attempt (tools minus direct -0.042, 90% bootstrap interval -0.142 to 0.075). So these studies do not show that tools beat more direct attempts at equal cost. The O-min pilot offers the roles no tools; its outcome, completed songs, says little about tools.

**Revision (C06).** *Literature:* Stechly et al. (2025) found that, with a sound verifier, the content of the feedback
mattered little in three of four tasks, and re-asking the model matched or beat it. Olausson et al. (2024) found that
test-validated self-repair of code gained little at matched budget. *Product test:* the product allows one repair turn
with codes and locations and then refuses; a commit on a stale base revision or a locked item is refused (Sections 3.1,
3.6). *Observed:* in X4, 240 of 240 injected stale, locked and invalid edits were refused with state unchanged, and 80
of 80 controls were accepted (Section 5.4). The X8 harness accepted 48 plans with no repair turn, 77 after one and 58
after two, with full diagnostics and hints rather than the product's codes and locations (Section 5.8; Claude counts re-checked, Qwen counts from the
lost raw record). *Post hoc, RP-031 (Claude, medium effort, accepted plans only):* one repair call with the full compiler diagnostics succeeded for 38 of 101 refused plans (arm A and var-A); a fresh plan with no repair was accepted in 59 of 300 cells (arm D). The mean difference per brief was +0.198 (90% bootstrap interval 0.112 to 0.284; higher in 20 briefs, the same in 3, lower in 7), at a similar cost per call (about 0.06 and 0.07 USD). The arms ran at different times. The repair call also showed the refused plan, so this does not isolate the diagnostics. Of the 63 plans refused again, 45 named a harmony that the plan does not define, so the result also depends on what our reference explains (Section 6.2, Slot C). *Untested hypothesis:* that a located repair fixes more faults in the music than an equal-budget resample is untested in
this report (the registered RC1 entry E29 was not estimable; Section 6.2, Slot H), and X4 did not measure false
refusals of valid proposals (Section 5.4; Section 8.2, item 5). RC1 entry E06 measured one narrow case on the later
build: 0 of 300 allowed one-note edits beside a region lock were refused.

**Metrics (C13).** *Literature:* symbolic metrics capture selected constructs only (Yang and Lerch 2020; Lerch et al.
2025), and under strong optimisation a proxy can rise while its target falls (Gao, Schulman and Hilton 2023a).
*Observed:* in X6, five of five testable pitch metrics moved as predicted (E64 later marked four of them as invalid until fixed), our plan misassigned two, and accent
alignment failed velocity invariance (Section 5.6); the earlier metric study recorded 11 failures over 36 synthetic
pieces (Section 5.10). *Exploratory association:* in X7, a mean 0.68 of non-dominated candidates lay outside the
composite's top 3 (bootstrap 95% 0.64-0.71), which lay inside the range of a random ranking (0.70 in expectation,
permutation 95% 0.66-0.74; Section 5.7). *Post-hoc explanation:* nearly unrelated objectives (median |ρ| ≤ 0.22) are
consistent with most candidates being non-dominated, as chance predicts. *Untested hypothesis:* that any metric tracks
what listeners hear is untested; no listening study was run, and the owner's one blind session would only describe
agreement with one listener, never validate a metric (Section 6.4; Section 8.2, item 16). *RC1 narrowing:* after E59
the weight-profile composite is removed from quality wording, C13-R1 is limited to metrics whose declared relations hold (E41), and the 39
metrics named by E64 are marked invalid until fixed, although a later check found the cause in the MIDI file, which loses the track roles (Section 6.2, Slots D and E; exploratory).

**Re-execution (C20).** *Observed:* repeated runs gave byte-identical MIDI in 72 of 72 `generate` pairs and 60 of 60
`mgl compile` pairs (Section 5.1), and all 183 X8 realisations were byte-identical on rerun and identical to the hash
recorded on the earlier build, 2 via version-1 re-encoding (Section 5.8). *Literature:* missing dependencies and
environment drift are measured leading causes of failed re-execution elsewhere (Trisovic et al. 2022; Pimentel et al.
2021). *Post-hoc explanation:* the small code distance between the two builds (10 changed core files) may explain the
cross-build identity (Section 5.8). *Untested hypothesis:* byte identity of the pinned build on another machine is untested. A later build with portable mathematics matched the same table of 132 X1 outputs on the study PC and, at commit `e16ba99584`, on a Mac (arm64, AppleClang; test `regression.x1_census`, 2026-12-23). With another runtime library the frozen RC1 build was tested only on the same PC (Linux build, 1,670 songs identical, whose 328 plans name 7 of the 292 engines; reproducibility statement); the engines call math-library functions whose results can differ between versions (Section 8.2,
item 10); the LLM step is recorded, not shown to be repeatable.

**Slot I. What RC1 adds, by pipeline step.**

- *Plan.* Exploratory: the plans of arm C's route scored higher than arm A's on the named key, mode and metre when failed plans count 0. Where both arms have a value, arm C's shift was not above 0, so the difference comes from failed cells, and these may come from the different instructions of the arms (Slot G).
  Exploratory: no closer following could be shown for arm C's plans than for arm D's, which does not show that they are equal. The limits stand in Slot G.
- *Tools.* All 30 tool cells of RP-031 and all 89 counted cells of R-1 stopped at the registered limit of two tool turns, so RC1 says nothing about tools beyond that limit. Later studies with limits of 6 and 12 are in Section 6.4.
- *Structure.* RP-031 scored no structure, only key, mode and metre.
- *Revision.* RP-031 gives no test of model revision: every note edit after the plan came from offline rules.
- *Metrics.* Adherence uses the product's own key estimate from the notes, so an error there enters every arm.
  In an exploratory check of 26 other songs of ours, on a later build that is not gated, it named another key than the plan in 4 (0.154, 95% interval 0.044 to
  0.349), each time the relative key or a fifth away (`research-review-audit/rp501-reader-errors.md`).
  In a second exploratory check, of 419 later funk songs written by models, it named another key than the asked one in 204 (0.487, 95% interval 0.438 to 0.536):
  in 64 of 200 major and minor songs and in 140 of 219 dorian and mixolydian ones, where the nearest of major and minor counted as right
  (`research-review-audit/rp452-key-accuracy.md`). Whether the estimate or the song is at fault was not decided.
  The offline engine with no model (arm R, context only) also had a median of 1.000, so a median of 1.000 on this score says little.
- *Re-execution.* Planned reproduction steps completed and reviewed: one of three, the Linux step (2026-12-15). E26 was not run (Slot H), and nothing is concluded from it.

### 7.3 Alternative explanations and falsifying conditions

For each step, the opening sentences give an alternative reading of the evidence in Section 7.2, and the closing one
gives the result that would falsify the step's claim. No completed run in this report has tested any of them in full; the registered RC1 entries that bear on them are reported, as exploratory, in Section 6.2. The six claims were chosen on 2026-12-06, before any registered run (`v2/narrative-plan.md`).

**Plan (C01).** The X8 key and tempo counts are consistent with copying an instruction into plan metadata, and so say
nothing about a benefit of the plan layer (Section 5.8). Direct writing with checks can also gain: in one preprint, a general 4B LLM with
no plan layer scored 0.160 on mixed constraints, and best-of-8 verifier reranking of its ABC output raised this to 0.393
(Liu and Tang 2026, Table 3). The claim would be falsified by a matched comparison on the same briefs, models and call budget in which
direct writing with the same checks (rerank or repair) reaches the plan route's constraint satisfaction, or in which
the plan route scores lower.

**Structure (C02).** Structure in the output may come from the engines and genre profiles rather than from the plan;
no ablation separates the plan from the engines (Section 9, item 8; RC1 entry E02 only removes the section blocks from
the plan). The claim would be falsified by a matched comparison in which the
same generator receives the same form information either as an explicit upper layer or flat, and shows no gain on a
perceptually validated structure measure or in a powered listening test.

**Tools (C05).** Models can adopt a tool's wrong output: in one music-analysis preprint, five audio-language models followed a tool's
stated conclusion even when it was wrong (Rajesh et al. 2026, Section 3). The range of 0 to 520 tool calls is consistent with
settings rather than task need driving tool use (Section 5.11). The claim would be falsified if blindly labelled
analyzer-grounded critiques held as many or more wrong statements about the score (key, chord or bar facts) as the
same model's critiques without tools.

**Revision (C06).** The gain from a repair loop may come from verification plus resampling rather than from located feedback (Stechly et al. 2025), although for two small models with six text constraints at once, repair with located tool feedback and past examples did better than resampling (Zhang et al. 2025b). In X4, each stale edit also reverted every intervening commit, so any whole-score check
would refuse it (Section 5.4). The claim would be falsified if, on fixtures with seed-sensitive failures, located MGL
diagnostics gave no higher repair rate than an equal-budget generic instruction or equal-budget resampling against the
same check, for both Claude and Qwen, or if an accepted revision failed a validation or lock check it had passed
before.

**Metrics (C13).** The X6 passes may reflect properties the engines place by design: chord-tone ratio falls when
on-beat notes lose the chord membership the engines place (Section 8.1). A later identity control moved no metric, so the velocity failure is not a serialisation effect; the metric's formula predicts it
(Section 5.6). The diagnostic-only reading
would be falsified by a per-piece study in which a hand-crafted symbolic metric, scored on pieces from several systems
and genres, predicts independent listener ratings out of sample. The exploitation risk would be falsified for this
system by an equal-budget search that raises our metrics without lowering endpoints hidden from it.

**Re-execution (C20).** Cross-build identity is consistent with the small code distance between the builds, and so
says nothing about robustness of the design (Section 5.8). The claim would be falsified if the X1 and X8 censuses, run from the pinned
build on a second machine with the same binary and runtime library, gave a hash mismatch, or if an outside party
following the pinned build instructions could not build or run it. Of the planned steps in the reproducibility
statement only the Linux step has been completed and reviewed, and none is this same-binary test: step W and Linux Track A use the same host, and the macOS
A-ind leg uses its own unpatched build with cross-architecture tolerances.

---

## 8. Limitations

### 8.1 Threats to validity

Technical report Section 9.1 gives the full earlier list, and Section 5.8 the scope of X8.

**Construct validity.** Every X3, X6 and X7 outcome is a symbolic metric that captures selected constructs only (Yang
and Lerch 2020; Lerch et al. 2025), none validated against listeners, and our plan misassigned two of them. The
system's metrics were tested on the system's own output with no outside reference group (a random-pitch floor, or
plans by other authors), so each X6 pass licenses only a narrow reading; for example, chord-tone ratio falls when
on-beat notes lose the chord membership the engines place. X8's recorded plans are outside material, but X8 ran no
metric on them. X2 and X8 scored declared metadata, not attributes realised in the notes. Several metrics also read the plan
rather than the notes: chord-tone ratio, cadence strength and final resolution read the chord map the engines wrote,
and the energy fit reads the planned section energy, so they measure agreement with the plan. In the RC1 runs, each evaluator is product code or a label from construction, unless an entry names separate
project code. No independent oracle, treatment-fidelity check or negative control was added beyond those
registered. The four validity predicates and the empty-plan control that a later study would need were not run.

**Internal validity.** X2's ceiling is a design artefact; the post hoc analyses were added after a review had seen the
results and correct interpretations rather than add claims. X4's cases are enumerated and sequential, so no refusal
rate is estimated. X6 and X7 values come from 360 unlogged runs, and X6 had no identity control (one added later moved nothing).
X8's analysis code postdates its run (its plan does not), its inputs are plans already accepted after up to two repair
turns, and its parser-only proxies are not the recorded benchmark arms.

**External validity.** One machine, one build, a compiler version recovered post hoc; template prose with 19 of 24
pieces on one preset; MGL fixtures written by one LLM coding agent (Claude Code); and, in X8, 30 development prompts with
one recorded answer per cell from one version of each model.

**Conclusion validity.** X3 has 6 strategies per parameter, X7's correlations rest on 10 candidates each, X8's key
contrast reflects parser coverage rather than a sampled effect, and exploratory provider runs support no inference. The
protocol asked for pilot variance to inform sample sizes; no sample-size or sensitivity analysis was made. The X6 p
values and X7 intervals treat the 24 pieces as independent although 19 of them (and 190 of 240 composites) share one
preset, so they overstate precision. With one value per preset, three of the five metrics still fall in all six presets; phrase development and leap recovery fall in only four. The published comparisons of distribution metrics with listeners that we cite (claim C13) cover only 4, 7 and 12 systems. Samples of 4 or 7 systems say little either way.

**Simulated reviews.** Every review of this report was a simulated, AI-assisted pass, not peer review; the record of the two simulated review waves and the fact audit is in technical report Section 10. The final audit (`reviews.md`, merged final audit; original at b3a560b02) keeps its counts as written on its date; they were not regenerated for
this version.

### 8.2 Listed limitations

Beyond the threats above (full list of the earlier limitations in technical report Section 9.2):
1. **One machine and one build;** X8's cross-build identity covers two builds of one project, 10 changed core files
   apart.
2. **No language model was run in X1-X8;** X8 replays one recorded, accepted answer per cell (Section 5.8). Models were
   called only in the RC1 paid lines and the later exploratory studies (Section 6).
3. **The prose parser** caused the X2 ceiling, mapped 18 of 23 non-default genres to one preset and, in X8, missed keys
   in two phrasing classes; on the pinned build an unrecognised genre name fell back to the default preset without notice (later builds announce it, Section 3.1).
4. **Metrics:** our plan gave two to the wrong test, one failed velocity invariance, two were gameable in the earlier metric study, and 71
   of 110 (gap fill among them) could not be reached from the command line on the pinned build (a later build reports all, technical report Table T2).
5. **X4** has one principal, sequential command-line edits and no false-refusal measure, which SeraEdit's R1 manuscript
   reports (RC1 entry E06 measured one narrow case on the later build: 0 of 300 allowed edits refused, Section 6.2); unchanged state after a refusal follows from the design (technical report Section 9.2).
6. **X5 and X8 roundtrips** use compile, decompile and compile only; MIDI export and re-import was not run.
7. **Unrealised constructs:** 79 of 183 recorded plans carry constructs the compiler validates but does not generate. Our examples used both kinds, so another reference could give another count.
8. **Untested:** the direct-notes path, the musical work of 11 of 20 roles (E36 only checked, with mocks, what the 17 roles that have tools may change) and every human-facing property; some inventory counts come from
   an unpinned binary (technical report Section 2.1), and much of the design rationale is literature by analogy (technical report Section 3).
9. **Musical scope:** the 52 genre profiles are Western popular, art and jazz idioms; scales are twelve-tone
   equal-tempered pitch-class sets; the key and chord-tone metrics assume functional tonality; the pinned build has no tuning table or microtonal engine (a later build can bend the notes of the MIDI file to a named tuning, technical report Table T2). Results and metrics say nothing about other traditions.
10. **Platform dependence of determinism:** the Gaussian sampler, the four chaotic maps and at least six further
   generator files call the C math library (for example `log`, `exp`, `pow`, `sin`, `cos`), whose results can differ between runtime versions; these calls reach default humanisation and
   `contour_wave`, so X1's `generate` pairs and X8's plans depend on them. X1's identity holds for one machine at
   one update level.
11. **Lock authority:** locks bind roles, not authenticated callers; on the evaluated builds every command-line call acts as the person, who may unlock, so an agent with shell access can clear a lock. On main (4ed0625108, read on 2026-12-22) a non-interactive call clears a lock only with `--allow-lock-override`, and the history records whether a person, a script or an agent session used it. An agent with shell access can still pass that option.
12. **No cost or energy accounting** for the language-model stage beyond the recorded spend of exploratory runs.
13. **Selection toward typical output:** guard bands, a reviser that rejects guarded regressions and ranking on the same
   measures favour output close to the band, typical within the style; no novelty or surprise measure balances them, and
   this selection pressure is only partly measured. In one exploratory run on a later build (a9fe87a1e0, not gated; RP-567), songs evolved for 836
   evaluations beat random picks on the score in 10 of 12 cells and left the usual range on 6 of 12 unscored measures (random picks: 2). Songs edited as
   often without score-based survival moved nearly as far, so the cause is open. Whether accepted repairs make songs less novel was not measured.
14. **How much the plan determines** the music was not measured on the pinned or the RC1 build. Two later exploratory runs looked at it. Two plans for a brief differed about six times as much as two seeds of one plan (Section 5.8). When one plan field was changed at a fixed seed in 28 plans, its own measure moved more than with another seed, for all five fields tried (`research-review-audit/rp601-rp606-rp214-seed-spread.md`). Both used averages over whole songs; neither says what a listener hears.
15. **Thin direct literature for some claims** (REV-09 audit of the 392 counted links, at 026197f34 and ce69d9197). A link counted when an
   independent review read it in full and judged that it supports its reason. Whether it bears directly or by analogy
   was recorded but did not decide the count, so 196 of the 392 are indirect. Ranked by the number of reasons with at least two direct works, then by distinct
   direct works (REV-09 Section 3), the weakest claims are C07, C09, C08, C19 and C03. C12's direct evidence all comes
   from outside music (general LLM systems and other fields), and C10 and C11 have no direct evidence from music at all. 8 of the 80 reasons have no direct work: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2,
   C12-R3, C18-R3 and C19-R1; analogous or background sources fill their two-work minimum. One reason, C14-R1, has two counted works (both direct), below the planned three. The plan aimed at 2-3
   works per reason (240 links, bounds 120-300), but only the two-work minimum was enforced. Review and red-team
   rounds added links, so the 392 come from 313 distinct works; capped at three per reason they would be 239. The
   link count is therefore not a measure of support. Every proposed link now has a review for the reason it sits
   under (2026-12-22); 109 links stay uncounted, five of them only because no archived copy was recorded. The literature audit read every counted link at its cited source and
   checked all 535 contrary entries (58 of them had no copy in the archive then; 7 of the 534 of 2026-12-23 have none); it did not read the other archive PDFs in
   full, so unread works may hold contrary evidence. A second screening looked at a 10% sample (1,815 titles, 2026-12-22), by the same kind of model. The two agreed on 94.2% of rows, but only weakly beyond chance (kappa 0.34). The second one kept 12 works that the first had marked irrelevant. Six of these could bear on a claim. When read, two narrowed the wording of C05 and C06, two had no effect, one was already counted, and one was available only as an abstract. The first screening therefore probably missed works in the other 90% too. A title search then picked 33 more works. Eight were read in their main text, and seven of those asked for or backed narrower wording in C05 and C06. It is not independent human screening. `search-design.md` lists, per claim, the main relevant works that
   were found but not read, and whether reading them could narrow the claim. One entry, a thesis of which only the abstract could be read, was left out
   afterwards (owner, 2026-12-12), and one entry that was our own experiment, not literature, was moved to a separate list
   (2026-12-22), so the register then held 533; it holds 534 since that evening.
16. **Metric validity** (REV-12 audit, `research-review-audit/rev12-metric-validity.md:437` at 3a90162ba: construct
   sensitivity untested for about 116 of 124 metrics). Only 8 of the 124 metrics in the registry at that commit (153 on main at 39b9708ea, 2026-12-22; 110 in the unpinned
   inventory above) have any construct evidence (a known-groups or invariance check), from the earlier metric study
   and X6. In an exploratory check of 2026-12-22 a later build (d68d11025a) was tried on 19 made-up pairs, one planned change per metric
   (`research-review-audit/rp211-metric-falsification-residue.md`): 18 metrics moved as planned. `arrangement.section_contrast` did not, because it compares
   only section averages and misses changes inside a section. One pair each shows a reaction, not validity. Apart from these made-up pairs and a few songs written by hand for later exploratory checks (RP-401, RP-640, RP-641), every metric check so far used the system's own outputs, with no outside reference material. On the pinned and the RC1 build our MIDI export does not write the chord
   map, motif records, planned section energy and tension, or track roles (Section 3.8), so metrics that read them
   lose or change their input after export and re-import. On the pinned build a re-imported file has no sections, and the energy-fit metric is unknown. On the RC1 build every section has the default planned
   energy, so the energy-fit metric returns a known middle value (0.5) instead of unknown, and the composite counts it;
   metrics that read the chord map return unknown, and the composite is then a weighted mean over fewer metrics. No metric has listener evidence. No listening study was run. The owner's one blind session (protocol O amendments O4 and O8) has not been held, and none is planned before the 400 USD study (owner, 2026-12-12).
   The session cannot start until its listening packet tool exists and passes its own tests (rulings §66, §67). If it runs, it
   gives one listener's counts and validates no metric.
17. **The X8 inputs are lost.** The raw MG-286 record, from which X8's plans came, was found missing on 2026-12-07.
   X8's committed counts stand as recorded but cannot be recomputed. The Claude part of the repair-turn split and of the
   tool-call counts was re-checked from a committed copy. The Qwen part, and the reasons for the 37 Qwen
   failures without a diagnostic, cannot be re-verified. A regenerated
   corpus (X38) is a new sample, not a restore (Section 5.8, deviations 23-25).
18. **Literature audit scope.** The audit read every counted link and every contrary entry at its cited source.
   It did not read all 547 files of the paper folder or all 807 distinct cached PDFs (868 files) in full (REV-11 register item
   L01, `research-review-audit/rev11-limitations-register.md:546` at 550fa93f6). On 2026-12-12 the owner
   decided not to have the archive's 807 PDFs audited, so this narrower scope stays. The first literature searches logged only the works that were considered, not every hit, so hit rates exist only for the later red-team searches. Of eleven further leads for the budget claim (C12), five were read on 2026-12-12, four only as abstracts, and two could not be opened; none is counted (`research-review-audit/rp542-c12-leads.md`).
   The search rules call for a retraction check when a work is a candidate (`search-design.md`). On 2026-12-12 the identifiers of the whole source register (693 works) were looked up once in Crossref, DataCite and arXiv (RP-285). No work found there was marked as retracted or withdrawn. Two have a published correction: one concerns two misprinted figures, the other the analysis of a study that we do not count. Not covered on 2026-12-12: 27 works without a DOI or arXiv number, one DOI that neither index holds, and any retraction that the indexes do not record. A second check on 2026-12-22 (RP-285, `research-review-audit/rp285-citation-health.md`) found an index record with is_retracted false for every work without an identifier except four: the Bernstein, Hadzilacos and Goodman book, the MEC 2019 extended abstract, Metastable Failures in the Wild (OSDI 2022) and X7, a repository experiment rather than literature. For those four there is still no retraction answer. For six works read in an older copy the published edition was open; every number we use is the same there (2026-12-22, `research-review-audit/literature-leftovers-1222.md`). The other texts were not compared with newer versions.
  Of the 501 recorded links, 111 name a published work that was read in an arXiv copy without saying so in the record
  (`validation-report.md`). Whether those copies differ from the published texts was not checked.
19. **Cut role answers, and who wrote the notes.** This concerns the paid lines whose route asks several roles:
    RP-031 arms C and C2, and supplement lines R-3, R-4 and R-6. Together they gave 146 songs (rulings §186;
    `research-review-audit/xc13-role-truncation.md`).
    *The larger limit.* In these songs the model wrote the plan and, at most, short comments. After the plan, all
    note edits came from offline rules: 303 edits in 133 songs. No edit proposed by the model was kept. This is how
    the route works. So arm C is "a model-written plan with model comments, edited by offline rules". This paper
    does not call its songs written by several model roles, and it does not claim that model roles improved the
    notes.
    *Cut answers.* In 128 of the 146 songs at least one role answer was cut at the token limit and discarded without
    notice. These answers are comments and change no notes. In total 462 answers were cut and none was retried. The
    wire log marks 423 of them as ok. Counting every cause, 139 of the 146 songs lost at least one answer.
    *Not announced.* The evidence build (3190b5597) did not report these losses as a fallback. Its result file never
    says that a role fell back to its offline result. That breaks the product's own rule that a fallback is
    announced. On the main branch MG-1141 (2026-12-12), after the evidence build,
    records and announces such a fallback per role.
    *What cannot be measured.* Of the cut answers, 116 belonged to two roles that can also propose edits. Their
    content was not stored, so it is not known whether any was the start of an edit.
    *Scope.* The counts cover these lines only. The same code runs in the MIDI lanes and the later studies, where
    these answers were not traced to their causes. The pinned build refuses cut answers in the same way (`src/orchestration/role.cpp:400` and
    `src/orchestration/theorist.cpp:444-462` at f30c9b8d). What the exploratory provider runs of Section 5.11 lost was not counted either. X1-X8
    called no model and are unaffected. The comparisons of arm C use its plan, so they are unaffected too. The plan
    validator is a separate path: it refuses an invalid plan and has no silent fallback (Section 3.1).
20. **Limits that appeared only in the RC1 run outputs (Slot J).**
    (a) Several results that met their criterion reach less than their names suggest (Section 6.2). E04's motif
    finder has high recall but flags most songs without a planted copy. E08 counts 1,000 histories, of which 595 had
    a process killed. E42 measures agreement between paraphrases, not correct reading. E48's checker rejected about
    half of the rule-based critic's own sentences. The pass values of E11 cannot differ by construction, and only 14 of its 48 pools had more than one metric that varied.
    (b) The checks behind the interpretation guards of E10 and E59 were not computed in the runs (a later exploratory count on common metrics stands in E59's row), so neither result has a
    direction reading. E17's check with the second cadence option off is missing as well.
    (c) E10 and E17 had almost nothing to compare: 3 of 24 and 0 of 24 songs differed between arms. A difference of
    zero here shows little about the methods.
    (d) Some entries reached less than planned: E49 counted 40,010 of 80,000 cases and made 2,110 of 20,000 wrong texts, E41 did not run its part on 24 songs, E51 compared 5 of 24 songs, E50 got 1,308 items from 2,075 tries, E36 had 131 of at most 200 cases, E39 covered 5 of 17 contrasts (8
    expected), E46's benchmark stages failed, and E52 had 10 clusters where its method needs 12. E65 covered 56
    presets where its registration says 23.
    (e) E51's deliberately weak checker passed on all 9 rules, so the agreement test could not fail. The cause, found
    on 2026-12-22, is a fault in our analysis: it looked for the label "negative", while the 240 passages per rule built
    to catch false alarms are labelled "hard_negative", so it counted none of them. The outcome stays not estimable.
    A corrected analysis would be a new, exploratory entry. E51's count of undetermined cases was not written.
    (f) Recorded source files were missing: four entries had no result and parts of six more were not estimable or
    not run (item 42).
    (g) E15's evidence bundle could not be written because of its size, and engineering load overlapped its last
    attempt from 00:46 to 02:40 EST on 2026-12-12 (item 65).
    (h) The runner marked eleven check entries as failing its self-check, because it asked for an interval on plain
    counts. Research ruled that the results stand (rulings §173); the tool's fault remains.
    (i) Withdrawn 2026-12-12: an earlier version said the song indexes of seven offline entries were missing and E02's
    was partial. The originals were kept in another folder, and each matches its entry's manifest (rulings §203).
    (j) For keys 2 to 5 the spend ledger is below the wire total by 11.906370, 2.232813, 1.962229 and 4.608128 USD.
    Of these, 0.439325 USD (key 3) and 0.118805 USD (key 4) were booked but not billed. One cause is known: the key
    ledger books an answer that was cut off at the length limit before any text as free, although the provider bills
    it. Over the evidence lines, 39 such answers and two requests booked at their
    maximum cost explain the whole difference of 1.752356 USD between share and key ledger (rulings §20.5). For the
    other lines the rest has not been itemised. Key 1 differs by 0.000454 USD. The wire total is the record, but not an
    independent check: at the frozen commit a failed write to the request log, the checkpoint or the spend file goes
    unnoticed, so a line could be missing, although nothing found suggests it. The records alone do not prove that
    the spending limits held (rulings §225). This is a different measure from the gap in Section
    8.3, item 23 (rulings §183).
    (k) E02 meets its criterion, but removing the section blocks also changed the evenness of the note density beyond the registered margin, which its registration lists under "contrary". So the role of the section blocks is in question: E02 backs only that full plans score above flat ones on form. E47 meets its criterion, but it also keeps naming places after the fault is gone (161 of 213), which its registration lists under "contrary". So C04-R3 is narrowed: E47 backs only that the critic names a planted place more often than a random locator, not that it tells a faulty song from a repaired one. The count of six stays, because its rule asks only for the main test. E50 meets its criterion and its falsifier at once, because the registration did not say which one governs,
    and its measure is narrower than registered (Section 6.2, Slot E).
21. **RC1 was a dry run.** By the owner's decision of 2026-12-09, the freeze and the RC1 runs tested the machinery and
   the MIDI production system to develop a strategy for later research. Its registered entries give exploratory
   estimates only, and what RC1 changed in later designs is feasibility and mechanics, not expected answers.
22. **Owner listening is one listener.** No session was held, and none is planned before the 400 USD study (Section 6.4, Slot L).
   The design was one blind session of at most 60 minutes by the owner, counts only. The owner built the system and knows that two builds are compared, and 45 s
   excerpts do not test form, endings or whole-song structure. It cannot show quality, generalise to other listeners or validate any metric.
23. **Lane O ran beside the frozen lines.** By the owner's choice, the exploratory O line ran in parallel with the
   frozen paid lines, on its own run lock, key 5 only, under a joint credit gate, and never inside the quiet window
   (rulings §64). The two lanes competed for the same host, network and provider, so timing, provider errors and
   retries in either lane may reflect that load. Each O row logs the other lane's line, so the overlap is known per
   row, but its effect is not measured. This is a disclosed limit, not a deviation.
24. **Checks that need a person or a device were not observed.** These are: a person using Narrator, and contrast themes
   during playback (MG-540, MG-315); other screen-reader checks (MG-308, MG-477, MG-481, MG-525, MG-590); a real power
   cut (MG-351; the fault tests only kill processes, MG-561, MG-562); editing over Remote Desktop during playback
   (MG-429, MG-549); notes on a real MIDI output device (MG-523); transfer to another machine and account (MG-567) and a
   first start on a clean machine (MG-579); and whether people recognise the icons (MG-403). Automated tests in these
   areas are not passes for these checks.
25. **User and listening questions are unmeasured.** No person was observed using the product. We do not know task times,
   discovery, learning or differences between novices and experts; whether an overview, zoom or several views at once
   help; or how people understand ownership and changes made by a model. No listener was asked whether candidates sound
   varied, whether variants are preferred to revision, whether album order or a returning hook is noticed, or whether
   production texture and arrangement contrast are heard. Step counts are predictions from a model (MG-303). Opening any
   of these questions needs the owner's decision.

### 8.3 RC1 limitations

RC1 is exploratory. Most limitations below were written before the results were read and hold whatever they are, and Section 8.1 still applies to every
symbolic metric used in RC1. Limits already listed in Section 8.2 (items 16, 17, 19 and 21-23) are not repeated.

**Design**

1. **One frozen build.** Every RC1 run (offline entries, RP-031 and the paid supplement) used the frozen build
   3190b5597. Not every registered entry ran (Slot H). Later lines ran on other builds: T2 on the reserve build
   8555d5e46, O and O-min on 65bcd68d7, and the E32 re-analysis on a writer fix (c268946b9). Each is labelled by build
   and never pooled with RC1. The P lanes ran on the builds their rulings name, each labelled by build.
2. **Development material, not a withheld set.** The tuning prompts and the MIDI-lane briefs were written by the
   project's research session, an AI agent of the same model family as the model under test, which knew the
   hypotheses. Wording that favours one arm cannot be ruled out, and its direction is unknown. Arm C's instructions came from the prompt kit, which had been tuned on these same 30 prompts; arms A, B and D used another text. P1 and P2 briefs came from a
   separate isolated brief-writer session that saw no run output (rulings §85-§86).
3. **Entries are not independent.** They share one build, one host and the same fixtures. E13 and E56-E58 were to share one regenerated corpus, but the frozen build could not read it, and none of them
   gave a result (item 42). E11's pools are engine seeds of one plan. E31's
   album briefs are built from 24 songs, and neighbouring briefs share 5 of 6 songs. Two pairs of the 24 songs are related too: main-02 and main-03 share the intervals and rhythm of one theme, main-13 and main-15 the intervals of another. E04 does not count these pairs as unrelated songs; the tests over 24 songs count all 24 (E09 and E17 gave the same result without the related songs).
4. **Order and load confounds.** In RP-031 arm C ran after arms A, B and D in every block, and the repeat samples C2
   and var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium cells. A change at the
   provider over those hours cannot be told apart from a difference between arms. This was found from the request
   times before any adherence value was seen, and it applies to every arm comparison in Slot G (rulings §190). A later look at three lines that sent the same single-plan requests over about a day gives no clear answer about a change over time (59, 43 and 60 of 300 plans accepted; middle minus last line -5.7 points, 95% interval -11.7 to +0.4, plans treated as independent). It was done after the results were known and does not test the hours inside one block. R-3
   ran in three segments, and two MIDI-lane songs ran inside its pause. Offline entries ran beside paid lines and
   development agents working on other branches, and from 2026-12-10 beside main-branch builds and gates, by rule outside the
   quiet windows, although some overlapped E15 (item 65; CLAUDE.md owner amendment, ~13:20 EST; item 41); timing entries were moved to a quiet window after
   E15's third attempt ended under load with a logged timeout; the real cause was the bundle failure that also ended the fourth
   attempt (item 69; rulings §172). The stopped E39-r2 attempt sub-ran E06 and E29, both quiet-window
   entries, beside the paid lanes; those sub-runs are not records of either entry (rulings §94-§96).
5. **Arms that do not differ as registered.** In E31, arms B and C realise the same songs and both carry a bible, so B
   equals C by construction; the registered shared-bible contrast cannot be produced. In the later O line, O changes
   several settings at once and cannot isolate one cause, and the song context in role turns can differ between O and
   O-min.
6. **One model id, one route per line.** Paid lines used one pinned model id (`claude-opus-5-5`, as listed on
   2026-12-09) and one route and template per line; arm C's template differs from that of arms A, B and D (Section 6, Slot G). Results may not hold for other models, versions, routes or
   effort settings, or for another wording of the same instruction: in a study of 20 models, most of them small open ones, rewording changed both scores and rankings (Mizrahi et al. 2024).
7. **The next study is not registered.** An earlier draft of the 400 USD study used the share of eight-bar
   windows accepted on the first attempt. That rate is computed by the product's own validator, which the tool arm
   can also call when the draft check is offered (item 11), so it partly measures compliance with the grader. The latest draft scores the exported MIDI with a check
   independent of the product, under one equal resource ceiling for all arms. It is a draft, not registered and not
   sealed (Section 10.3). RC1
   and the earlier pilots used the older, grader-based framing and cannot answer a complete-song question.

**Measurement**

8. **One General MIDI render.** Listening excerpts are rendered with FluidSynth and one SoundFont (FluidR3_GM). The
   renderer matters for what is measured: on a second General MIDI set the loudest pitched track changed in 6 of 16 made-up songs (exploratory, `research-review-audit/two-sound-sets-1223.md`). Its effect on listeners is untested. Levels are matched by RMS; integrated loudness is logged as a
   check only.
9. **The listening packet uses a newer development build.** The packet tool (render, blinding, loudness) does not exist on the
   frozen build; that build has only a library for blinded packages (MG-284), with no program that runs it and no integrated loudness. It is a new backlog feature, and the packet is to be made from a hash-pinned copy of
   that build, labelled "exploratory listening; round8 build, not main". The songs come from the frozen and later
   lines; only the packaging and render path are newer. The session cannot start until that tool passes its own
   tests (rulings §66, §67). The session was not held (Slot L).
10. **Fields not recorded.** Turns per role loop, the role on each send and a budget-token counter are not in the run
    records (only the total of calls per role is recorded). T2's reduced caps are therefore inferred from wire-log dispatch values and treated as an upper bound,
    with a sensitivity row without them.
11. **What "tools" means depends on a flag.** In the frozen code the harness song readers and the draft check are
    offered only with `--rich-tools yes`. With `--rich-tools no`, the tool arm gets only the three `evaluate_*`
    critique tools, which return metric values and overlap with the guards. Any statement about tool access, in RC1
    or the earlier MG-375 runs, names the flag and the offered list; the exact list for the 2026-12-02 medium run is
    unverified. No MCP claim is made for these in-process tools.
12. **Arm B's tool route, as registered.** Arm B's tool route ran under the registered tool-iteration bound
    (`--tool-iterations 2`): when the bound is reached without a plan, the loop ends with an error (`tool.loop_limit`). Any statement about arm B describes that route as registered,
    not tool access in general; a route that stops at its bound shows a route limit, not evidence against tools. The
    per-protocol C vs B row is not estimable by ruling (rulings §20.7). In the runs, 119 of the 120 arm B cells ended at the bound (30 of 30 in RP-031 and 89 of 90 in R-1); the other
    was a provider usage-limit refusal. None gave an accepted plan. The refusal counts as operational missingness (rulings §182).
13. **The same model id may not mean the same model later.** The run asks for the pinned id and records the served id; that
    the two are equal was checked afterwards from the logs, as strings only. Whether the model behind an id stays unchanged cannot be checked from the records, and
    hosted outputs often differ even at temperature 0. X8 replays answers recorded on 2026-12-01/02 under the same Claude id string (and
    one Qwen build); whether the model behind that id changed since cannot be checked, and
    the regenerated corpus may come from a later snapshot, so RC1, X8 and the next study cannot be assumed comparable
    on the model step.

**Analysis**

14. **Newcombe interval mislabel.** The stats library and its C++ port compute Newcombe's method 8 (plain phi) under
    the label "method 10", and their test and the engineering backlog's stats oracle repeated the same formula until it was corrected on main on 2026-12-11 (MG-1129, recorded pass 2026-12-12), so neither could catch it.
    No RC1 registered entry calls the function; the paired-binary entries use exact McNemar. The one affected
    interval, the post-RC1 T1 study, is re-labelled method 8, with a method-10 recomputation beside it (Section 6.4).
    Every later line that uses the RC1 code reports method 8 under that name; a method-10 value for a study appears only
    as a labelled recomputation beside it. The three pooled rows in Section 6.4 give method 10 only, because they were
    computed later with the corrected code.
15. **A validity guard can stop an entry.** E52's registered guard refused the cluster bootstrap: 10 clusters
    against a minimum of 12 (item 67, Slot H). No general check compared each method's minimum with the planned n
    before sealing.
16. **Definitions fixed during the runs.** Some analysis rules were fixed after runs began but before the values they
    govern were read: the arm C cell rule for route failures, the attempt and refusal rules, the T2 field map and the
    corrected reduced-cap rule. Four exposures are disclosed. One agent's screen showed one stage-2 cell's metric
    fields, unrecorded; T2's per-attempt commit counts were read while T2 ran; one doc-only agent displayed the
    outcome field of six registered entries, whose analysis was frozen before they ran; and another tallied cell
    status values in six paid folders and saw a role-result token. The values were not recorded or used. No
    registered rule changed after any of them; we cannot prove that no later wording choice was touched by them.
17. **Route failures are classified by a rule.** A provider error after a plan was proposed (for example HTTP 503)
    is a route failure, not a plan refusal. It is not resent and is not counted as a failed plan in the refusal
    tally; in arm C it follows the arm C cell rule (rulings §20.6). A different rule would move cells between the
    failed and route-failure counts.
18. **Null and negative results get equal weight.** Null and negative RC1 results, and entries that did not run, are
    reported in Section 6 with the same prominence as positive ones; a final unresolved disposition is reported with
    its reason. *Null results:* E03 (dead zones in swing), E10 and E17 (no difference distinguished); the E32 re-analysis on a
    corrected build also missed its criterion. *Against the criterion:* E41, E49, E59 and E64. *No result:* the 7
    entries not run and 10 not estimable in Slot H. *Paid lines:* arm B gave no accepted plan in 119 counted cells, and 736
    of 1,064 counted paid cells failed (1 of the 1,065 planned is excluded; for the reasons see Section 6.2, Slot C). *Fixed by design:* E11, E34, E36 and E60, E65's count of silent fallbacks, and the zero of 80 of the 83 codes in E50's main comparison.

**Process**

19. **Deviations.** The deviation log grew during and after the runs (items 36-75, Table 11; items 32-35 were fixed before any paid call). Owner-approved changes include the
    pinned model id instead of a live selection, arm C admitted on measured cost, extra exploratory paid cells, MIDI
    lines on an unfrozen build, the release of held corpus entries and the E32 re-analysis. Items 43-75 were written during or after the runs. Those that touch RC1 entries are 46, 49, 52, 54, 65, 67, 69
    and 71 (E15, E26, E32, E39, E44, E52), 66 (the early end), 68 (arm R), 70 (reproduction order) and 72 (secondary results). 73 and 74 concern the Linux step, and 75 the spend total and the account of E15. The others concern the later studies.
20. **Drivers changed after protocols froze.** T2's pinned driver was replaced twice (a spend read, then a rerun
    option) and T1b's once, and the key-switch matcher was widened mid-lane. Research diffed each change; none
    altered what was sent, the caps or the order.
21. **Stale operator-log fields.** From 2026-12-09 21:37 the operator log's concurrency field repeats one start-time
    value, and early entries name the paid line at their start only. Which paid
    lanes were sending while an entry ran was therefore taken from the request times in the wire logs:
    `paper/experiments.md` Section 5.7 lists them for all 50 run lines, and 38 of them overlap a paid lane.
    *Inputs seen before:* `paper/experiments.md` Section 5.6 lists, for each of the 42 entries, which inputs an earlier
    study or development had already seen; for 16 entries no earlier use is recorded, which does not show that there was
    none.
22. **Key switches and attempt-2 reruns.** The evidence lane rolled from key 1 to key 2 once. On T2, key 2 refused
    22 rows for credit before any token; by the owner's rule they were rerun as the same cells on the next key as
    attempt 2, which replaces the protocol's "not rerun" rule. A cell's outcome is its last attempt that reached the
    model, and attempt 1 stays in the log. Later lines follow the per-lane key map (rulings §86, §87): the frozen ring
    on key 3 switches only to key 5, and only after O, P5 and P2 have ended; P1 (key 4) and P2 (key 5) never switch,
    and a refusal on a lane's last key ends that lane, its unsent songs reported "not run (funds)". Refused cells are
    rerun only as the same cells on the next allowed key. *As run:* three lines switched keys after a refusal. R-1 moved from key 1 to key 2 after a usage-limit refusal; the refused
    cell is excluded as operational missingness (item 12; rulings §182). T2 moved from key 2 to key 3, with 22 rows rerun. The P3 seed-34 line moved from key 3
    to key 5 after a credit refusal, with 1 cell rerun. After the host restart of 2026-12-11, 2 cells in flight were
    rerun (one P1 row and one P3 cell; item 64). No paid RC1 cell was
    rerun after it had reached the provider; one RP-031 start (arm C, P001) was refused before sending and started again.
23. **Booked cost differs from billed cost, and a gap is unreconciled.** The spend ledger books worst cases, and the
    key ring and the share book failed results differently. We report billed cost from the wire logs, with
    booked-not-billed amounts beside it. The research, engineering and reserve shares exceed the key-ring total by
    about 12.57 USD: about 4.20 is T2's 22 zero-token credit refusals, booked but never billed; the other
    about 8.37 USD is unexplained (two parts, about 6.40 and about 1.97 USD). It is reported as "unreconciled, under review", never as zero (rulings §62). The gaps per key in
    Section 8.2, item 20(j), compare the wire total with each key's ledger. They measure something else and do not contradict this figure (rulings §183).
24. **Lost or overwritten attempts and false stops.** Earlier R-5 rank attempts wrote the same folders as the final
    run and were overwritten. R-3 had one 39 s false stop, and T2 one false stop with nothing sent; both came from
    driver process checks.
25. **Readiness gaps known before the freeze.** E31's `auto log` fault was on record in a fixture and an equivalence
    note before the freeze but was not carried into the entry text or the readiness matrix. No readiness step ran
    every arm end to end or checked that registered arms differ on the build.
26. **T2 closed at 6 of 24 blocks.** The launch command set blocks 1-6, so 24 of the 96 planned rows ran; no cap, time
    stop or alarm cut it short. The range was set before any T2 result existed, but research learned that the range
    was short only after a "complete" report and after reading the result. Blocks 7-24 had not started when the
    owner ended the experiments, and are recorded as not run for that reason (item 66; rulings §175). A ruling of
    2026-12-10 gives another reason: research closed T2 at 6 blocks, because adding blocks would follow the result (rulings §56).
    Both reasons stand on record. T2 is reported as "24 of 96
    planned rows; the block range was set at launch", and its power is well below the protocol's plan.
27. **E44 is not run of record.** Its recorded calls and gate finished, but the analysis step hit the runner's 900 s
    bound. The not-run status stands (status fixed by ruling before T6; rulings §69, §72). The
    owner-approved analysis-only rerun (item 49) is reported beside it, never in its place; E44 is a census entry, so
    no Holm term changes. The rerun's record: analysis-only rerun at the
    same 900 s bound timed out (rc=124) with no build load; no output (rulings §79).

**External validity**

28. **One host; same-host recomputation is not reproduction.** Every RC1 run used one Windows PC. Step W recomputes
    the reported numbers on that PC with the same frozen binaries; it checks repeatability, not independence. The
    build is not byte-reproducible, so the frozen binary bytes are the only exact identity of what ran.
    **Only the Linux step has been completed and reviewed (2026-12-15), on the same PC;
    step W on Windows and the macOS leg have not started.**
29. **Narrow material.** Thirty tuning prompts, twenty MIDI-lane briefs and the P-lane brief pools, written by agent sessions, in Western popular,
    jazz and art idioms. Nothing is known about other briefs, styles or traditions.
30. **No people and no production use.** No
    listener, musician or producer took part, and no use inside a DAW was tested. The render is inspection audio, not
    a production sound.
31. **Later lines are outcome-informed.** T1, T1b, T2, RR, O, O-min, plan16k and the production and cost lanes P1, P2,
    P3 and P5, and any E32 rerun, were designed or changed
    after earlier results were known. They are exploratory pilots for design input, not evidence for the paper's
    claims (see also item 26 and Section 8.2, item 23).

---

## 9. Claims not made

This internal report does not claim:

1. That MidiGenesis makes better music, or music of any stated quality, coherence or creativity, alone or against
   any other system.
2. That a plan language beats direct note writing by an LLM. No such arm ran at matched budget.
3. That a plan which validates or compiles is correct, faithful to the brief, or realised as written (79 of 183
   accepted X8 plans held constructs the compiler validates but does not generate).
4. That models write valid MGL unaided, or any success rate for the product. X8 is conditioned on earlier acceptance,
   with up to two repair turns where the product allows one.
5. That roles, tools, critics or several agents help. Apart from the paid supplement's arm C against arm D, designed
   to match arm C's median cost (measured medians per brief 0.579 USD for C and 0.682 USD for D, but probably several times more for D on the plan alone; Section 6, Slot G), those comparisons did not run at matched budget. The tool lines of T1, T1b, RR and
   the O-min pilot are exploratory studies on development briefs (Section 6.4), not such a test. Arm C against arm D did not show
higher adherence, and it compares only the plan step, so it is not a test of roles either.
6. That Claude and Qwen, or any two models, differ in ability.
7. That any metric measures musical quality, or that Pareto or composite selection picks better pieces. The weight-profile
   composite is not a quality measure here: in E59 it placed trivial patterns above all 24 test songs, and scored later on the 7 metrics that every item has they still win more often than they lose (Section 6.2, Slot E).
8. That the plan/engine split causes any result. No ablation isolates it; E02 removes only the plan's section blocks.
9. That realised plans have long-range or album-level structure that a listener would perceive.
10. Determinism beyond one machine and build, or for the LLM step. Accepted LLM results are recorded but not shown to be
    reproducible: hosted API outputs often differ at temperature 0. In RP-031 the same request, with the provider's default sampling, did not give the same plan twice: none of the 95 pairs of accepted arm D plans for one brief had the same hash. Local Qwen repeatability is untested. The
    planned macOS A-ind leg (deviation item 39) has not run. It would not test this limit directly: it reruns RC1
    offline entries, not X1 or X8, on another build and CPU architecture, under tolerances, not byte identity.
11. Independent reproduction. Same-team reruns are repetitions, not reproduction. No independent-group reproduction
    exists: every step (Linux Track A, done; W and macOS A-ind, planned) is run by the same team, and A-ind is an
    independent host, not an independent group.
12. Edit safety beyond the paths tested (one CLI principal in X4; one-note edits by command line and MCP in E06), or safety of AI-proposed edits in general.
13. A privacy guarantee, or that no data leaves the machine, beyond what a run observed.
14. Tamper-evident provenance, or note-level attribution of who wrote what.
15. Originality, freedom from memorised melodies, or legal non-infringement.
16. Novelty of the architecture as a whole, or that any component is "first". Prior art exists for each part.
17. That literature about other systems is evidence about this one.
18. That any RC1 result is confirmatory, or that a registered primary "supports" a claim beyond its exploratory
    estimate.
19. That simulated, AI-assisted reviews are peer review.
20. That RC1 data are a fresh test set for the 400 USD study. Data seen in RC1 are never reused as a holdout.

21. That the later exploratory studies (T1, T1b, T2, RR, protocol O with its O-min pilot, plan16k) and the production
    and cost lanes P1, P2, P3 and P5 confirm, replicate as a
    test, or extend any RC1 result. They are separate studies and are never pooled with RC1.
22. Any listening result. The owner's blind session was not held (Slot L); one listener's counts would not be general
    listener evidence or a measure of musical quality.
23. That E32's corrected-build re-analysis or its planned rerun is a frozen-build result. The run of record stays as
    recorded beside them.
24. That the 400 USD study is registered or has any result. It is a draft, held by the owner on 2026-12-11 and not started (Section 10.3).
25. That the registered reproduction check (E26) ran or supports any reproducibility claim. It was not run, for the
    reason given in Slot H.

The "400 USD study" is the later study named in the abstract. Technical report Section 9.3 gives the evidence notes behind some of these items.

---

## 10. Open tests and the planned 400 USD study

Sections 10.1 and 10.2 list tests this report could not run. The planned 400 USD study, as written, does not run these arms or reruns
(Section 10.3). Its latest draft has a tools-on against tools-off
contrast, which is not the tool-grounded diagnosis arm of Section 10.1. It scores its own endpoints on realised notes, which touches Section 10.2, item 3 only for its own
briefs. The tests stay open for later work under a separate approval.

### 10.1 Arms that did not run

Eight arms of the analysis plan could not run (technical report Section 8, Table T11). Five need provider calls under an approved cap or
a product feature: direct-notation LLM writing against MGL plus engines and against engines only, roles against a
budget-matched single agent, tool-grounded diagnosis, a matched Claude-Qwen comparison with pinned model versions, and
an album-level plan (the pinned build had no album layer; the album claim C18 is a design proposal, and RC1 entry E31
could not estimate its registered contrasts on the frozen build). Three are deferred: persistence under power loss (RC1 entry E08 covered
killed processes only), a traffic-capture test of the network boundary, and error rates of the reference-overlap screen on real music (made-up pairs were measured later, technical report Table T11). X8 covers a sliver of the first
arm at no cost, recorded plans against the offline parser on declared attributes; the direct-notes arm remains
blocked.

### 10.2 Planned reruns and deferred tests

1. Run the blocked provider arms (direct notes, roles, tool-grounded diagnosis, model comparison) under a separately
   approved cap. Use matched budgets, several runs per cell, pinned model versions and the product's repair limit. The
   400 USD study does not include them (Section 10.3).
2. Run the parts of Table 10 that RC1 did not cover (Section 5.9) under a new plan committed before the runs, and extend X6 and X7 to X8's recorded plans
   and to a random floor as outside reference groups.
3. Score realised (not declared) attributes and the sections and chords a brief requests.
4. Add an in-process metric harness for all metrics in the current registry (124 in `docs/metrics/metric-registry.json` on main at fc78084ba, 2026-12-06; 153 at 39b9708ea, 2026-12-22; 110 at the pin f30c9b8d and in the unpinned inventory), and repeat X1 and X8 across machines and compilers.
5. Run the deferred tests (power loss or failed writes to disk, traffic capture, reference-overlap screening; for traffic, an
   operating-system egress capture of one offline and one declined-consent run is the cheapest test), and check SeraEdit and M6(GPT)3
   against their versions of record.
6. Backlog, under separate approval: run E26 as a post-release reproduction run (rulings §98); profile E44's analysis
   step offline on a copy to tell a slow step from a hang, a diagnostic that never feeds the RC1 record (rulings §79);
   and the exploratory E32 rerun of Slot E line 3.

### 10.3 Candidate questions

**Status on 2026-12-12.** Families F1 and F2, the 28 USD pilot and the funding-trigger rule described in this
subsection, its table included, belong to an earlier draft and are kept as a record. On 2026-12-10 the owner answered the open choices of a newer
draft and confirmed that the old funding rule does not apply to it (rulings §107, §123). The newer draft
(`research-review-audit/agents-1210b/b105/part-1-design-v7.1.md`) asks one question: on fresh briefs, does access to typed
musical tools raise the share of songs that pass independent checks, against the same plan-only workflow under equal
maximum resources? It is labelled exploratory and has its own pilot and funding rules. It is not registered. The owner held
it on 2026-12-11, and it had not started when the experiments ended (item 66).

The questions in this subsection are untested hypotheses. The design facts below describe a plan; no part of the study
has run. The study is a draft: its design and primary are not registered and not sealed, and its primary is being
reconsidered (below). What is sealed is only the funding-trigger rule (`research-review-audit/study400-funding-triggers.md`
at aa9786350, with amendments 001-004), which decides whether a paid family is funded and fixes no primary or endpoint.
No money is committed. The owner approved a cap of up to 28 USD for a
paid pilot, to be spent only after budget activation (O17, the owner's separate budget activation in the readiness
tracker, `candidate-studies.md` Section 7). The owner approved a staged plan with two families on one
set of fresh briefs, then chose to run it as a pre-specified exploratory study on development briefs (2026-12-09). On 2026-12-10, after RC1 was declared a dry run,
the owner steered the study toward typed musical tool access: whether the product's in-process song tools improve full MIDI songs. Research proposed,
as a candidate single primary, tools against plan-only on full songs with the same model, briefs, budget and seeds,
after the tool route's loop-limit failure is fixed and qualified in the next engineering round. The newer draft follows this steer. No
primary is registered; any change is recorded in a dated amendment before any outcome is read or any study money is spent. The F1 and F2 design
below is the earlier draft; its scoped-regeneration question is left for a later
study. The O-min pilot and the T1b and RR bench lines are design input only (Section 6.4). There
is no withheld set. Every brief is written by the project's research session, an AI agent session (Claude Code) that
also wrote the request templates. That agent is of the same model family as the model under test, so briefs and answers
may share wording habits, and it wrote this report, knows the planned engineering backlog changes and will write the briefs
knowing both; the direction of either effect is unknown. Before the freeze the briefs will be checked for overlap with RC1's tuning prompts, the
product's prompt kit and the request templates, but not with RC1's holdout prompts, which stay sealed. The session freezes the list by its sha256 before the free pilot A5 (the free engine-only pilot below) if the list is ready, and in any
case before it reads any A5 output and before the first paid pilot call; the report gives the freeze date against A5.
The list order comes from a hash of the frozen list. The author could compute that hash before freezing, so it could in
principle have reworded briefs to change the order or which briefs fall inside n; nothing prevents this. F1 (CS-11)
compares engine-only (no model) basic regeneration (B) with the same generator given declared context (C), at 0 USD; its
endpoint is chosen after A5, a free nine-brief engine-only pilot. F2 (CS-1 with CS-2) is the paid family: scoped
regeneration under locks (S) against whole-song regeneration (W) and against the same scoped request without locks
(S-nolock), on the note edits needed to reach an acceptable export (E). E counts note insertions and deletions, a
changed note counting two. It is a fixed repair price, not a model of an editor's effort. Both this count and the check of locked notes (P) compare exact note tuples (track, pitch, onset, duration, velocity), so a one-step velocity change counts, while tempo, controller and
chord-symbol changes are not seen. Each contrast is reported as a paired difference
with a 95% interval, led by the difference in the share of acceptable exports; p values are descriptive, with no
multiplicity family. A paid planner arm D for F1 is held until A5. The study's arms B, C and D are not RC1's arms C and
D. A paid pilot runs on 10 development briefs, within 28 USD. The sealed funding-trigger rule then gives "Release": under it no paid
family is funded by the rule and its held money is released, because no withheld set exists. The owner's one decision record can still override that outcome: a paid block runs only if the
owner chooses it there, on arithmetic planned to be fixed before A5, at a planned 60 to 150 briefs.
Results will hold for this list of research-written briefs only. No main-list brief carries a user-written theme: every pitched track takes its melody from an engine, so the study
does not cover edits to themes a person wrote. The briefs are written before the next engineering round changes the engine. They are re-checked on its qualified
release, and a brief that then fails is dropped in list order and never replaced, so n can shrink. The candidate register (`candidate-studies.md`) keeps
the other questions below. In every candidate the unit is one brief (or one album); seeds, repairs, tracks and files are
nested in it, and endpoints would be measured on realised notes by an independent checker, never on declared metadata.

| Candidate | Question | Status in the register |
|---|---|---|
| CS-1 Scoped vs whole-song regeneration | When a user asks to change one part of a song, does scoped regeneration under locks need fewer note edits to reach an acceptable export than regenerating the whole song (H2, the headline estimate), and does it keep locked material intact more often (H1, a secondary estimate)? | Family F2 (paid), exploratory. Paired differences with 95% intervals, led by the acceptable-export share; planned, subject to the owner's funding decision: runs only if the owner funds a block at the decision moment |
| CS-2 Locks vs scope instruction only | Is any scoped benefit due to the workspace locks, or only to telling the model the scope? | Family F2, exploratory (S vs S-nolock on E); run only if two pilot counts allow it: the within-arm noise count (trigger T3) and the share of lock refusals (trigger T4). These are not the studies T1 and T2 |
| CS-3 Plan-first vs direct notes | Do briefs meet more independent explicit constraints when the LLM writes an MGL plan that the engines realise than when it writes notes directly? | Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set); needs a direct-notes arm and its validator |
| CS-4 Plan vs seed vs engine | How much note-level variation comes from the plan, the seed and the engine family? | Candidate; a 0 USD option. Seed against engine and theme: exploratory answer for 28 plans on a later build (RP-729); a plan changed the metrics more than a seed did (Section 5.8); how the variation splits between plan, seed and engine is open |
| CS-5 Located repair vs resampling | After a failed plan, does one located repair fix more independently checked constraints than a generic repair or a fresh sample at equal cost? | Partly answered after the runs, for accepted plans against a fresh sample only (Section 7.2, Revision). Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set) |
| CS-6 Tool grounding | Do read-only tools help the model locate planted musical faults better than no tools, or than the same facts pasted into the prompt? | Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set) |
| CS-7 Roles vs single agent | Do coordinated role agents reduce cross-track constraint errors compared with one agent following the same role partition at the same token budget? | Precision study only; rejected as confirmatory (over the cap) |
| CS-8 Metric validity | Which metrics respond to their stated construct, stay invariant where declared, and agree with an independent checker on material the system did not write? | Candidate; 0 USD; must finish before any paid study scores outcomes |
| CS-9 MIDI interoperability | Do exports read back identically through independent parsers and named applications, and which events are lost? | Candidate; 0 USD |
| CS-10 Workspace integrity | Under crashes, stale revisions and concurrent edits, does the workspace refuse what it should, accept legal edits and recover every committed revision? | Candidate; 0 USD. Parts have exploratory answers: stopped processes (E08), built pairs of edits (RP-543, Section 3.6) and reading stored versions back (RP-545); a power cut and real disk errors do not |
| CS-11 Basic vs contextual regeneration | With identical locks and the same generator, does contextual regeneration do the requested edit better than basic lock-and-replace? | Family F1 (0 USD), exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules |
| CS-12 Tool use on full songs | With the same model, briefs, budget and seeds, do full songs made with the product's in-process musical tools meet more independently checked constraints than plan-only songs? | Close to the question of the newer draft (status note above); not registered, not started |

**Rejected designs.** The register rejects pooling RC1 with the new study or using RC1 effects as confirmatory evidence;
choosing questions by RC1 p values or by attractive songs; reusing RC1 tuning or holdout prompts as evaluation briefs;
counting seeds, files or repair turns as independent units; product metrics as primary endpoints without an independent
checker; an LLM judge as the primary endpoint; human listening as a confirmatory primary (a later blind listening by the owner is a private check and is not cited); an album study (about 45 USD
per album pair, so 10 album pairs, about 450 USD, exceed the cap); any design under 60 briefs; n above 150; a second paid study beside the
chosen design; and using any outcome of the study itself to decide whether to fund its paid family, beyond the pilot's
trigger values (cost, technical failure, the within-arm noise count T3 and the lock-refusal share T4; none is a contrast
between arms). The paid block, if funded, is planned at 60 to 150 briefs.

**What RC1 may inform.** RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per cell, the
share of cells the request guard refused (a cost refusal, not a lock refusal) and within-arm test-retest may appear only
as labelled sensitivity rows beside the funding triggers. They never change a trigger value and never set n. No contrast
between RC1 arms, effect size, p value or sign of an effect is read. RC1 had no matched W or S-nolock arm. The study
reports intervals, not tests. Under the protocol's assumptions (not data; the true values are unknown), at n = 100 the
95% interval for the difference in the share of acceptable exports would be about 0.10 to 0.26 wide in all (about plus
or minus 0.05 to 0.13), depending on how often the arms differ (discordance D of about 0.07 to 0.43; normal half-width
1.96 sqrt(D/n), which tracks the Newcombe method 10 mean half-width within about 0.006: research grid in
research-review-audit/agents-1210b/b85r6/part-7-8.md section 8.2 and research-review-audit/agents-1210b/b98/part-2-stats.md). A modest share of refused scoped plans can move the H2
estimate to zero or past it. An interval that includes zero will be reported as compatible with no difference and with
differences up to its ends, never as equivalence. The free F1 contrast is limited by how few briefs differ between arms,
not by money: at n = 100 its interval would be about 0.06 to 0.14 wide under the same assumptions (D of about 0.02 to 0.13, same formula). RC1 data are never a
test set for the 400 USD study (Section 9, item 20). The same holds for the later exploratory studies of Section 6.4:
they inform feasibility and mechanics only, and the study uses fresh briefs and seeds.

---

## Reproducibility statement and artifact availability

The product source is in the project repository (public on GitHub, read on 2026-12-22; there is no release, and this report has no public URL of its own) at pinned commit `f30c9b8d`, under the MIT licence.
The scripts, briefs, both analysis plans, the deviations file and the manifest were added later; at commit `8bd57d25e5` all 12 scripts match the manifest. The
run logs are in the private results repository; executables are identified
in Section 4.2, and run outputs, kept in the same private repository since 2026-12-12, by the hashes in `artifact-manifest.json`. Commit ids in this paper were re-pointed on 2026-12-05 after a rewrite of the
repository history that gave every commit a new id with source content unchanged; the frozen preregistration and
X8 analysis plan cite the new id of the same pinned build as well. X8's 187
inputs are hashed in `paper/exp/x8-results.json`; `x8_run.py` and `x8_analyze.py` regenerated its results until the inputs were lost (deviation 23); the hashes remain
and would verify a restore. Before the loss, a same-team repetition by a second agent session (not an independent
reproduction) reported that it reproduced those results byte for byte; its working note is not in the repository, so that match cannot be verified from the repository. Every deterministic result (X1, X4 and X5) is a count the scripts recompute; X8 measures 1-4 were recomputed the same way
until their inputs were lost (deviation 23), and can be recomputed again only from a hash-verified restore; the model step is not shown to be reproducible (hosted outputs often differ at temperature 0, and local Qwen repeatability is untested). Outside readers cannot yet
re-execute the study: run outputs are in a private repository and the release tag is on hold, so the claim rests on
same-machine repeatability. Technical report Section 11 gives the continuous-integration hash agreement, the fixture line-ending hashes, the artifact gaps and the licence classes. Its Table T12 says which object each hash in this report covers: a Git blob id, a source-register PDF sha256, an archive index sha256, or the bin-root manifest (`cddd8b152` is a commit id; the manifest it adds lists the sha256 of all 46 frozen release files). A match between two recorded hashes is not a check of the bytes. One file in the private backup copy of the PDF cache is empty and is to be replaced by the owner; the audit located
the source of every counted link in the hashed working cache. The review and audit records cited here are named by commit. The planned documentation cut may remove them from
the working tree; Git keeps them.

**What is stored for RC1.** The private results repository holds, with sha256 lists that were checked at commit 7f0a854c2, the 46 frozen release files, the build record, the recorded calls and songs of the 35 offline entries that ended with a valid outcome (Slot C), the scripts that ran them, and the request logs, scores and statistics of RP-031. Two things are missing. For 29 offline entries the log does not name the outer script. The 71 paid lines of RP-031 have no program hash or key label per call; the program is known from its fixed path and from equal file checks before and after. The two scripts that ran stage 1's arm C are stored at commit 030eb1f09. From these files one number was derived again for each of 11 reason families, and the three RP-031 tests; all equal the stored results (`research-review-audit/record-trace.md`). The record lets the authors run each step again. It is not yet enough for an outsider, who has no access to it.

**Where to check the RC1 results.** The result records (one `result.json` and one `manifest.json` per entry) are in
`docs/lab/engineering/rounds/round6/results/` on the branch `research/paper` and at commit 6486ee3b9. Since 2026-12-12 the main branch
holds the same records, and its registry shows the recorded outcomes. To rebuild the tables or compare a rerun,
check out the frozen commit `3190b5597`, put the records of 6486ee3b9 in that folder, and run the commands there.
Include the folder's `.gitattributes`, and work in a clone with `core.autocrlf=false`, so that the files keep their
recorded bytes.

**Linux step, outcome (reviewed 2026-12-15, rulings §220, §221, §235, §237 and §257).** Same computer, same project team, zero paid calls, so it is not an
independent reproduction. The programs were built for Linux from the frozen commit without a patch.
- *Own tests on Linux:* 200 of 202 passed at the first attempt and the other 2 in a labelled rerun; 5 were not run (E15, Windows only) (rulings §212, §213).
- *Paid runs, recomputed from saved plans and outputs:* the 1,670 songs, the difference files, the paired tests and the Holm adjustment are
  byte-identical. The model's answers were not asked for again, so the model step is not reproduced.
- *Offline entries, recomputed from stored outputs:* 35 of 35 results are byte-identical once the runner's own fields (times, paths, host) are taken off, 34 at the first attempt and E41 in a labelled rerun, because earlier attempts read copies of three
  input files with other line endings (rulings §217, §220). Ten of the 35 have no estimate in the record and have none here.
- *Offline entries, run again, main group (30):* all ended with the recorded outcome. In 27 every result value is equal, two of them
  (E05, E10) in a labelled second attempt after our own check had stopped the first. E02 is equal within tolerance (five values differ by at most 1.1e-17).
  E01's main comparison is **not reproduced**: it compares two Windows builds, and Linux has only one of them. Its release,
  repeat and perturbation arms are equal. E08's main result is equal, but ten values that depend on timing differ.
  Eight of the 30 have no estimate in the record and have none on Linux.
- *Offline entries, run again, timing group (5):* all five ended with the recorded outcome. E06, E29 and E41 are equal in every value (E29's 3,864 songs too), and E46 in every compared value (its timing values are not compared). E49's outcome and main result are equal, but three counts of one secondary arm differ (1,067, 2,489 and 1,422 against 1,069, 2,507 and 1,438); the differences lie in 4 of the 336 calls, exactly those that start from four files whose line ends differ between a Windows and a Linux checkout. No run tested whether this is the cause, so these three values stay **not reproduced**.
- *Not run on Linux:* E15, E26, E32, E44 and E52, which have no RC1 result, and the two entries on the sealed set.

**Planned reproduction order.** The RC1 build is not byte-reproducible: one rebuild of the same commit, on the same PC in another folder, gave different bytes for 7 of 8 tool binaries; whether the folder is the cause was not tested (the T017 rebuild,
`paper/v2/reproduction-rules.md:76`).
The frozen bin-root bytes (manifest cddd8b152, 46 files) are the only exact identity of what ran. The owner first fixed the order Windows, then Linux, then macOS. On 2026-12-12 at about 14:25 EST the owner put the Linux step first (deviation item 70; rulings §185). The Linux step
has been completed and reviewed; its outcome is above. Windows and macOS have not started, and this report predicts no outcome for them. On 2026-12-12 the owner chose to
sign off the evidence before reproduction, so no step is needed for that sign-off; the Linux step came first (rulings §179, §185). A mismatch
found later will be reported beside the result it concerns. Step W is a same-host recomputation (Windows, same
frozen binaries; deviation item 40). It would recompute every reported RC1 number from the stored outputs with the
frozen bin-root binaries, at zero paid cost, and would require exact equality; it is a repeatability check, not an
independent one. Linux Track A (deviation item 38) ran on the same host, same commit, alternate OS and toolchain
(Linux under WSL2), under frozen tolerances; it is not independent. It has three legs: dev fixtures, recomputation from
the stored outputs, and offline re-execution of the RC1 offline entries. Re-execution uses single-entry invocations
only, never `run-all` or another closure run. It covers only entries that have a run of record; E43 and E63 (holdout
sealed), E26 (not run), E44 (not run of record; its E44-r2-analysis line is reported apart and not re-executed as a
primary) and any other not-run entry are listed as not re-executed, and E39 is re-run only over staged
records, as in its run of record. macOS A-ind (deviation item 39) is an
independent host, cross-platform, same project team: the first independent-host leg, not an independent group. It would
use an unpatched build; a build that needs a platform patch would be reported as "not reproduced (platform patch
needed)", and its cross-architecture tolerances are fixed before any output is produced. Only the macOS leg would run on
a second machine. It changes the build and architecture too, and it does not rerun X1 or X8, so it would not settle the
single-machine limit of Section 9, item 10. None of the three is an independent-group reproduction (item 11). Some things no step can reproduce. Paid model calls are recomputed from the stored logs, plans and songs, never
sent again. Wall times are reported, never compared. The disclosed pre-run looks at registered material
(deviation items 27, 28, 30 and 31) and the seed overlap of item 26 stay. E26, the registered reproduction check,
was not run: the frozen runner needs live sub-runs over a set that includes sealed entries (rulings §97, §98). This
report makes no reproducibility claim from E26, and no reproduction leg recomputes or re-executes it. E26 is in the
backlog as a post-release reproduction run (Section 10.2). On the planned Windows and macOS legs and on the finished Linux step, a call that
hits an analysis timeout the record did not hit counts as a mismatch and is not rerun. The frozen build stores no
field for the 600 s request timeout, so that part of the paid provenance check rests on the run notes.

## Ethical considerations

MidiGenesis is meant for people who write music and want a model to draft or revise a symbolic plan that they then
edit; by design and in repository tests it is offline by default (no traffic was captured; Section 3.4), sends nothing to another computer until the person consents, and keeps the person's edits and locks
authoritative over model proposals, though locks bind roles, not callers (Section 3.6). Three effects lie outside what we tested. First, a studio that
drafts whole songs and albums can substitute for paid arranging and composing work as well as assist it; we measured
neither. Second, exported MIDI and MusicXML carry no mark that a model took part, so labelling AI involvement for
listeners and collaborators is left to the person; the project record keeps it. Whether transparency duties for
generated content, such as Article 50 of the EU AI Act, apply to plans and MIDI made this way is an open question on
which we give no legal view. Third, model-written motifs can carry
melodies from the models' training data (Section 9). The genre profiles and metrics encode Western tonal idioms
(Section 8), so defaults and metric guards can steer revisions toward them. We ran no study with participants. The
project owner's own blind listening session was not held (Section 6.4, Slot L).

## Statement on AI assistance

This internal report has no target venue. Facts: the research session that wrote the MGL
fixtures, analysis plans and scripts and drafts of this manuscript is an LLM coding agent (Claude Code) directed by
the authors; most of the audited product code was also written by LLM coding agents under the authors' direction; the
literature reviews, red teams, review rounds, the claims-versus-code audit and the simulated review panel of technical report
Section 10 were agent work, and X8's repetition check was a second agent session of the same team, not a person; X8's plans were
written by Claude and Qwen; no X1-X8 experiment called a model. The RC1 paid lines and the later exploratory studies
called Claude through the product's provider path (Section 6).

---

## References

**Preprint** marks works read only as a preprint (a preprint server or a non-archival workshop version). Provenance notes on how each entry was
identified and read are in technical report Section 12.2. The list also serves the technical report, which cites some works not cited here. Two works in the evidence record are recorded as contrary entries for claim C04-R1 but are not cited in the text, so they have no entry below: Tran and Kiela (2026, arXiv:2604.02460) and Xu et al. (2026, arXiv:2601.12307), both preprints.

- Sophia Abraham and Ben Bucknall (2026). Silent Updates: Measuring and Closing the Post-Deployment Disclosure Gap. AAAI/ACM Conference on AI, Ethics, and Society (AIES 2026) 9(1):72-83. doi:10.1609/aies.v9i1.43123; arXiv:2608.11803.
- Rishabh Agarwal, Max Schwarzer, Pablo Samuel Castro, Aaron Courville and Marc G. Bellemare (2021). Deep Reinforcement Learning at the Edge of the Statistical Precipice. NeurIPS 2021. arXiv:2108.13264.
- Kat R. Agres, Adyasha Dash and Phoebe Chua (2023). AffectMachine-Classical: a novel system for generating affective classical music. Frontiers in Psychology 14:1158172. doi:10.3389/fpsyg.2023.1158172.
- Junaid Akhter, Paul David Fährmann, Konstantin Sonntag, Sebastian Peitz and Daniel Schwietert (2026). Common Pitfalls to Avoid While Using Multiobjective Optimization in Machine Learning. SIAM Review 68(3):656-683. doi:10.1137/24m1658875; arXiv:2405.01480.
- Richard Allmendinger, Andrzej Jaszkiewicz, Arnaud Liefooghe and Christiane Tammer (2022). What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization. Computers & Operations Research 145, 105857. doi:10.1016/j.cor.2022.105857; arXiv:2106.03275.
- Torsten Anders (2007). Composing Music by Composing Rules: Design and Usage of a Generic Music Constraint System. PhD thesis (Music Technology), School of Music & Sonic Arts, Queen's University Belfast. https://strasheela.sourceforge.net/documents/TorstenAnders-PhDThesis.pdf.
- Berk Atıl, Sarp Aykent, Alexa Chittams, Lisheng Fu, Rebecca J. Passonneau, Evan Radcliffe, et al. (2025). Non-Determinism of "Deterministic" LLM System Settings in Hosted Environments. In Proceedings of the 5th Workshop on Evaluation and Comparison of NLP Systems (Eval4NLP 2025), pp. 135-148. doi:10.18653/v1/2025.eval4nlp-1.12; arXiv:2408.04667.
- Palvika Bansal, Rittika Jindal and Ruichong Wang (2026). A Strong Harness Narrows the Model Gap: A Comparative Evaluation for Legislative Document-to-XML Conversion. EMNLP 2026 workshop NLLP. arXiv:2610.19999. doi:10.18653/2026.nllp-1.17.
- Hal Berenson, Phil Bernstein, Jim Gray, Jim Melton, Elizabeth O'Neil and Patrick O'Neil (1995). A critique of ANSI SQL isolation levels. Proceedings of the 1995 ACM SIGMOD International Conference on Management of Data, pp. 1-10. doi:10.1145/223784.223785; arXiv:cs/0701157.
- Philip A. Bernstein, Vassos Hadzilacos and Nathan Goodman (1987). Concurrency Control and Recovery in Database Systems (Chapter 6, Centralized Recovery). Addison-Wesley, Reading MA (book; author-hosted free copy at Microsoft Research). https://www.microsoft.com/en-us/research/people/philbe/book/.
- Keshav Bhandari, Sungkyun Chang, Abhinaba Roy, Francesca Ronchini, Emmanouil Benetos, Dorien Herremans and Simon Colton (2026). Text2Score: Generating Sheet Music From Textual Prompts. arXiv preprint. arXiv:2605.13431v2. **Preprint.**
- Stella Biderman, Hailey Schoelkopf, Lintang Sutawika, Leo Gao, Jonathan Tow, Baber Abbasi, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint (v3, 31 May 2026, read). arXiv:2405.14782. **Preprint.**
- Andrew D. Birrell and Bruce Jay Nelson (1984). Implementing remote procedure calls. ACM Transactions on Computer Systems 2(1):39-59. doi:10.1145/2080.357392.
- A. Colin Cameron, Jonah B. Gelbach and Douglas L. Miller (2008). Bootstrap-Based Improvements for Inference with Clustered Errors. Review of Economics and Statistics 90(3):414-427. doi:10.1162/rest.90.3.414. Read as UC Davis working paper 06-21 (2006), p. 16; the journal text was not read.
- Carlos E. Cancino-Chacón, Maarten Grachten, Werner Goebl and Gerhard Widmer (2018). Computational Models of Expressive Music Performance: A Comprehensive and Critical Review. Frontiers in Digital Humanities 5:25. doi:10.3389/fdigh.2018.00025.
- Mert Cemri, Melissa Z. Pan, Shuyi Yang, Lakshya A. Agrawal, Bhavya Chopra, Rishabh Tiwari, et al. (2025). Why Do Multi-Agent LLM Systems Fail? NeurIPS 2025 Datasets and Benchmarks Track. arXiv:2503.13657.
- Jinkun Chen, Xuemin Yu, Sijia Han and Vlado Keselj (2026). RevGuard: Transactional, Version-Bound Contracts for LLM Document Editing. arXiv preprint. arXiv:2611.40161. **Preprint.**
- Kyoyun Choi, Jonggwon Park, Wan Heo, Sungwook Jeon and Jonghun Park (2021). Chord Conditioned Melody Generation With Transformer Based Decoders. IEEE Access 9:42071-42080. doi:10.1109/access.2021.3065831.
- Maurizio Ferrari Dacrema, Paolo Cremonesi and Dietmar Jannach (2019). Are we really making much progress? A worrying analysis of recent neural recommendation approaches. Proceedings of the 13th ACM Conference on Recommender Systems, pp. 101-109. doi:10.1145/3298689.3347058; arXiv:1907.06902.
- Shuqi Dai, Huan Zhang and Roger B. Dannenberg (2020). Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music. Proceedings of the 2020 Joint Conference on AI Music Creativity (CSMC-MuMe 2020). arXiv:2010.07518 (author's version read).
- Shuqi Dai, Huiran Yu and Roger B. Dannenberg (2022). What is missing in deep music generation? A study of repetition and structure in popular music. Proceedings of the 23rd International Society for Music Information Retrieval Conference (ISMIR 2022). arXiv:2209.00182.
- Congren Dai, Danni Zhao, Enyang Liu, Michael Ching Yam, Zhancheng Guo, Siyi Gu, et al. (2026). Verifier-Guided Twelve-Tone Composition: A Generate-Verify-Repair Harness for Symbolic Music Generation. arXiv preprint. doi:10.48550/arxiv.2607.11334; arXiv:2607.11334. **Preprint.**
- Qixin Deng, Qikai Yang, Ruibin Yuan, Yipeng Huang, Yi Wang, Xubo Liu, et al. (2024). ComposerX: Multi-Agent Symbolic Music Composition with LLMs. Proceedings of the 25th International Society for Music Information Retrieval Conference (ISMIR 2024), San Francisco, pp. 669-679. doi:10.5281/zenodo.14877425; arXiv:2404.18081v2.
- Emmanuel Deruty, Maarten Grachten, Stefan Lattner, Javier Nistal and Cyran Aouameur (2022). On the Development and Practice of AI Technology for Contemporary Popular Music Production. Transactions of the International Society for Music Information Retrieval 5(1). doi:10.5334/tismir.100.
- Zhengyang Ding (2026). Executable but Wrong: Verifier-Grounded Contracts and Counterexamples for LLM-Generated Music Programs (StruSpec). engrXiv preprint, August 2026, not peer reviewed. doi:10.31224/7995. **Preprint.**
- Yihong Dong, Xue Jiang, Zhi Jin and Ge Li (2024). Self-collaboration Code Generation via ChatGPT. ACM Transactions on Software Engineering and Methodology 33(7), pp. 1-38. doi:10.1145/3672459; arXiv:2304.07590.
- Yilun Du, Shuang Li, Antonio Torralba, Joshua B. Tenenbaum and Igor Mordatch (2024). Improving Factuality and Reasoning in Language Models through Multiagent Debate. ICML 2024. arXiv:2305.14325.
- Aaron C. Elkins, Sanchit Singh, Adrian Kieback, Sawyer Blankenship, Uyiosa Philip Amadasun and Aman Chadha (2025). DAWZY: A New Addition to AI powered "Human in the Loop" Music Co-creation. NeurIPS 2025 AI for Music workshop. arXiv:2512.03289v1. **Preprint.**
- Morten W. Fagerland, Stian Lydersen and Petter Laake (2013). The McNemar test for binary matched-pairs data: mid-p and asymptotic are better than exact conditional. BMC Medical Research Methodology 13:91. doi:10.1186/1471-2288-13-91.
- André Ricardo Ducca Fernandes, Jean-Pierre Briot, Simone Diniz Junqueira Barbosa and Hélio Côrtes Vieira Lopes (2026). From One-Shot Generation to Incremental Music Composition: Adapting a General-Purpose Instruction LLM for Persistent Symbolic Editing. arXiv preprint. doi:10.48550/arxiv.2609.34994; arXiv:2609.34994. **Preprint.**
- Jose David Fernández and Francisco Vico (2013). AI Methods in Algorithmic Composition: A Comprehensive Survey. Journal of Artificial Intelligence Research 48:513-582. doi:10.1613/jair.3908; arXiv:1402.0585.
- Thomas Palmeira Ferraz, Kartik Mehta, Yu-Hsiang Lin, Haw-Shiuan Chang, Shereen Oraby, Sijia Liu, et al. (2024). LLM Self-Correction with DeCRIM: Decompose, Critique, and Refine for Enhanced Following of Instructions with Multiple Constraints. Findings of EMNLP 2024. doi:10.18653/v1/2024.findings-emnlp.458; arXiv:2410.06458.
- Fernanda Fiel Peres (2026). Effect sizes for nonparametric tests. Biochemia Medica 36(1):010101. doi:10.11613/BM.2026.010101.
- Francesco Foscarin, Florent Jacquemard and Raphaël Fournier-S'niehotta (2019). A diff procedure for music score files. 6th International Conference on Digital Libraries for Musicology (DLfM 2019), pp. 58-64. doi:10.1145/3358664.3358671.
- A. R. R. Freitas and F. G. Guimarães (2011). Melody Harmonization in Evolutionary Music Using Multiobjective Genetic Algorithms. Proceedings of the Sound and Music Computing Conference (SMC 2011). doi:10.5281/zenodo.849964.
- Leo Gao, John Schulman and Jacob Hilton (2023a). Scaling Laws for Reward Model Overoptimization. ICML 2023. arXiv:2210.10760.
- Luyu Gao, Aman Madaan, Shuyan Zhou, Uri Alon, Pengfei Liu, Yiming Yang, et al. (2023b). PAL: Program-aided Language Models. ICML 2023 (PMLR 202). doi:10.48550/arxiv.2211.10435; arXiv:2211.10435.
- Yuan Gao (2026). SeraEdit: Scoped and validated language-guided MusicXML editing. SoftwareX 36, 103158. doi:10.1016/j.softx.2026.103158. Read as the author's R1 manuscript and code in the Zenodo deposit doi:10.5281/zenodo.23117392.
- Saibo Geng, Martin Josifoski, Maxime Peyrard and Robert West (2023). Grammar-Constrained Decoding for Structured NLP Tasks without Finetuning. EMNLP 2023. doi:10.48550/arxiv.2305.13971; arXiv:2305.13971.
- Jon Gillick, Adam Roberts, Jesse Engel, Douglas Eck and David Bamman (2019). Learning to Groove with Inverse Sequence Transformations. Proceedings of the 36th International Conference on Machine Learning (ICML), PMLR 97:2269-2279. arXiv:1905.06118.
- Tristan Glatard et al. (2015). Reproducibility of neuroimaging analyses across operating systems. Frontiers in Neuroinformatics 9:12. doi:10.3389/fninf.2015.00012.
- Raja Gond, Aditya K Kamath, Ramachandran Ramjee and Ashish Panwar (2026). LLM-42: Enabling Determinism in LLM Inference with Verified Speculation. SOSP 2026, pp. 916-931. doi:10.1145/3830418.3843901; arXiv:2601.17768 (v2 read).
- Zhibin Gou, Zhihong Shao, Yeyun Gong, Yelong Shen, Yujiu Yang, Nan Duan, et al. (2024). CRITIC: Large Language Models Can Self-Correct with Tool-Interactive Critiquing. ICLR 2024. arXiv:2305.11738.
- J. N. Gray, R. A. Lorie, G. R. Putzolu and I. L. Traiger (1976). Granularity of Locks and Degrees of Consistency in a Shared Data Base. Modelling in Data Base Management Systems (G. M. Nijssen, ed.), North-Holland, pp. 365-394. https://www.cs.purdue.edu/homes/bb/cs542-20Spr/readings/cc/granularity-locks.pdf.
- Kai Greshake, Sahar Abdelnabi, Shailesh Mishra, Christoph Endres, Thorsten Holz and Mario Fritz (2023). Not What You've Signed Up For: Compromising Real-World LLM-Integrated Applications with Indirect Prompt Injection. Proceedings of the 16th ACM Workshop on Artificial Intelligence and Security (AISec 2023), pp. 79-90. doi:10.1145/3605764.3623985; arXiv:2302.12173.
- Gaëtan Hadjeres, François Pachet and Frank Nielsen (2017). DeepBach: a Steerable Model for Bach Chorales Generation. Proceedings of the 34th International Conference on Machine Learning (ICML), PMLR 70:1362-1371. arXiv:1612.01010.
- Theo Haerder and Andreas Reuter (1983). Principles of transaction-oriented database recovery. ACM Computing Surveys 15(4):287-317. doi:10.1145/289.291.
- Pranav Harikumar (2026). PlanCompiler: A Deterministic Compilation Architecture for Structured Multi-Step LLM Pipelines. **Preprint.** arXiv:2604.13092.
- Jan Hajič jr., Jiri Novotný, Pavel Pecina and Jaroslav Pokorný (2016). Further Steps Towards a Standard Testbed for Optical Music Recognition. Proceedings of the 17th International Society for Music Information Retrieval Conference (ISMIR 2016), New York, pp. 157-163. doi:10.5281/zenodo.1418160.
- Dorien Herremans, Ching-Hua Chuan and Elaine Chew (2017). A Functional Taxonomy of Music Generation Systems. ACM Computing Surveys 50(5):69:1-69:30. doi:10.1145/3108242; arXiv:1812.04186.
- Dorien Herremans and Elaine Chew (2019). MorpheuS: Generating Structured Music with Constrained Patterns and Tension. IEEE Transactions on Affective Computing 10(4):510-523. doi:10.1109/TAFFC.2017.2737984; arXiv:1812.04832.
- Dorien Herremans and Kenneth Sörensen (2013). Composing fifth species counterpoint music with a variable neighborhood search algorithm. Expert Systems with Applications 40(16):6427-6437. doi:10.1016/j.eswa.2013.05.071.
- Cheng-Zhi Anna Huang, Hendrik Vincent Koops, Ed Newton-Rex, Monica Dinculescu and Carrie J. Cai (2020). AI Song Contest: Human-AI Co-Creation in Songwriting. ISMIR 2020. arXiv:2010.05388.
- Jie Huang, Xinyun Chen, Swaroop Mishra, Huaixiu Steven Zheng, Adams Wei Yu, Xinying Song, et al. (2024). Large Language Models Cannot Self-Correct Reasoning Yet. ICLR 2024. arXiv:2310.01798.
- Paul Hudak (2012). The Haskell School of Music: From Signals to Symphonies. Version 2.4 (author draft, 22 February 2012), Yale University. https://www.cs.yale.edu/homes/hudak/Papers/HSoM.pdf.
- Youssef Hamdi Zafan Ibrahim, Muhammad Ikram and Mohammed Khalaf Salama (2026). The Illusion of Local Privacy: Confidentiality Boundary Failures in Consumer LLM Serving Systems. arXiv preprint. doi:10.48550/arxiv.2609.18526; arXiv:2609.18526. **Preprint.**
- Rio Ikeuchi and Taisuke Imai (2026). An Empirical Assessment of Data Sharing and Computational Reproducibility in Sociology. MetArXiv, version 2. **Preprint.** doi:10.31222/osf.io/5cakq_v2.
- Natasha Jaques, Shixiang Gu, Dzmitry Bahdanau, Jose Miguel Hernandez-Lobato, Richard E. Turner and Douglas Eck (2017). Sequence Tutor: Conservative Fine-Tuning of Sequence Generation Models with KL-control. ICML 2017, PMLR 70. arXiv:1611.02796.
- Subbarao Kambhampati, Karthik Valmeekam, Lin Guan, Mudit Verma, Kaya Stechly, et al. (2024). Position: LLMs Can't Plan, But Can Help Planning in LLM-Modulo Frameworks. ICML 2024 position track (PMLR 235). doi:10.48550/arXiv.2402.01817; arXiv:2402.01817.
- Vineet Kumar Kanishka and Bhuvanesh Mandora (2026). Structure Tax: How Structured Output affects LLMs Performance. IJCNLP-AACL 2026, long papers. doi:10.18653/2026.aacl-long.209.
- Sayash Kapoor, Benedikt Stroebl, Zachary S. Siegel, Nitya Nadgir and Arvind Narayanan (2025). AI Agents That Matter. Transactions on Machine Learning Research. arXiv:2407.01502.
- Emmanouil Karystinaios (2025). WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation. ISMIR 2025 / LLM4MA. arXiv:2509.11183v1. **Preprint.**
- Robert M. Keller and David R. Morrison (2007). A Grammatical Approach to Automatic Improvisation. Proceedings of the 4th Sound and Music Computing Conference (SMC'07), Lefkada, Greece, pp. 330-337. doi:10.5281/zenodo.849479.
- Raffi Khatchadourian and Rolando Franco (2025). LLM Output Drift: Cross-Provider Validation & Mitigation for Financial Workflows. arXiv preprint (AI4F at ACM ICAIF 2025 as printed on the paper). arXiv:2511.07585. **Preprint.**
- Arpandeep Khatua, Hao Zhu, Peter Tran, Arya Prabhudesai, Frederic Sadrieh, et al. (2026). CooperBench: Why Coding Agents Cannot be Your Teammates Yet. arXiv preprint. arXiv:2601.13295. **Preprint.**
- Yewon Kim, Apurva Gandhi, David Chung, Graham Neubig and Chris Donahue (2026). Decomposer: Learning to Decompile Symbolic Music to Programs. arXiv preprint. arXiv:2607.01849v1. **Preprint.**
- Martin Kleppmann, Adam Wiggins, Peter van Hardenberg and Mark McGranaghan (2019). Local-first software: you own your data, in spite of the cloud. Proceedings of the 2019 ACM SIGPLAN International Symposium on New Ideas, New Paradigms, and Reflections on Programming and Software (Onward! 2019), pp. 154-178. doi:10.1145/3359591.3359737.
- H. T. Kung and John T. Robinson (1981). On optimistic methods for concurrency control. ACM Transactions on Database Systems 6(2):213-226. doi:10.1145/319566.319567.
- Philippe Laban, Tobias Schnabel and Jennifer Neville (2026). LLMs Corrupt Your Documents When You Delegate. arXiv preprint. arXiv:2604.15597. **Preprint.**
- Stefan Lattner, Maarten Grachten and Gerhard Widmer (2018). Imposing Higher-Level Structure in Polyphonic Music Generation using Convolutional Restricted Boltzmann Machines and Constraints. Journal of Creative Music Systems. doi:10.5920/jcms.2018.01; arXiv:1612.04742.
- Alexander Lerch, Claire Arthur, Nick Bryan-Kinns, Corey Ford, Qianyi Sun and Ashvala Vinay (2025). Survey on the Evaluation of Generative Models in Music. ACM Computing Surveys 58(4):1-36. doi:10.1145/3769106; arXiv:2506.05104.
- Percy Liang, Rishi Bommasani, Tony Lee, Dimitris Tsipras, Dilara Soylu, Michihiro Yasunaga, et al. (2023). Holistic Evaluation of Language Models. Transactions on Machine Learning Research (08/2023). arXiv:2211.09110.
- Xia Liang, Xingjian Du, Jiaju Lin, Pei Zou, Yuan Wan and Bilei Zhu (2024). ByteComposer: a Human-like Melody Composition Method based on Language Model Agent. arXiv preprint. arXiv:2402.17785v2. **Preprint.**
- Callie C. Liao, Duoduo Liao and Ellie L. Zhang (2026). MusiChat: Vibe Composing for Music Creation. arXiv preprint. arXiv:2607.24873. **Preprint.**
- Haoyue Liu and Xiaoying Tang (2026). Do Language Models Need Music Supervision? Verifiable Rewards for Multi-Constraint Symbolic Music Generation (MusicConstraintBench). arXiv preprint. doi:10.48550/arxiv.2609.23665; arXiv:2609.23665. **Preprint.**
- Ryan Louie, Andy Coenen, Cheng Zhi Huang, Michael Terry and Carrie J. Cai (2020). Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models. CHI 2020, pp. 1-13. doi:10.1145/3313831.3376739.
- Peiling Lu, Xin Xu, Chenfei Kang, Botao Yu, Chengyi Xing, Xu Tan, et al. (2023). MuseCoco: Generating Symbolic Music from Text. arXiv preprint. arXiv:2306.00110v1. **Preprint.**
- Di Lu, Xinran Zhang, Yan Gao, Yuan Zhang, Xiaoqing Wang, Qingwen Zhou, et al. (2026). IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW. arXiv preprint. arXiv:2611.29225v1. **Preprint.**
- Michael Maddox, David Goehring, Aaron J. Elmore, Samuel Madden, Aditya Parameswaran and Amol Deshpande (2016). Decibel: The Relational Dataset Branching System. Proceedings of the VLDB Endowment 9(9):624-635. doi:10.14778/2947618.2947619.
- Delfina Malandrino, Roberto De Prisco, Mario Ianulardo and Rocco Zaccagnino (2022). An adaptive meta-heuristic for music plagiarism detection based on text similarity and clustering. Data Mining and Knowledge Discovery 36(4):1301-1334. doi:10.1007/s10618-022-00835-2.
- Jiri Mayer, Milan Straka, Jan Hajič jr. and Pavel Pecina (2024). Practical End-to-End Optical Music Recognition for Pianoform Music. Document Analysis and Recognition - ICDAR 2024, Lecture Notes in Computer Science, pp. 55-73. doi:10.1007/978-3-031-70552-6_4; arXiv:2403.13763.
- Finn McClellan and Fabio Morreale (2025). It's All About Speed: AI's Impact on Workflow in Music Production. AES International Conference on Machine Learning and AI for Audio, London. Read from arXiv:2605.29931.
- Gabor Melis, Chris Dyer and Phil Blunsom (2018). On the State of the Art of Evaluation in Neural Language Models. 6th International Conference on Learning Representations (ICLR 2018), OpenReview forum ByJHuTgA-. arXiv:1707.05589.
- Moran Mizrahi, Guy Kaplan, Dan Malkin, Rotem Dror, Dafna Shahaf and Gabriel Stanovsky (2024). State of What Art? A Call for Multi-Prompt LLM Evaluation. Transactions of the Association for Computational Linguistics 12:933-949. doi:10.1162/tacl_a_00681; arXiv:2401.00595.
- David Monniaux (2008). The pitfalls of verifying floating-point computations. ACM Transactions on Programming Languages and Systems 30(3):12. doi:10.1145/1353445.1353446.
- Suchita Mukherjee, Abigail Almanza and Cindy Rubio-González (2021). Fixing Dependency Errors for Python Build Reproducibility. Proceedings of the 30th ACM SIGSOFT International Symposium on Software Testing and Analysis (ISSTA 2021), pp. 439-451. doi:10.1145/3460319.3464797.
- Kevin Musgrave, Serge Belongie and Ser-Nam Lim (2020). A Metric Learning Reality Check. ECCV 2020, Lecture Notes in Computer Science, pp. 681-699. doi:10.1007/978-3-030-58595-2_41; arXiv:2003.08505.
- Daiki Naruse, Tomoyuki Takahata, Yusuke Mukuta and Tatsuya Harada (2022). Pop Music Generation with Controllable Phrase Lengths. Proceedings of the 23rd International Society for Music Information Retrieval Conference (ISMIR 2022), Bengaluru, pp.125-131. doi:10.5281/zenodo.7316611.
- Robert G. Newcombe (1998). Improved confidence intervals for the difference between binomial proportions based on paired data. Statistics in Medicine 17(22):2635-2650. doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C.
- Tomoki Okuda and Kazuhiro Jo (2023). Investigation of Live Coding Using a Combination of ChatGPT and Fine-Tuned GPT-3. Proceedings of the 4th Conference on AI Music Creativity (AIMC 2023). doi:10.5281/zenodo.8329764 (Zenodo concept DOI; the version read is doi:10.5281/zenodo.8329765).
- Theo X. Olausson, Jeevana Priya Inala, Chenglong Wang, Jianfeng Gao and Armando Solar-Lezama (2024). Is Self-Repair a Silver Bullet for Code Generation? ICLR 2024. arXiv:2306.09896.
- Sageev Oore, Ian Simon, Sander Dieleman, Douglas Eck and Karen Simonyan (2020). This time with feeling: learning expressive musical performance. Neural Computing and Applications 32:955-967 (online 2018). doi:10.1007/s00521-018-3758-9; arXiv:1808.03715.
- Shuyin Ouyang, Jie M. Zhang, Mark Harman and Meng Wang (2025). An Empirical Study of the Non-Determinism of ChatGPT in Code Generation. ACM Transactions on Software Engineering and Methodology 34(2):1-28. doi:10.1145/3697010; arXiv:2308.02828.
- François Pachet and Pierre Roy (2001). Musical Harmonization with Constraints: A Survey. Constraints 6(1):7-19. doi:10.1023/A:1009897225381.
- Liangming Pan, Alon Albalak, Xinyi Wang and William Yang Wang (2023). Logic-LM: Empowering Large Language Models with Symbolic Solvers for Faithful Logical Reasoning. Findings of EMNLP 2023. doi:10.48550/arxiv.2305.12295; arXiv:2305.12295.
- David Pape, Jonathan Evertz and Lea Schönherr (2026). The Silent Hyperparameter: Quantifying the Impact of Inference Backends on LLM Reproducibility. **Preprint.** arXiv:2605.19537.
- Thanumalayan Sankaranarayana Pillai, Vijay Chidambaram, Ramnatthan Alagappan, Samer Al-Kiswany, Andrea C.
  Arpaci-Dusseau and Remzi H. Arpaci-Dusseau (2014). All File Systems Are Not Created Equal: On the Complexity of
  Crafting Crash-Consistent Applications. 11th USENIX Symposium on Operating Systems Design and Implementation (OSDI
  2014), pp. 433-448. https://research.cs.wisc.edu/adsl/Publications/alice-osdi14.pdf.
- Joao Felipe Pimentel, Leonardo Murta, Vanessa Braganholo and Juliana Freire (2021). Understanding and improving the quality and reproducibility of Jupyter notebooks. Empirical Software Engineering 26(4), article 65. doi:10.1007/s10664-021-09961-9.
- Joelle Pineau, Philippe Vincent-Lamarre, Koustuv Sinha, Vincent Lariviere, Alina Beygelzimer, Florence d'Alche-Buc, et al. (2021). Improving Reproducibility in Machine Learning Research (A Report from the NeurIPS 2019 Reproducibility Program). Journal of Machine Learning Research 22(164):1-20. arXiv:2003.12206.
- Jakub Poćwiardowski, Mateusz Modrzejewski and Marek S. Tatara (2025). M6(GPT)3: Generating Multitrack Modifiable Multi-Minute MIDI Music from Text using Genetic Algorithms, Probabilistic Methods and GPT Models in any Progression and Time Signature. IEEE ICME Workshops (ICMEW) 2025, pp. 1-6. doi:10.1109/ICMEW68306.2025.11152218; arXiv:2409.12638v3 (the edition read; the IEEE version is not in the archive).
- Gabriel Poesia, Oleksandr Polozov, Vu Le, Ashish Tiwari, Gustavo Soares, Christopher Meek, et al. (2022). Synchromesh: Reliable code generation from pre-trained language models. ICLR 2022. arXiv:2201.11227.
- Chen Qian, Wei Liu, Hongzhang Liu, Nuo Chen, Yufan Dang, Jiahao Li, et al. (2024). ChatDev: Communicative Agents for Software Development. Proceedings of the 62nd Annual Meeting of the ACL (Volume 1: Long Papers), pp. 15174-15186. doi:10.18653/v1/2024.acl-long.810; arXiv:2307.07924.
- Rupali Rajesh, Sethuraman T, Savya Khosla, Srinidhi Sunkara, Aditya Shanmugham, Rohan Maheshwari, et al. (2026). Derivation Depth Exposes Reasoning Failures in Tool-Augmented Music Analysis. arXiv preprint. arXiv:2610.29060. **Preprint.**
- Inioluwa Deborah Raji, Andrew Smart, Rebecca N. White, Margaret Mitchell, Timnit Gebru, Ben Hutchinson, et al. (2020). Closing the AI accountability gap: defining an end-to-end framework for internal algorithmic auditing. Proceedings of the 2020 Conference on Fairness, Accountability, and Transparency (FAT*), pp. 33-44. doi:10.1145/3351095.3372873; arXiv:2001.00973.
- Graeme Ritchie (2007). Some Empirical Criteria for Attributing Creativity to a Computer Program. Minds and Machines 17:67-99. doi:10.1007/s11023-007-9066-2.
- Lucas Rover, Hugo Siqueira, Anibal Azevedo, Eduardo Bacalhau and Yara Tadano (2026). Same Prompt, Different Answer: Exposing the Reproducibility Illusion in Large Language Model APIs. Research Square preprint, not peer reviewed. doi:10.21203/rs.3.rs-9096283/v1. **Preprint.**
- Eleanor Row and György Fazekas (2026). A First Benchmark and Metric for Evaluating Polyphony in Symbolic Music using Voice Independence. ISMIR 2026. doi:10.5281/zenodo.25466276.
- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Controllable Music Generation using Expert and Learned Features. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.
- Seyed Mahmoud Sajjadi Mohammadabadi (2026). PACE: More Agents, More Samples, or More Thinking? Untangling Coordination, Ensembling, and Test-Time Compute in Multi-Agent LLMs. arXiv preprint. arXiv:2611.17610. **Preprint.**
- Sheeba Samuel and Daniel Mietchen (2024). Computational reproducibility of Jupyter notebooks from biomedical publications. GigaScience 13, giad113. doi:10.1093/gigascience/giad113; arXiv:2308.07333.
- Timo Schick, Jane Dwivedi-Yu, Roberto Dessì, Roberta Raileanu, Maria Lomeli, Luke Zettlemoyer, et al. (2023). Toolformer: Language Models Can Teach Themselves to Use Tools. NeurIPS 2023. arXiv:2302.04761.
- Torsten Scholak, Nathan Schucher and Dzmitry Bahdanau (2021). PICARD: Parsing Incrementally for Constrained Auto-Regressive Decoding from Language Models. Proceedings of the 2021 Conference on Empirical Methods in Natural Language Processing (EMNLP), pp. 9895-9901. doi:10.18653/v1/2021.emnlp-main.779; arXiv:2109.05093.
- Yi-Jen Shih, Shih-Lun Wu, Frank Zalkow, Meinard Müller and Yi-Hsuan Yang (2023). Theme Transformer: Symbolic Music Generation With Theme-Conditioned Transformer. IEEE Transactions on Multimedia 25:3495-3508. doi:10.1109/tmm.2022.3161851; arXiv:2111.04093.
- Nolan Smyth, Yorguin-José Mantilla-Ramos, Pascal Jr Tikeng Notsawo, Saskia Helbling, Alberto Tosato, Mohamed Amine Merzouk, et al. (2026). Quantifying Overclaiming Propensity in Frontier LLM Agents. arXiv preprint. doi:10.48550/arxiv.2609.20812; arXiv:2609.20812. **Preprint.**
- Robin Staab, Mark Vero, Mislav Balunovic and Martin Vechev (2024). Beyond Memorization: Violating Privacy via Inference with Large Language Models. ICLR 2024. arXiv:2310.07298.
- Kaya Stechly, Karthik Valmeekam and Subbarao Kambhampati (2025). On the Self-Verification Limitations of Large Language Models on Reasoning and Planning Tasks. In Proceedings of the International Conference on Learning Representations (ICLR 2025). arXiv:2402.08115.
- Sarah Sterman, Molly Jane Nicholas and Eric Paulos (2022). Towards Creative Version Control. Proceedings of the ACM on Human-Computer Interaction 6(CSCW2):1-25. doi:10.1145/3555756.
- J. A. C. Sterne, I. R. White, J. B. Carlin, M. Spratt, P. Royston, M. G. Kenward, et al. (2009). Multiple imputation for missing data in epidemiological and clinical research: potential and pitfalls. BMJ 338:b2393. doi:10.1136/bmj.b2393.
- Zhi Rui Tam, Cheng-Kuang Wu, Yi-Lin Tsai, Chieh-Yen Lin, Hung-yi Lee and Yun-Nung Chen (2024). Let Me Speak Freely? A Study On The Impact Of Format Restrictions On Large Language Model Performance. Proceedings of EMNLP 2024: Industry Track, pp. 1218-1236. doi:10.18653/v1/2024.emnlp-industry.91; arXiv:2408.02442.
- Ana Trisovic, Matthew K. Lau, Thomas Pasquier and Merce Crosas (2022). A large-scale study on research code quality and execution. Scientific Data 9:60. doi:10.1038/s41597-022-01143-6.
- Valerio Velardo, Mauro Vallati and Steven Jan (2016). Symbolic Melodic Similarity: State of the Art and Future Challenges. Computer Music Journal 40(2):70-83. doi:10.1162/comj_a_00359.
- Isaac Wallis, Todd Ingalls, Ellen Campana and Janel Goodman (2011). A Rule-based Generative Music System Controlled by Desired Valence and Arousal. Proceedings of the 8th Sound and Music Computing Conference (SMC 2011), Padova, Italy. doi:10.5281/zenodo.849860.
- Ziyu Wang, Lejun Min and Gus Xia (2024). Whole-Song Hierarchical Generation of Symbolic Music Using Cascaded Diffusion Models. ICLR 2024. arXiv:2405.09901.
- Haolun Wu, Zhenkun Li and Lingyao Li (2025). Can LLM Agents Really Debate? A Controlled Study of Multi-Agent Debate in Logical Reasoning. **Preprint.** arXiv:2511.07784.
- Tongshuang Wu, Michael Terry and Carrie Jun Cai (2022). AI Chains: Transparent and Controllable Human-AI Interaction by Chaining Large Language Model Prompts. CHI 2022, pp. 1-22. doi:10.1145/3491102.3517582; arXiv:2110.01691.
- Peiwen Xing, Aske Plaat and Niki van Stein (2025). CoComposer: LLM Multi-agent Collaborative Music Composition. arXiv preprint. arXiv:2509.00132v1. **Preprint.**
- Yichen Xu (2026). Libretto: Giving LLM Agents a Sense of Musical Structure. arXiv preprint. arXiv:2606.22708v1. **Preprint.**
- Li-Chia Yang and Alexander Lerch (2020). On the evaluation of generative models in music. Neural Computing and Applications 32(9):4773-4784 (online 2018). doi:10.1007/s00521-018-3849-7.
- Chih-Hsuan Yang, Xinyang Li, Rajeev Thakur and Feng Yan (2026a). Beyond Division of Labor: How Roles Shape Feedback and Recovery in Multi-Agent Systems. arXiv preprint. arXiv:2611.03931. **Preprint.**
- Wenhao Yang, Runzhi He, Minghui Zhou, Pengfei Gao, Dayi Lin, Qingwei Lin, et al. (2026b). Characterizing and Detecting Unfaithful Work Reports by Coding Agents. arXiv preprint. doi:10.48550/arxiv.2611.25760; arXiv:2611.25760. **Preprint.**
- Shunyu Yao, Jeffrey Zhao, Dian Yu, Nan Du, Izhak Shafran, Karthik Narasimhan, et al. (2023). ReAct: Synergizing Reasoning and Acting in Language Models. ICLR 2023. arXiv:2210.03629.
- Yin-Cheng Yeh, Wen-Yi Hsiao, Satoru Fukayama, Tetsuro Kitahara, Benjamin Genchel, Hao-Min Liu, et al. (2021). Automatic melody harmonization with triad chords: A comparative study. Journal of New Music Research 50(1):37-51. doi:10.1080/09298215.2021.1873392; arXiv:2001.02360.
- Zongyu Yin, Federico Reuben, Susan Stepney and Tom Collins (2022). Measuring When a Music Generation Algorithm Copies Too Much: The Originality Report, Cardinality Score, and Symbolic Fingerprinting by Geometric Hashing. SN Computer Science 3(5):340. doi:10.1007/s42979-022-01220-y.
- Dingyao Yu, Kaitao Song, Peiling Lu, Tianyu He, Xu Tan, Wei Ye, et al. (2023). MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models. Proceedings of EMNLP 2023: System Demonstrations, pp. 246-255. doi:10.18653/v1/2023.emnlp-demo.21; arXiv:2310.11954v2.
- Han Yuan, Yue Zhao, Li Zhang, Wuqiong Luo and Zheng Ma (2025). Quantifying the Impact of Structured Output Format on Large Language Models through Causal Inference. **Preprint.** arXiv:2509.21791.
- Ruibin Yuan, Hanfeng Lin, Yi Wang, Zeyue Tian, Shangda Wu, Tianhao Shen, et al. (2024). ChatMusician: Understanding and Generating Music Intrinsically with LLM. Findings of the Association for Computational Linguistics: ACL 2024, pages 6252-6271 (Bangkok, Thailand). doi:10.18653/v1/2024.findings-acl.373; arXiv:2402.16153.
- Shaokun Zhang, Ming Yin, Jieyu Zhang, Jiale Liu, Zhiguang Han, Jingyang Zhang, et al. (2025a). Which Agent Causes Task Failures and When? On Automated Failure Attribution of LLM Multi-Agent Systems. Proceedings of the 42nd ICML. arXiv:2505.00212.
- Xianren Zhang, Xianfeng Tang, Hui Liu, Zongyu Wu, Qi He, Dongwon Lee, et al. (2025b). Divide-Verify-Refine: Can LLMs Self-Align with Complex Instructions? Findings of ACL 2025. doi:10.18653/v1/2025.findings-acl.709; arXiv:2410.12207.
- Xiangxin Zhao, Han Li, Shuaiting Li, Tianyi Zhao, Earl T. Barr, Federica Sarro, et al. (2026). Failure is a Process: The Anatomy of CLI Coding Agent Trajectories. **Preprint.** arXiv:2607.09510.
- Yi Zou, Pei Zou, Yi Zhao, Kaixiang Zhang, Ran Zhang and Xiaorui Wang (2022). MELONS: Generating Melody With Long-Term Structure Using Transformers And Structure Graph. ICASSP 2022 - 2022 IEEE International Conference on Acoustics, Speech and Signal Processing, pp.191-195. doi:10.1109/ICASSP43922.2022.9747802; arXiv:2110.05020.
