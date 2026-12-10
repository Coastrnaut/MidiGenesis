**Internal RC1 exploratory research - not for submission.**

# MidiGenesis RC1: an internal exploratory report on a plan-to-MIDI system

Earlier title: "MidiGenesis: A Deterministic Symbolic-Composition System and an Offline Audit, with a Replay of 183
Recorded LLM-Written Plans". Repository: MidiGenesis (internal). Licence: MIT.

**Status.** Internal report. It will not be submitted. It is not peer reviewed: every review of it was a simulated,
AI-assisted pass. One team, one Windows host, no human participants and no listening. Everything from runs is
exploratory and descriptive. The registered primary question is not answered here; it passes unchanged to a later
study of about 400 run slots on a 400 USD cap (the "400 USD study"), which cites this report only as design rationale,
never as evidence. Section 9 lists the claims this report does not make.

---

## Abstract

This is an internal exploratory report, not for submission. The registered primary question asks whether combining
general-purpose LLMs, the MGL plan language and deterministic engines brings advantages or disadvantages under matched
tasks and resources. This report does not answer it: no arm compared plans with direct note writing, or models with each other, at a
matched budget. One registered contrast, the paid supplement's role route (arm C) against one-shot plans at a matched
median cost (arm D), is part of the RC1 runs; like every RC1 result it is exploratory and is held in Section 5.13. The question passes unchanged to a later 400 USD study.
What follows describes one system and what its deterministic substrate did with plans it was given.

In the open-source system MidiGenesis, a language model (Claude or a local Qwen) writes a song plan in a schema- and range-validated
language (MGL), seeded C++ engines compile it to multitrack MIDI, and a revisioned, lock-checked workspace guards
edits. We audit it offline on one machine and one pinned build. Seven experiments on the engines,
workspace and metrics, planned before the runs, partly hit ceilings by design; their informative findings are post
hoc: a parser genre fallback, silent integer truncation, engines emitting same-pitch overlapping notes, and two
metrics assigned to the wrong test. A descriptive replay took the 183 plans an earlier build had accepted from Claude
and Qwen (of 229 recorded cells; 58 (Section 5.8) needed a second validator-guided repair, beyond the product's limit of one). All
remained valid, every realisation was byte-identical on rerun and matched the earlier build's output (two after a
MIDI-export format change), and a decompile-recompile roundtrip (the notes serialised into an engine-free plan, not the plan recovered) lost 8
overlapping notes. The 176 scored plans copied
the stated key and hinted tempo into their metadata; on the 30 tuning prompts (the sealed holdout was not used) the
product's rule parser missed keys in two phrasings, so counting failed cells the Qwen pipelines met the key in 23 and 13
prompts against the parser's 20, a measure of the parser's phrasing coverage rather than of the models. We compare no
models and claim nothing about musical quality: a deterministic compiler makes the realisation of recorded LLM plans
repeatable on one machine and build, and inspectable.

The RC1 exploratory runs (the 42 Round 6 entries, two of them declared not run, the paid supplement and RP-031,
planned on the frozen release-candidate build) had not ended when this text was written. Their place is held by empty slots (Section 5.13); no outcome is
predicted. **[RC1 SLOT A, empty: one sentence giving RC1 attempted, completed, valid, failed and not-run counts from
the run inventory. To be filled only from verified counts.]**

---

## 1. Introduction

Large language models (LLMs) can write music in text notations, call tools and coordinate as several agents, and
recent systems combine these abilities for symbolic composition (Section 2). They differ in what the model writes:
every note in ABC notation, attributes for a trained generator, a program in a live-coding language, edits to a
score, or a song plan that other engines expand into notes. These choices bear on validity, control,
reproducibility and edit safety, but in the sixteen systems we compared (Section 2) they are rarely tested apart from listening quality.

MidiGenesis takes one position in that space. The model writes a plan in a schema- and range-validated language (MGL), seeded non-neural
engines write the notes, and one revisioned workspace is designed to guard every change, whether it comes from a person, a script
or a model. Reasons from the literature motivate the design: explicit intermediate attributes give a generator
checkable targets (Lu et al. 2023; von Rütte et al. 2023), grammar or parse checks expose malformed (unparseable, unresolved or out-of-range) model output, though not semantic errors
(Yuan et al. 2024; Scholak et al. 2021), and commit-time revision checks detect edits invalidated by intervening
commits, at the granularity checked (Kung and Robinson 1981; Berenson et al. 1995). These reasons motivate the
design; they are not evidence that it works.

**What this report answers, and what it does not.** The registered primary question (`researchquestions.md`) is
comparative: "Under matched tasks and resource constraints, what measurable controllability, structural adherence,
validity and reproducibility advantages or disadvantages arise from combining general-purpose LLM agents, MGL and
deterministic symbolic engines?" This report does not answer it. No arm compares plans with direct note writing, or models with each other, at a matched budget.
The one registered matched-budget contrast of roles against one-shot plans (paid supplement arm C against arm D) is
part of RC1, is exploratory, and is held in Section 5.13. The question passes, with its wording unchanged, to the later 400 USD study. The
question this report can answer is narrower: what the deterministic substrate does with plans it is given, on one
machine and build, and which of its mechanisms worked, failed or could not be measured as built. Its most useful
results are failures, listed with counts. Literature motivates each design choice, often by analogy from other
fields; it is not evidence about this system.

**Status of results.** This is an internal exploratory report, not for submission. Results from runs are
exploratory and descriptive. Registered entries keep their registered names ("primary", "family") as facts about
the registration; their results, when they exist, are reported as exploratory associations only. The RC1 runs are
held as empty slots (Section 5.13). Section 9 lists the claims this report does not make.

This report covers a system and an offline audit. It describes the system at one pinned build and tests, without people
or provider spending, the engines, plan compiler and decompiler, workspace and metrics (X1-X7), and the recorded output
of real models passed through them (X8). No experiment calls a language model: X8 replays plans that Claude and a local
Qwen model wrote earlier, so it tests what the substrate does with model output, not the models.

**Thesis.** On one machine and the pinned build, MidiGenesis's deterministic substrate makes the realisation of
recorded LLM-written plans reproducible in the narrow sense of repeatable (same machine, same build, same inputs;
repeatability in ACM's terms, not reproduction by others): all 183 plans that an earlier build had accepted from Claude and Qwen (of 229
recorded cells, after up to two validator-guided repair turns) remained valid, realised byte-identically on rerun and
identically to the output recorded on the earlier build, and survived decompilation (serialisation of the notes into an engine-free plan, not recovery of the model's plan) and
recompilation except for 8 same-pitch overlapping notes. Separately, as a description of what the models wrote rather than of the substrate, the
176 plans scored copied the stated key and the hinted tempo into their metadata, and the 10 whose prompt stated a
metre copied it; the compiler does not check these against the brief. Musical quality, and any advantage of plans
over other designs, lie outside what we test.

The scope is narrow by choice: no listening or user study, no claim about musical quality, and no test of whether
plans beat direct note writing, whether roles or tools help, or how models compare (Sections 6 and 9).

### Contributions

1. **A system description with status labels** (Section 3). Each component is marked as implemented, tested in the
   repository, tested here, observed in exploratory logs, or planned. A claims-versus-code audit (Section 5.12) found
   23 statements that needed correction or scoping (17 found by re-reading design-based statements against the code,
   6 from review rounds and code checks); the description follows the code.
2. **A replay of 183 recorded LLM-written plans** (X8, Section 5.8), under a plan committed before the run:
   whether accepted plans stay valid, determinism, identity with the earlier build's output, roundtrip loss, declared
   stated attributes, the constructs the models wrote, and where the product's rule parser misses stated keys.
3. **Seven offline experiments under an analysis plan committed before the runs** (X1-X7), with their design limits:
   X1 and X4 checked generic properties, and X2, X3 and X7 were near a ceiling or a null by design. Their informative
   findings are post hoc (Section 5.9), and two earlier negative results are reported beside them (Section 5.10).
4. **A closest-work comparison** with sixteen systems (Section 2). An LLM song plan expanded by non-neural engines (Poćwiardowski et al. 2025), LLM-written code in a live-coding music language rendered deterministically (Ding 2026; Kim et al. 2026) and stale-source refusal for LLM-proposed score edits (Gao 2026) all exist. The remaining difference among the works read and the sixteen systems compared
   is narrow: an LLM as the author of a plan in a schema- and range-validated language whose notes come from seeded engines, with replay.
   Persistent locks shared by every actor are design only; X4 tested one command-line principal.

Byte-identical replay of a seeded procedural generator is a generic property of such generators. We report it because
everything after a model's output depends on it, not as a differentiator.

---

## 2. Related work

We compared MidiGenesis with sixteen systems, five of them added after an adversarial review; fifteen were read in
full text. SeraEdit (Gao 2026) was read from
the author's R1 manuscript and code, not the version of record, so its numbers below are the R1 manuscript's. No
matched comparison with any of these systems was run. Appendix D gives the full comparison, per-system notes and the
full Table 1. Production practice is a different setting: producers who use AI tools mostly keep a structure built in a
DAW and value tools that save time (Deruty et al. 2022; McClellan and Morreale 2025). MidiGenesis runs outside any DAW;
its MIDI and MusicXML exports are the only bridge, and none was opened in a DAW (Section 3.8).

### 2.1 What the language model writes

**Notes directly.** ComposerX (Deng et al. 2024) and CoComposer (Xing, Plaat and van Stein 2025) have role agents
write ABC notation; ChatMusician (Yuan et al. 2024) is a fine-tuned 7B model that writes ABC; Libretto (Xu 2026)
encodes an LLM-native note grammar directly. In all of them the model writes every note. Measurements of how well
general-purpose LLMs meet explicit constraints this way are preprints. On MusicConstraintBench, a 70B
model writing ABC satisfied every constraint on 0.630 of single-constraint items but on 0.044 of four-constraint items, slices that pool different item suites, so the drop is not a controlled stacking effect
(Liu and Tang 2026). An 8B model editing a persistent ABC score was admissible in 29.37% of 1,750 attempts (Fernandes
et al. 2026). A pipeline that compiles a twelve-tone brief to a specification, plans, assigns pitches symbolically and
verifies raised schedule-relaxed constraint-checked delivery from 13.3% to 48.1% of 480 runs against one-shot LLM writing (7.9% to 35.4% on the stricter blueprint check), with the
components, and many more calls, not isolated (C. Dai et al. 2026).

**Code in a music language.** StruSpec (Ding 2026) and Decomposer (Kim et al. 2026) have LLMs write Strudel programs
that a deterministic runtime renders; Okuda and Jo (2023) had GPT models write TidalCycles code. A validated code language between the model and the rendered notes is therefore not new (StruSpec admits only a bounded, deterministic Strudel subset), but there the program's expressions denote the notes.
StruSpec also shows that admission is not correctness: of 4,000 generations, 81.03% compiled and 15.98% met every
hard constraint.

**A plan or attributes, executed by another stage.** M6(GPT)3 (Poćwiardowski et al. 2025) is the closest of the sixteen: an LLM
writes a JSON song template that a genetic algorithm, Markov chains and rules expand into a multitrack MIDI song. Its
engines are randomised, and no seed or replay test is reported. It is the same architecture class as MGL compiled by
engines. ByteComposer (Liang et al. 2024), MuseCoco (Lu et al. 2023) and Text2Score (Bhandari et al. 2026) hand a plan
or attributes to trained generators. Text2Score's matched comparison favours its plan route mainly on validity, bar bookkeeping and instrument match (83.15% against 55.07% on valid files); direct LLM writing (ComposerX) was valid for half of the prompts, but on those it matched the requested key and time signature every time.
Outside music, LLM-written formal artefacts run by a deterministic program are established. PAL has the model write
a program that an interpreter runs (L. Gao et al. 2023); Logic-LM translates problems for a symbolic solver, and
translation is the weak step (GPT-4 formulations were executable for 79.9% of FOLIO and 32.6% of AR-LSAT problems; Pan
et al. 2023); grammar-constrained decoding prevents malformed output at decoding time (Geng et al. 2023), which we did
not compare. The LLM-Modulo position argues against one-way translator-plus-solver pipelines and for external critics
in a loop (Kambhampati et al. 2024). MidiGenesis is a music instance of the translate-then-execute pattern; what differs among the sixteen systems compared
is the instance and its audit, not the pattern.

**Tool calls and edits.** IteraSong (Lu et al. 2026), WeaveMuse (Karystinaios 2025), MusicAgent (Yu et al. 2023) and
DAWZY (Elkins et al. 2025) route model requests to tools or scripts; SeraEdit (Gao 2026) has an LLM write JSON patches
that deterministic operations apply to a MusicXML score. MusiChat (Liao, Liao and Zhang 2026, preprint) routes
conversational edit requests to a deterministic symbolic engine; requested feature edits were applied in 61 of 64
single-turn and 36 of 36 multi-turn cases, and three realisers did not differ in a 35-listener rating.

### 2.2 Roles and multiple agents

Evidence on role agents is mixed. In CoComposer's comparison a single GPT-4o agent scored above ComposerX on an
automatic audio-aesthetics predictor (Xing, Plaat and van Stein 2025). At the same workload, two coding agents that split the work between them succeeded less often than one agent doing all of it, for every model tested (Khatua et al. 2026).
Du et al. (2024) report debate above single-agent reflection at several times the calls; but see Huang et al.
(2024), where debate trailed self-consistency at equal responses.
Holding agents, call budget and evaluator fixed, removing role instructions did not lower first-pass accuracy, and a
reviewer role that withheld approval reduced recovery (C.-H. Yang et al. 2026, preprint, exploratory); an audit of nine
multi-agent studies found a mean difference of -0.042 against sampled or budget-matched baselines (Sajjadi
Mohammadabadi 2026, preprint). MidiGenesis has 20 role profiles, of which 9 run, and we did not test roles; we claim
role partitioning only as an organisational device.

### 2.3 Edits, transactions and safety

IteraSong commits edits as revisions and reports 40 of 40 safe rejections; it describes no locks or stale check.
SeraEdit binds each patch to a fingerprint of its source and refuses a mismatch, and it protects declared scopes per
patch. Its R1 manuscript reports all 180 constructed invalid patches rejected after one detector fix, 3 of 20 valid controls also rejected, and 34 of 110 live-model tasks wrongly refused. SeraEdit thus measures the trade-off between protection and completion; we have no
false-refusal measure. Outside music, RevGuard (Chen et al. 2026, preprint) binds LLM edits of LaTeX repositories to
versions and scopes: its version-bound scoped contracts committed none of the injected out-of-scope and preservation
faults, against 132 and 120 for unguarded patching, while whole-file replacement, the closest analogue of our
whole-score commit, completed 8 of 179 tasks. The mechanisms are standard; RevGuard measures them for LLM edits with
injected faults, and X4 measures neither completion nor model-made faults.

**Human-AI co-creation.** People steer generation in parts and stages. In Cococo, novices built pieces voice by voice
and rated steering tools above a conventional infill interface for expressing creative goals (Louie et al. 2020); AI
Song Contest teams abandoned one end-to-end model for smaller models aligned with song parts (Huang et al. 2020);
chaining LLM steps made outcomes more transparent and controllable for users (Wu, Terry and Cai 2022); and creative
practitioners kept versions as a palette of alternatives rather than one main line (Sterman, Nicholas and Paulos 2022).
MidiGenesis's plans, locks and branches are meant to serve such practice; none of these effects was tested with
people here.

### 2.4 Objective evaluation

Seven of the sixteen systems report listening tests or expert ratings; several add objective measures, and StruSpec validates its own
checker. None of the sixteen reports invariance, known-groups or gaming tests of symbolic metrics meant as quality diagnostics. Such
checks are standard construct-validity practice, so our X6 is a methodological difference, not a new method, and it
tests metrics that capture selected constructs only (Yang and Lerch 2020; Lerch et al. 2025).

### 2.5 Local models

Several compared systems use open or local models, others hosted ones (Table D1). MidiGenesis is offline by default by design and in repository tests (no traffic was captured, Section 3.4)
and can use a local Qwen model on the loopback interface.

### 2.6 Pre-LLM composition formalisms

Composition knowledge has long been formalised as rules and constraints over musical symbols, and systems have imposed
cadences, recurrent patterns and form as hard constraints (Fernández and Vico 2013; Herremans et al. 2017); but see
Hadjeres et al. (2017) on the effort such rule bases take. Three pre-LLM works state the property and its limits.
In Strasheela every solution of a musical constraint problem is consistent with all its rules, at the price of
formalising the theory in full (Anders 2007). Constraint solvers satisfy textbook harmony rules in every solution, yet
rule compliance is only syntactic and entering the rules is hard (Pachet and Roy 2001); that survey also describes
harmonisers that first compute a harmonisation plan and then realise the chords with a simple constraint system, a
plan-then-realise pattern. Impro-Visor realises jazz lines from a hand-weighted grammar whose length in beats and approach-tone resolution hold
by construction, while range and interval limits are soft, with quality judged informally (Keller and Morrison 2007). Embedded music languages such as Euterpea
also give music a typed representation with algebraic laws (Hudak 2012). MGL is therefore not new as a typed
composition language, nor is plan-then-realise new. What we found different, among the works read and the sixteen systems of Table 1, is narrow: a general-purpose LLM is the
intended author of a plan in a schema- and range-validated language whose notes come from seeded engines it does not control note by note, and
the realisation can be replayed. No pre-LLM language was compared experimentally.

**Table 1.** Closest-work comparison, condensed (full table with roles, tools, edit transactions, evaluation and local
models: Table D1).

| System | Level of the LLM output | Who writes the notes | Seeded; replay tested |
|---|---|---|---|
| MidiGenesis | Plan in a schema- and range-validated language (MGL) | Non-neural seeded engines | Seeded; replay tested on 20 plans written by an LLM coding agent (X1) and on 183 recorded plans from the product's benchmark harness (X8) |
| ComposerX, CoComposer, ChatMusician | Notation (ABC) | The LLM | n/a |
| Libretto | Notation (note grammar) | The LLM (direct encoding) | n/a |
| ByteComposer | Attributes + notation | The LLM, or a trained sampler | Sampling; no replay test |
| MuseCoco | Attributes (BERT, not an LLM) | Trained transformer | Sampling; no replay test |
| Text2Score | Plan (bar-wise) | Trained decoder | Sampling; no replay test |
| M6(GPT)3 | Plan (JSON song template) | Non-neural engines | Randomised, no seed; no replay test |
| StruSpec, Decomposer, Okuda and Jo | Pattern code (Strudel, TidalCycles) | Deterministic interpretation | n/a |
| IteraSong | Tool calls (MCP edit primitives) | Primitives plus a rule-based generator | Not described |
| WeaveMuse, MusicAgent | Tool calls | Trained neural tools | Not reported |
| DAWZY | Scripts and tool calls | Scripts, tools, a trained beat model | Not reported |
| SeraEdit (R1 manuscript) | Edits (JSON patches) | The LLM, applied deterministically | Rule path repeats; LLM path not replayed |

---

## 3. System

This section describes the code at the pinned commit (`f30c9b8d`) only, with five status words: **implemented** (code
exists and was read), **tested-repo** (a named repository test exists; the suite was not re-run for this paper),
**tested-X*n*** (measured in experiment X*n*), **observed** (seen in exploratory provider logs) and **planned** (not
in the product). Later changes on the main branch are listed in Appendix A (effect on our results: none). Metric,
operator, template and MCP tool counts come from an unpinned inventory binary, because the pinned build cannot list
them; Appendix E gives that provenance, the repository gate and code locations.

### 3.1 Architecture

The core library (plan language, engines, analysis, evolution, export) is free of Qt and networking by design;
provider transport and the MCP server live outside it. Every front end acts on one durable song workspace, the single
authority for the score. In the AI song flow, a brief becomes plan-prompt text; the selected
provider writes an MGL plan; the plan is validated, with one repair turn and then refusal (no silent offline
fallback); seeded engines compile it; role tasks may stage proposals; and accepted changes are committed as new
revisions.

### 3.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5, tested-X8)

MGL describes sections, arrangement, harmony and metre timelines, named themes and motifs, engine choices with
parameters, patches and explicit notes. The pinned build lists 126 constructs: 101 change the compiled notes, 9 are
validated only and 16 are recorded only. The first figure is generous by at least one, because `section.tension` is
measured by a metric but read by no engine. Energy ramp ends, the DEVELOPMENT and VARIATION intents and voicing are kept in the
plan but change no notes (explicit theme transforms do, on engine-less theme tracks), and cadence goals are only validated; X8 counts how often model-written plans use such constructs.
The written grammar contract of the pinned build named 32 of the 53 lexer keywords. A validator checks semantics: syntax, name resolution and parameter ranges are
checked, but parameters are reals with ranges rather than types (an integer such as PARAM density is truncated), and an
engine precondition can still fail at compile after validation (diagnostic P019); "validated" means this and no more. The
compiler takes a seed; each track-section cell has its own random substream keyed by the two names, so edits to other
cells should not change its stream (untested), while renaming a track or section changes its notes. A decompiler turns
a project back into MGL, dropping same-pitch overlapping notes with a
counted warning. The repository has 78 MGL-named tests. The layer exists to give the generator checkable targets and
to expose malformed model output to a validator (Lu et al. 2023; Yuan et al. 2024); but see Tam et al. (2024), where
strict output formats lowered LLM accuracy on reasoning tasks. Whether LLM-written MGL is better than LLM-written
notes is not tested (Appendix C.1).

### 3.3 Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators: 292 strategies and 52 genre profiles in the pinned catalog. Strategies expose
typed parameters with declared ranges. An exploratory lab sweep found that 5 of 7 lead engines largely ignore the
chord under each note and that fractional values for integer parameters are truncated without warning, which shaped
X3. Genre tempo ranges were handled inconsistently across generation, the genre specialist and the AI layer. Rules
make written constraints hold by design, whenever the engine returns a result, when they are encoded as hard constraints, at the cost of encoding
them by hand (Fernández and Vico 2013; Herremans et al. 2017; Appendix C.2); rules encoded as soft objectives are only
minimised (Herremans and Sörensen 2013).

### 3.4 Provider layer (implemented, tested-repo, observed)

A provider-neutral factory serves Claude through its official API and a local Qwen model through LM Studio on the
loopback interface; model versions are recorded, not pinned, and recorded names can be aliases (pinned snapshots
exist but the connect step did not use them; Abraham and Bucknall 2026 score how providers disclose post-deployment updates).
The layer is designed for an offline default, recorded consent, a host allowlist, minimised payloads, redacted logs,
caps on reserved spend (the money bound is an estimate and an overrun is recorded after the call), no automatic resend
of an uncertain request by the application (the HTTP library below it may resend on HTTP/1.1; untested) and no silent
switch between remote providers. These parts are tested in the repository, with
gaps at the pin: tool results were not redacted, nothing checks that the local server binds to loopback, and the
product audit recorded no latency (the validation tool's developer wire log did). There is no traffic capture, so we claim no privacy guarantee. The layer is design
rationale, not an evaluated result (Appendices C.3 and E.4).

### 3.5 Roles and tools (implemented, tested-repo, observed)

There are 20 role profiles; the coordinator runs 9 of them. Each role gets at most 16 MCP tools that only read,
analyse or propose (a provider request carries at most 20 strict tools), and tool changes are staged as proposals. No role gets shell, network, file or code tools.

### 3.6 Song workspace (implemented, tested-repo, tested-X4)

The workspace holds the score with persistent revisions and branches; commits are atomic and validated. A commit
naming an older base revision is refused (`ws.service.stale`); the check compares the whole branch head, so the
guarantee is designed for turn-taking or branch-based work: agents work on draft branches, and promotion to a moved
branch uses a three-way merge whose behaviour under interleaved editing is untested. So is a commit that changes a locked item
(`ws.service.locked`): lock checks at commit cover locked tracks, notes, chords, section records and bar-range regions.
Locks bind roles, not authenticated callers: only the person may change a lock, and the command line and the GUI
always act as the person, so a script or an agent with shell access can unlock and then edit (a fix is planned after
the pin). An edit supplies a whole replacement score; no operation names a track or note by reference.
Section locks guarded only section metadata, so a whole-score edit to a locked section's notes passed; X4 did not
test section locks. A request journal, checkpoints, startup recovery and portable archives (archive transfer tested on one machine only; Appendix C.4) are covered by at
least 18 repository tests (13 recovery, archive and crash tests and 5 journal and checkpoint tests), not by experiments here. The mechanisms are standard in transaction work, where commit-time
validation detects invalidated proposals only at the granularity checked (Kung and Robinson 1981; Berenson et al.
1995; Appendix C.4); but see Pillai et al. (2014), who found crash vulnerabilities in the update protocols of widely
used applications, so atomic commit holds only where the storage stack behaves as assumed.

### 3.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

The metric registry lists 110 metrics (unpinned inventory), of which the command-line `analyze` reports 39. A ranking
module sorts candidates into non-dominated fronts, orders each front by a weighted preference score and breaks ties by
crowding distance, so crowding does not keep diversity in the order itself. Components treat unknown objective values
by four different rules, and the command-line `campaign` evolves on the composite score alone. The composite is a
fixed weighted sum with a weight profile chosen by the genre preset; the profiles were written by hand, encode the
developers' preferences and are not fitted to listeners. The analyzer reads only the first lead track, and
theme recurrence is unknown (not measured) for MGL songs, because their themes are not tagged as motifs. Metrics capture selected constructs only (Yang and Lerch 2020; Lerch et al.
2025), so we treat every metric as a diagnostic, not a quality measure. The pitch measures assume twelve-tone equal
temperament, major or minor functional tonality, chord labels and a regular metre.

### 3.8 Reproduction and export (implemented, tested-repo, tested-X1)

An export bundle can be replayed with `reproduce`. MusicXML export drops percussion with a notice, and without one
writes only the first tempo and one key, drops duplicate pitches and gives every chord note the longest member's
duration; MIDI export rewrites same-pitch overlaps without a count. MIDI export also drops plan fields. A standard MIDI file has no event type for them, and our writer does not store them in text or sequencer-specific meta events or a sidecar file: the
chord map, motif records and note motif tags, planned section energy and tension, and planned-tension metadata are not
written, so re-import leaves them empty or at defaults (energy and tension 0.5), and track roles are guessed from the
GM program and channel. No export was opened in a DAW or notation editor.
Exported MIDI carries no provenance, AI-involvement or licence marking and MusicXML names only the software,
although both formats have standard places for such marks (MIDI copyright and text meta-events; MusicXML identification
fields); whether a mark would survive import into a DAW is untested;
provenance stays in the bundle's separate files. We claim neither deterministic nor lossless roundtrip through these formats.

### 3.9 Not implemented

The pinned build has no album, setlist or collection layer, and no command-line entry point to the reference-overlap
screening that exists in the core.

**Table 2.** Status summary (pinned build).

| Component | Status |
|---|---|
| MGL validate and seeded compile | implemented, tested-repo, tested-X1, tested-X8 |
| Decompile and roundtrip | implemented, tested-repo, tested-X5, tested-X8 |
| Engines (292 strategies) and parameters | implemented, tested-X1, tested-X3 |
| LLM-written MGL plans | observed (exploratory provider runs, Appendix B); tested-X8 (183 recorded plans replayed) |
| Direct-notes path (8-bar windows) | implemented, observed |
| 20 role profiles (9 run) | implemented, tested-repo |
| Curated propose-only role tools and MCP server | implemented, tested-repo, observed |
| Workspace revisions, locks, stale refusal | implemented, tested-repo, tested-X4 |
| Crash recovery, archives, checkpoints | implemented, tested-repo |
| Network policy, consent, offline default | implemented, tested-repo; no traffic capture |
| Budget reservation and caps | implemented, tested-repo, observed |
| 110 metrics and validity tooling | implemented, tested-repo, tested-X6 (39 reachable by CLI) |
| Pareto ranking | implemented, tested-repo, tested-X7 |
| Reference-overlap screening | implemented, tested-repo; no CLI entry point |
| Album layer | not in the pinned build (Appendix A) |

---

## 4. Method

### 4.1 Analysis plans committed before the runs

The X1-X7 analysis plan (`preregistration.json`) is internal and written by the same team; "preregistered" below
means only "fixed in that plan". It was committed at 8e671c2c (2026-12-03 04:36 UTC), 11 minutes before the first
logged run, and lodged with no registry. It fixes experiments, units, endpoints, tests, multiplicity policy, intervals
and missing-data rules, and it forbids changing any brief, seed, level or threshold after the first run. It does not
name the X4 fault types; the X4 harness that fixes them was committed after the X4 run. X8 has its own plan, committed
before its run (Section 5.8). Departures are recorded in an append-only deviations file (Section 4.5), and analyses
added after an adversarial review are labelled post hoc.

### 4.2 Build and environment

The source was pinned at `f30c9b8df05c47f5569f60d12fd0d29c05294b0a`; a diff of all source, test and build paths
against the pin was empty. We built the Release configuration (MSVC, Qt 6.11.1) on Windows 11 x64. The manifest
records the compiler only as "MSVC" (deviation 18); recovered post hoc from the build tree, it was MSVC 19.51.36260.0
(Visual Studio 2026). The executables were `midigenesis.exe` (sha256 `d5590d71...f67b7`) and `midigenesis_ws.exe`
(sha256 `69333a75...e83371`); every experiment used these binaries (X8 ran only the first). The manifest hashes the briefs, plan, scripts, fixtures and
outputs. No experiment used the network or called a language model.

The RC1 runs use a different build from `f30c9b8d`: the frozen release-candidate build. By the operator contract, a run
whose environment check against the freeze record fails before it starts is recorded as not run (environment mismatch). **[RC1 SLOT B, empty:
candidate SHA, toolchain, run window and operator environment as recorded per run.]**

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
r, single constraints use exact McNemar, and Holm-Bonferroni applies within each experiment family (α = 0.05).
Wilson intervals are given only where units are sampled (briefs, seeds, strategies). Outcomes of deterministic checks
over enumerated cases (X1 repetition, X4 faults and all X8 measures 1-4) are reported as counts with the cases they
cover. Appendix F.1 gives the full rules.

### 4.5 Deviations

The deviations file has 22 entries: 1-7 written during the runs, 8-16 added after the adversarial review, 17-21
added later the same day (19 and 20 updated on 2026-12-04, UTC), and 22, for X8, after its run. Entries 19-21 record the
literature process and a wording correction; the other 19 concern experiments. None changes a preregistered result.
The consequential ones are the X2 ceiling (6) and genre fallback (12), the X3 integer truncation (13), the X4 harness
committed after its run (8), unlogged second `analyze` runs behind X6 and X7 (9), the incomplete X5 procedure (14),
the unrecorded compiler version (18) and the X8 analysis script written after its run (22). Appendix F.2 lists all
22.

Later items, not part of X1-X8: items 23-25 record the regenerated recorded corpus (X38), a new sample, not a
restore. Items 26-31 (2026-12-08) and 32-35 (2026-12-09, on the main branch) concern the RC1 runs. Section 5.13
names each one beside the slot it touches.

### 4.6 Execution

X1-X3 and X5-X7 issued 1,096 logged commands, all with exit code 0, in about 27 seconds of logged wall time. X4 sent
2,387 logged requests through the shipped workspace command interface in 132 seconds. X8 issued 1,036 commands, none
with a non-zero exit (Section 5.8).

---

## 5. Results

All preregistered numbers come from run outputs listed in the artifact manifest; post hoc numbers come from separate
scripts over the saved outputs (Appendix G). Metrics are diagnostics, and no result says how the music sounds.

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
temperature 0 (Atil et al. 2025; Ouyang et al. 2025), so LLM outputs are recorded but not shown to be reproducible: on
the hosted API path identical temperature-0 requests often return different outputs (22.1% exact repeats against 95.6%
for local models in one preprint; Rover et al. 2026), and whether the local Qwen path repeats under fixed hardware,
software and settings is untested here (self-hosted serving can be made deterministic, as in LLM-42 (Gond et al.
2026), but LM Studio is not such a design). Repetition on one
machine is not replication, robustness or correctness.

### 5.2 X2: Brief-constraint adherence, prose vs structured (offline parser)

**Table 3.** X2 constraint satisfaction (full table: Appendix G.2).

| Constraint | Prose arm | Structured arm |
|---|---|---|
| Tempo, key, metre (seed 1) | 24 of 24 | 24 of 24 |
| Duration within ±10%, all seeds | 72 of 72 | not scored (preregistered) |
| *Genre preset as requested, seed 1 (post hoc, not scored)* | *6 of 24; 5 of 23 non-default* | *24 of 24* |

Every scored constraint was met in both arms on all briefs and seeds, so the paired test had no non-zero differences.
This **ceiling** is partly built into the design: the brief's metre is the preset's metre, and tempo and key reach the
structured arm as flags. Key was scored from the project's declared key. *Post hoc:* on the unscored genre, the parser
produced the requested preset in 6 of 24 briefs, one of which (B12) requested its default `progressive_trance`, so it
recognised 5 of the 23 non-default genre names; the other 18 fell back to the default (exact McNemar b = 18, c = 0,
p = 7.6e-6). X2 shows nothing about free-form prose or LLM-written plans.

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
thresholded density control and does not control velocity (Appendix G.3). A monotone response is not evidence that a
change is musically useful.

### 5.4 X4: Transactional edit safety

X4 used 8 workspaces and 10 cases per class per workspace, in the fixed order controls, stale, invalid, locked. Control,
stale and locked edits each changed one note's velocity by a random nonzero amount (-20 to +20, drawn per case); the
invalid edits injected one of 10 field or id faults instead. Every commit came from one command-line principal with no AI actor.

**Table 4.** X4 results (enumerated cases).

| Class | Cases (workspaces) | Refused, state unchanged | Fault types | Refusal path |
|---|---|---|---|---|
| Stale base revision | 80 (8) | 80 | 1 | `ws.service.stale`, exit 7 |
| Locked track | 80 (8) | 80 | 1 | `ws.service.locked`, exit 7 |
| Invalid content | 80 (8) | 80 | 10 (7 out-of-range fields, 3 id faults) | exit 4 range checks: 56; exit 5 id check: 24 |
| Control (valid edit) | 80 (8) | 80 accepted | 1 | - |

The 240 faults exercise 12 fault types and four refusal paths, and each class is narrower than its name: each stale
edit also reverts every intervening commit, so any check refuses it; the lock is a flag inside the submitted score;
56 invalid edits are range checks; all controls ran before any lock existed, so false refusals are unmeasured; and
X4's command-line principal is the person by construction, so X4 cannot show that locks hold against an agent. X4 therefore does not separate this design from a simpler whole-score check, and
persistent locks across actors remain design only.

### 5.5 X5: Roundtrip compile, decompile, compile

The main X5 finding is an engine defect that the roundtrip exposed. The engines emit same-pitch overlapping notes on
one track, which a standard MIDI file cannot pair unambiguously (a note-off does not say which same-key note it ends),
in 22 of 24 generated projects: 2,505 of 57,529 note events (4.4%), 24 to 302
per affected piece. MIDI export rewrites these silently, and the decompiler drops them with a counted warning, so
compile, decompile and compile gave identical note events for only 2 of the 24 generated projects (median preserved
fraction 0.954). The MGL fixtures gave 19 of 20, but their roundtrip mostly exercises explicit-note serialisation.
The decompiler never re-runs engines: it writes each track's notes as one exact-note PATCH in an engine-free plan, so the
roundtrip tests note serialisation, not recovery of the original plan.
*Post hoc*, all 2,521 lost events (fixtures included) were same-pitch overlaps, none was added, and the decompiler's
warnings sum to exactly 2,521; the run log had truncated those warnings, and the first draft misattributed the losses
(Appendix G.5). The preregistered MIDI export and re-import, and the tempo and metre map comparisons, were not run.
Such counts differ between tools and metrics (Appendix G.5), so ours hold for one comparison (note events) only.

### 5.6 X6: Metric behaviour under predeclared perturbations

X6 repeated the tests of an earlier metric study (repository record MG-287) on the 24 prose-arm pieces: tempo ×1.3, velocity ×0.82,
transposition +5 and a within-track pitch shuffle. A metric passes invariance if at least 90% of pieces change by at
most 0.05, and known groups if at least 70% fall after the shuffle with Holm-corrected p ≤ 0.05.

**Table 5.** X6 results (full table: Appendix G.6).

| Metric | Invariant (tempo / velocity / transpose) | Shuffle: lower / n | Known-groups |
|---|---|---|---|
| melody.phrase_development | yes / yes / yes | 19/24 (5 unchanged) | pass |
| melody.leap_recovery | yes / yes / yes | 22/24 | pass |
| harmony.chord_tone_ratio | yes / yes / yes | 24/24 | pass |
| melody.stepwise_ratio | yes / yes / yes | 24/24 | pass |
| melody.motif_recurrence | yes / yes / yes | 24/24 | pass |
| melody.interval_entropy | yes / yes / yes | 3/24 (rises) | misassigned |
| rhythm.accent_alignment | yes / **no (11/24 within)** / yes | 0/24 | misassigned (rhythm metric) |
| interval.gap_fill | not reported by the CLI | - | missing |

Five of five testable pitch metrics passed, but leap recovery and phrase development failed the same test in the
earlier study, for unknown reasons. Our plan misassigned two metrics: interval entropy rises under shuffle, as an entropy should, and
accent alignment is a rhythm metric. Accent alignment also failed velocity invariance, where it had passed in the earlier study.
Two limits weaken every row: the base was analysed from the original file and each perturbation from a re-serialised
one, with no identity control, so perturbation and serialisation effects are confounded (the velocity failure could
partly be a serialisation effect); and the material is narrow and comes from the system itself (Section 7). Each row is a sensitivity screen (one full shuffle, a fixed 0.05 tolerance), not an equivalence test.
These are construct checks, not quality measures.

### 5.7 X7: Pareto vs a single score

For each brief, 10 generations (seeds 1-10) were scored on five objectives. A mean 0.68 of non-dominated candidates lay
outside the composite score's top 3 (bootstrap 95% 0.64-0.71). *Post hoc*, a ranking that is random with respect to
dominance gives 0.70 in expectation (permutation 95% 0.66-0.74), with a floor of 0.59, so the endpoint cannot tell the
composite from a random ranking. The composite agreed only moderately with 200 random weightings of the five objectives
(median Kendall τ 0.42), less than two random weightings agree (0.56). The objectives were nearly unrelated (median
|ρ| ≤ 0.22) and a median 8 of 10 candidates were non-dominated, which is what chance predicts: with 10 candidates and
five independent continuous objectives, 8.13 are non-dominated in expectation. Non-dominated selection returns a set of trade-off
alternatives where a weighted sum returns one point per weighting (Akhter et al. 2026; Freitas and Guimaraes 2011),
which matters only when objectives conflict and the pool populates the front; X7 met neither condition. X7 shows
nothing about better music.

### 5.8 X8: Recorded LLM-written plans on the pinned build

**Inputs.** An earlier plan benchmark (repository record MG-286, 2026-12-01/02) had Claude (`claude-opus-5-5`, effort
low) and a local Qwen model (`qwen/qwen3.8-27b`, Q4_K_M) write MGL plans for 30 development prompts, with and without
two read-only MGL tools; its offline arms are those of Section 5.10. Its harness (`real_validation bench`, engine
fallback off) sent the compiler's diagnostics back after a rejected plan and allowed up to two such repair turns,
where the product allows one (Section 3.1). The repair content also differed: the harness returned the full
diagnostics with hints, while the product's repair turn sends only diagnostic codes and locations, without the rejected
plan (`llm_song_plan.cpp:155-166` at f30c9b8d). It recorded each accepted plan's hash and MIDI hash (export version 1).
Accepted plans exist for 183 of 229 recorded cells (54 Claude direct, 55 Claude with tools, 46 Qwen direct, 28 Qwen
with tools); the 2 Claude and 44 Qwen cells that failed have no plan. Of these 46, 37 failed with no compiler diagnostic (by their error strings, on the output budget or the tool protocol; those
strings were in the lost raw record), 4 on syntax
(all after truncated earlier turns, also by the lost error strings), 3 on unknown names and 2 in other checks (an engine precondition after validation
and a patch overlap); failed cells keep an error string with code and position, not the rejected text, and repair-turn
diagnostics were not recorded. Grammar-constrained decoding could have prevented at most the 4 syntax failures, or
7 with the engine and theme names enumerated in the grammar. Of the 183, 48 were accepted without a repair
turn (0, 14, 6 and 28 by arm; all 28 Qwen-tools plans and 6 of the 14 Claude-tools plans had made tool calls (`mgl_check` or `mgl_engines`) inside the loop), 77 after one and 58 after two (42 Claude direct, 16 Qwen direct). These repair-turn counts and the tool-call counts
were read from the raw MG-286 cell file on 2026-12-03 (EST; 2026-12-04 UTC). The raw MG-286 record was found missing from disk on
2026-12-07 (deviation 23). No committed result file holds these counts, so they can no longer be re-verified. The
other X8 counts are kept in committed result files (`exp/x8-results.json` and the corpus census). Those cannot be
recomputed either, because their inputs are gone. Their 187 input hashes are committed and would verify a restore.
X8 therefore asks whether accepted
plans stay valid on another build, not how often models write valid MGL. Every plan file matched its recorded hash, and
each cell holds one model answer. Measure 5 uses the 176 plans at seeds 2026 (30 prompts) and 7 (25-26 prompts); 7
extra Qwen plans at seed 99 enter the other measures only.

**Table 5a.** X8 denominators.

| Step | Count | Source |
|---|---|---|
| Recorded cells | 229 | committed results |
| Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed results |
| Accepted (0, 1 or 2 repair turns: 48, 77, 58) | 183 | committed results; the split from the lost raw record only |
| Scored for stated attributes (seeds 2026 and 7) | 176 | committed results |
| Seed 99, measures 1-4 and 6 only | 7 | committed results |

A regenerated corpus (X38, deviations 23-25) reran the same prompts, settings, seeds and turn structure on two later
builds. It is a new sample, not the record: its plans have new bytes and hashes, and the Claude tools arm covers
seed 7 only. Figures measured on it are reported beside the originals and labelled as a new sample. They neither
confirm nor correct the 48, 77 and 58.

**The earlier build.** By timestamps, the Claude cells ran on the harness of commit d1a4b24a and the Qwen cells on
the same branch up to cb7a4656, with identical engine, MGL and export code. Between d1a4b24a and the pin (315 commits), the
sources and headers of the plan language, engines, analysis, core, MIDI, export and evolution changed in 10 files
(+164/-19 lines) from three commits: MIDI export version 2, and performance and import-bound changes that keep
results identical; the plan-language sources, engines and command line did not change (Appendix G.8). Both builds ran
from the same repository path and Qt installation (machine identity was not recorded); the earlier compiler version
was not recorded. The harness compiled through the core library,
X8 through the CLI's `mgl compile`. Cross-build identity is therefore expected from this small code distance; it shows
that the export change stayed confined to overlaps and that the two entry points agree.

**Plan and run.** The X8 analysis plan was committed (0f939fec, 2026-12-03 23:53:39 UTC) before any measurement and
discloses a pre-plan look (one plan compiled once to learn the hash convention; keyword frequencies over the plans).
The analysis script was written after the run, and the post hoc analyses are listed in deviation 22 and Appendix G.8. The run
issued 1,036 commands in 26 seconds, none with a non-zero exit, using only the pinned `midigenesis.exe`, with no
provider call, and hashed 187 inputs. The plan fixes six measures: (1) acceptance by `mgl validate` and `mgl compile`
at the cell's seed; (2) determinism, a second compile in a separate process; (3) roundtrip, decompile then recompile;
(4) a census of the pinned realisation against the recorded hash; (5) stated attributes of LLM plans against two
parser-only proxies on the same prompts; and (6) construct usage. A same-team repetition by a second agent session (not an independent reproduction
in ACM's terms) reran the analysis,
reproduced both result files byte for byte, and recompiled a random sample of plans (its report was a working note of
that session; the research ledger records its outcome, not its runs).

**Table 6.** X8 measures 1-4 (counts per plan file).

| Arm | Plans | Still valid and compile | Byte-identical rerun | Roundtrip identical events | Identical to recorded hash |
|---|---|---|---|---|---|
| Claude, direct MGL | 54 | 54 | 54 | 54 | 54 |
| Claude, with tools | 55 | 55 | 55 | 55 | 55 |
| Qwen, direct MGL | 46 | 46 | 46 | 46 | 46 |
| Qwen, with tools | 28 | 28 | 28 | 26 (minimum preserved 0.989) | 28 |
| All | 183 | 183 | 183 | 181 (the same 2 overlap plans) | 183 (those 2 via version-1 re-encoding) |

All 183 plans remained valid and compiled with no engine-fallback line; compiler messages were warnings and notes
only. All 183 realisations were byte-identical on rerun and identical to the hash recorded on the earlier build. For
181 the CLI bytes matched directly. The other 2 contain same-pitch overlaps, where the pinned CLI's MIDI export version
2 differs from version 1 by design; a re-encoder, trusted because it reproduced the CLI's version-2 bytes for all 183
realisations, gave version-1 bytes equal to the recorded hash. No row drifted and none was incomparable. The roundtrip
lost 8 note events in the same two plans and added none, all 8 same-pitch overlaps that the decompiler reported. As in X5,
this roundtrip serialises notes into an engine-free plan; it does not recover the model's plan.

*Compile ok means accepted, not realised as written.* In 79 of 183 plans (38 of 54, 23 of 55, 5 of 46 and 13 of 28 by
arm) the compiler noted constructs it validates but does not generate, namely energy-ramp ends and cadence goals.

**Stated attributes (measure 5).** The benchmark kept no per-attribute adherence for its other arms, and MGL has no
genre field, so each LLM plan is compared with two pinned-build proxies on the same prompt and seed: P-text (`generate
--prompt TEXT`) and P-hint (the same plus the tempo hint, and the genre as a preset where it is one). The LLM arms
received the prompt text plus the tempo and genre hints. Key is scored from the declared key, tempo from the first
tempo within ±1 BPM of the hint, and metre where a fraction is written (2 prompts). Intention-to-treat (ITT) counts a
failed cell as not adherent; per-protocol (PP) uses realised cells only.

**Table 7.** X8 stated attributes, seed 2026 (seed 7 in Appendix G.8).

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
parser read the stated key in 18 of 30 prompts, so the contrast is a deterministic property of the rule parser's
coverage, not a sampled effect or musicianship (exploratory tests in Appendix G.8). Also *post hoc*, notes stay inside
the declared scale (duration-weighted median share 0.98-1.00 per LLM arm; 2 of 45 scorable Qwen direct plans below
0.8), but P-text, whose declared key was wrong for 10 prompts, also scores 0.98, so the share checks that declaration
and notes agree, not the key.

**Constructs the models wrote (measure 6).** Every arm named engines, roles and registers in nearly every plan, and the
median plan had 5 sections and 5 tracks; named themes appeared in 17-54 plans per arm, and derived themes, phrases and
energy ramps less often (Appendix G.8, Table G8c). This describes what the models wrote, not what the compiler
realised; arms are not compared.

**Scope of X8.** For one machine, one build pair and the recorded seeds, X8 supports the following. Plans the earlier
build had accepted (183 of 229 cells, 58 (a count from the raw record, which was lost and cannot be re-checked) after a second repair
turn the product does not allow) remained valid on the
pinned build. Their realisations were bitwise deterministic and identical to the earlier build's (2 via version-1
re-encoding), and decompiling and recompiling them was nearly lossless. The 176 scored plans declared the stated key
and hinted tempo, and the 10 with a stated metre declared it. The rule parser misses keys in two phrasings, and
Qwen's acceptance rate dominates its ITT counts. X8 does not support claims of musical quality, effects of constructs
the compiler does not realise, model variability (one recorded sample per cell; seed 7 is a second sample on the LLM
side only), generalisation beyond 30 development prompts, comparisons with the benchmark's other arms or between Claude
and Qwen, a tempo advantage for LLMs, or adherence beyond declared metadata. Sections 7 and 8 refer to this scope.

### 5.9 Design limits of X1-X7 and the planned reruns

Table 8 gives, per experiment, the design limit, the post hoc finding it hid and a planned rerun, none yet run.

**Table 8.** Design limits and planned reruns.

| Exp. | Limit by design | Post hoc finding (exploratory) | Planned rerun |
|---|---|---|---|
| X1 | One machine, one build, no perturbation; a generic property | - | Repeat census across two build configurations and a floating-point ablation |
| X2 | Metre, and tempo and key in the structured arm, met by construction | Parser fell back to its default genre for 18 of 23 non-default names | Meaning-preserving paraphrases of the briefs on the offline parser, with an identity baseline |
| X3 | Fractional levels truncated to three integer levels; ρ ignores magnitude | Levels 1-4 distinct; `energy` output identical from 0 to 0.5 | 11 levels including fractional ones, with a permutation null and a dead-zone falsifier |
| X4 | Stale edits revert intervening commits; controls before any lock | - | Disjoint, adjacent and overlapping proposals from several principals, locks on and off, false-refusal rate |
| X5 | MIDI export and re-import not run | Engines emit same-pitch overlaps in 22 of 24 projects | Export roundtrip with two comparison methods |
| X6 | No identity re-serialisation; one blunt shuffle; one preset dominates | Two metrics misassigned by the plan | Graded planted levels with an untouched baseline and constant and random control metrics |
| X7 | Random-ranking expectation 0.70 next to a floor of 0.59; pools of 10 | Endpoint indistinguishable from random | Four rankers on 48 pools of 32 candidates; with five independent objectives 20.2 of 32 are non-dominated by chance, so the secondary non-dominated-share endpoint needs two or three objectives with measured conflict |

### 5.10 Earlier negative results

Two earlier studies in our repository, run under their own protocols, gave negative results, and negative findings delimit hypotheses only for the configurations tested (Dacrema et al. 2019; Melis et al. 2018).
In the offline arms of the earlier plan benchmark, MGL with algorithmic critique scored lower than the earlier
procedural generator on its primary objective, an energy-arc fit (mean difference -0.152, r = -0.920, Holm-significant
in that study's own analysis; read here as exploratory),
**against its preregistered hypothesis**, and its critique fitness includes two metrics later found gameable. The
earlier metric study recorded **11 failures** over 36 synthetic pieces, among them an energy-arc objective unknown on
every piece and two metrics gameable under weak mutation; under strong optimisation a proxy can rise while the target
falls (Gao, Schulman and Hilton 2023; Jaques et al. 2017), and the product's evolutionary search iterates selection on such metrics
(Appendix G.9).

### 5.11 Exploratory provider observations: a catalogue of failure modes

Exploratory provider runs outside our analysis plans, mostly one run per cell and on other builds, show five failure
modes (counts in Appendix B; no comparison of models, plans or tools): plans refused after one repair turn; brief
attributes lost between brief and plan (a default `Tempo: 120 BPM` line overrode the prose tempo, fixed after the
pin); output cut off by reasoning in the local model; tool use that varied with settings from 0 to 520 calls; and a
diagnosis tool that misled on 2 of 4 songs. Tool observations can ground a model in computed facts (Yao et al. 2023;
Gou et al. 2024), but this was shown for search, a calculator (one fine-tuned model) and, by small or mixed margins, interpreters, not note inspection. Tool access
by itself is not enough: in one preprint on long delegated document edits (52 domains, music notation among them),
four models given generic file and Python tools damaged documents more than without tools (Laban et al. 2026), and
in one music-analysis preprint models followed a tool's stated conclusion even when it was wrong and failed more often
as the reasoning left to them grew (Rajesh et al. 2026). None of this tests
whether tools help.

### 5.12 Claims-versus-code audit

After the first draft, every statement in the manuscript, the argument nodes or the analysis plan that rested on
design text was re-read against the code. The audit found 23 items (20 distinct issues): 10 statements the code
contradicted, 7 whose scope had to be stated, 4 from review rounds and 2 from code checks. Every item but one is now
stated for the pinned build; the project has since fixed 20 of items 1-23 on its main branch (items 8 and 13 in part) and both
items added later (24, 25); items 16 and 17 need no code change and item 1 is stated, not fixed (Appendix A). None changed an X1-X7 number. The audit is a finding about method: a description first written from
design documents needed 23 corrections once the code was read (Appendix G.10).

### 5.13 RC1 exploratory runs (empty slots)

**No RC1 result is reported or predicted in this version.** The runs had not ended when this text was written. Each
slot below is filled only from verified result files, with its full denominator. Every RC1 result is exploratory. A
result is labelled as observed, product test or exploratory association, never as confirmation of a claim. Run
attempts, compositions, seeds, variants, tracks and files are counted apart. Registered grades are kept as a record
outside the main text.

- **[RC1 SLOT C, empty: run and coverage inventory.]** Planned, attempted, completed, valid, failed, skipped and
  not-run counts per entry and per arm; unique MIDI files; duplicates; seeds; models and versions; cost where known.
- **[RC1 SLOT D, empty: product tests and censuses.]** E01, E07, E26, E34, E35, E36, E41, E46, E49 and the other
  check, census and by-construction entries. Labelled product test or observed. These move no claim.
- **[RC1 SLOT E, empty: registered contrasts.]** The 17 entries registered as primaries. For each: estimate, interval,
  raw and Holm-adjusted p as computed, and the registered outcome category as a historical fact. Labelled exploratory
  association.
- **[RC1 SLOT F, empty: re-analyses of recorded X8 units.]** E56, E57, E58. Description only.
- **[RC1 SLOT G, empty: paid supplement and RP-031.]** Arms A+B, D and C as run under items 32-35; cost per arm;
  failures. Exploratory; RP-031 has no significance test by its protocol.
- **[RC1 SLOT H, empty: not run or not estimable.]** Every entry or part that did not run, with its reason. Already
  declared before the runs: E43 and E63 are not run (holdout sealed); E32 part 2 is not run (item 29). A part not run
  is not counted as an exclusion unless registered as one.

**Disclosures to report beside the RC1 slots** (short summaries; `deviations.md` keeps the full text and approvals):

| Item | What must be said | Beside |
|---|---|---|
| 26 | The move of the analyses from Python to C++ was compared old against new on development, synthetic, planted and intermediate inputs only; open comparisons are deviations for E04, E07, E13, E15, E17, E32, E44, E49, E50, E51, E56, E57 and E58 | each named entry |
| 27 | E32: the album near-duplicate guard was once run by hand on registered song main-01 with five planted copy types; no statistic computed | E32 |
| 28 | E04: from 2026-12-06 a product test planted one registered positive (main-01, transposed, registered seed) and checked its detection on every test run; one of 672 positives seen as pass or fail | E04 |
| 29 | E32 part 2 declared not run before the freeze; its secondaries are not estimable, not exclusions | E32; SLOT H |
| 30 | E31 and E32: the album loop ran 30 times on registered brief clean-4 during development; only exit codes were seen | E31, E32 |
| 31 | E47: a core test scored 2 of 288 registered pairs; its logs were left unread | E47 |
| 32 | Paid requests use a 600 s timeout; an unanswered request fails and is never resent | SLOT G |
| 33 | Stage 2's n uses the share balance less a 1.00 USD margin, capped at 30; it can only lower n | SLOT G |
| 34 | Arm C admitted on measured cost, not the per-cell worst case; results exploratory | SLOT G |
| 35 | RP-031 and the paid supplement: the model was pinned by id (`claude-opus-5-5`, the newest Opus in the official model list on 2026-12-09) at the preflight and on every paid command line, with a per-line check that every requested and served model id equals the pin, instead of a live `connect` selection; results exploratory | SLOT G |

---

## 6. Blocked and deferred arms

Eight arms of the analysis plan could not run (Appendix H, Table H1). Five need provider calls under an approved cap or
a product feature: direct-notation LLM writing against MGL plus engines and against engines only, roles against a
budget-matched single agent, tool-grounded diagnosis, a matched Claude-Qwen comparison with pinned model versions, and
an album-level plan (the pinned build had no album layer; the album claim C18 is a design proposal). Three are deferred: persistence under crash injection, a
traffic-capture test of the network boundary and reference-overlap screening error rates. X8 covers a sliver of the first
arm at no cost, recorded plans against the offline parser on declared attributes; the direct-notes arm remains
blocked.

---

## 7. Threats to validity

Appendix I.1 gives the full earlier list, and Section 5.8 the scope of X8.

**[RC1 SLOT I, empty: one sentence per pipeline step (plan, structure, tools, revision, metrics, re-execution) on
what RC1 adds, written only after slots C-H are filled.]**

**Construct validity.** Every X3, X6 and X7 outcome is a symbolic metric that captures selected constructs only (Yang
and Lerch 2020; Lerch et al. 2025), none validated against listeners, and our plan misassigned two of them. The
system's metrics were tested on the system's own output with no outside reference group (a random-pitch floor, or
plans by other authors), so each X6 pass licenses only a narrow reading; for example, chord-tone ratio falls when
on-beat notes lose the chord membership the engines place. X8's recorded plans are outside material, but X8 ran no
metric on them. X2 and X8 scored declared metadata, not attributes realised in the notes.

**Internal validity.** X2's ceiling is a design artefact; the post hoc analyses were added after a review had seen the
results and correct interpretations rather than add claims. X4's cases are enumerated and sequential, so no refusal
rate is estimated. X6 and X7 values come from 360 unlogged runs, and X6 confounds perturbation with re-serialisation.
X8's analysis code postdates its run (its plan does not), its inputs are plans already accepted after up to two repair
turns, and its parser-only proxies are not the recorded benchmark arms.

**External validity.** One machine, one build, a compiler version recovered post hoc; template prose with 19 of 24
pieces on one preset; MGL fixtures written by one LLM coding agent (Claude Code); and, in X8, 30 development prompts with
one recorded answer per cell from one version of each model.

**Conclusion validity.** X3 has 6 strategies per parameter, X7's correlations rest on 10 candidates each, X8's key
contrast reflects parser coverage rather than a sampled effect, and exploratory provider runs support no inference. The
protocol asked for pilot variance to inform sample sizes; no sample-size or sensitivity analysis was made. The X6 p
values and X7 intervals treat the 24 pieces as independent although 19 of them (and 190 of 240 composites) share one
preset, so they overstate precision.

### 7.1 Objections from two simulated review waves, and a fact audit

Earlier, while a submission was still planned, we ran two review waves and a fact audit, all **done by LLM agents, not people**. In the first wave, a review panel that was **simulated by LLM agents, not people**. Six agent referees, each
given the lens of one field (music information retrieval, LLM agents, human-computer interaction, evaluation
statistics, software systems, and ethics and creative practice), read the claims assigned to their field, searched
the literature through a metered scholarly index and read open-access full texts. They raised 63 objections, 29 of
them major. Separate agent verifiers re-read every cited work; a work entered the paper's evidence only on a verifier's
"supports" verdict, and they caught 14 false or overstated referee statements. We answered 5 objections with verified
counter-evidence, 2 with evidence plus narrower wording, 34 by narrowing a claim, 20 by concession, and recorded 2 as
already answered; none was dropped. Thirteen supporting links and 30 contrary or context entries were added.
The record is in `docs/lab/paper/archive/review-wave1/` (reports, verifications, decisions, and a claim-strength register
graded before and after). The first wave's major objections and where they changed the paper:

- **Novelty of the pattern** (agents). A model writing a formal artefact that a deterministic program executes is
  established outside music (Section 2.1). We now say MidiGenesis is a music instance of that pattern; what differs among the sixteen systems compared is
  the instance and its audit.
- **Music-trained generators and learned structure** (MIR). Layout-conditioned learned models recover long-range
  structure without an LLM plan, and structure scores and listener ratings come apart. Music-trained generators are
  named as the stronger comparator class, outside our comparison (Appendix C.1), and no structure claim is made for
  realised plans (Section 9).
- **X8 key adherence** (MIR, statistics, agents). The key contrast measures the rule parser's phrasing coverage on the
  tuning prompts, not the models; the abstract and conclusion now say so.
- **X7 is uninformative** (statistics). With 10 candidates and five independent objectives, 8.13 non-dominated
  candidates are expected by chance, which X7 observed (Section 5.7); the rerun's secondary endpoint is redesigned
  (Table 8).
- **Statistics** (statistics). Pseudo-replication on one preset and the missing sample-size step are now named threats.
  "Reproducible" is defined as same-machine, same-build repeatability, and outside readers cannot yet re-execute the
  study.
- **Determinism across machines** (systems). The Gaussian sampler, the four chaotic maps and at least six further generator
  files call library transcendental functions, so byte identity holds for one binary and runtime library (Section 5.1, limitation 10);
  the second wave added that these calls reach default humanisation and `contour_wave`.
- **Locks and the command line** (systems). Locks bind roles, not authenticated callers, and every command-line call
  acts as the person (Section 3.6, limitation 11). A fix and an end-to-end refusal test are planned after the pin.
- **Spend and resend bounds** (agents, systems). By construction the layer bounds the request count and declared
  output; the money bound is an estimate, and resend below the application layer is untested (Section 3.4).
- **Editability and export losses** (HCI). "Editable" became "standard-format"; no export was opened in a DAW or
  notation editor, and MusicXML export losses are listed (Section 3.8).
- **Disclosure through tools** (ethics). Tool-using role tasks sent note content (Section 3.4, Appendix C.3).
- **Memorised melodies, cultural scope, AI involvement, effects on musicians** (ethics). Model-written motifs reach
  the notes unscreened (Section 9); the musical scope is Western and twelve-tone (limitation 9); the statement on AI
  assistance now lists the agent work; and a short section on ethical considerations was added.
- **Missing co-creation and closest-work literature** (HCI, systems). Added to Section 2.
- **Album claim** (MIR). Kept, as the project's claim set requires, but marked as a design proposal: no study of
  generated albums exists and RQ18 has not run; album coherence also rests on thematic and lyrical threads that a MIDI
  plan does not represent.

Under a fixed rubric, the first wave left 3 claims at grade A, 12 at B, 5 at C and none at D; before it, the split
was 4, 11, 5 and 0. One claim fell from A to B (the spend bound).

**Citation health.** Every work in the source register with an identifier (644 of 665; 21 without one or not indexed)
was looked up in a scholarly index for retraction, type, date and a version of record: none was retracted, and none of
the works we label as preprints has a version of record we could match by first author and title. For the 302 works
behind counted links, the newest citing works seeded the second wave.

**Fact audit.** Five agents checked 586 statements of the manuscript, every number, every finding attributed to a
cited work and every statement about the code, against the committed result files, the code at the pin and the
verified findings: 531 were verified, 30 were wrong and 5 could not be verified. The wrong and unverifiable statements were
fixed or softened, and one was kept with a stated reason (`archive/review-wave2/fact-fixes.md`);
none changed a measured X1-X8 result. They were stale post-pin counts, author lists, section cross-references and
descriptive statements, for example the description of X4's edits and the number of fixed audit items.

**Second wave.** Five further agent referees took lenses the first wave lacked (computational creativity and
composition, programming languages, research software engineering, music copyright and licensing, and DAW production
practice), each reading 8 claims so that every claim had two readers. They raised 49 objections, 20 of them major;
verifiers checked 58 candidate works and caught 14 false or overstated referee statements. We answered 3 with
verified evidence, 32 by narrowing and 14 by concession; seven counted links and 31 contrary or context entries were
added. The record is in
`docs/lab/paper/archive/review-wave2/`. The major objections and where they changed the paper:

- **"Typed" and "roundtrip"** (programming languages). MGL is now called schema- and range-validated, with what is
  checked stated (Section 3.2); the roundtrip is note serialisation into an engine-free plan, not recovery of the plan
  (Abstract, Sections 5.5 and 5.8).
- **Repair content** (programming languages). X8's harness sent full diagnostics with hints; the product sends codes
  and locations only, so the 125 of 183 accepted within one repair turn do not estimate the product; that count also rests on the lost
  raw record (Section 5.8).
- **Typicality** (computational creativity). Guard bands, the reviser and the ranking favour output near the band, and
  no novelty measure balances them (limitation 13); how much the plan determines is unmeasured (limitation 14).
- **Reproducibility and artifact** (research software). Continuous-integration and study builds agree on pinned MIDI
  hashes on one operating system family; fixture hashes fail on a CRLF checkout; the artifact gaps, licence classes and
  the X8 check as a same-team repetition are stated (reproducibility statement).
- **Marks, screening and consent** (copyright). Both export formats have fields for AI-involvement marks and the build
  writes none; "originality screening" is now reference-overlap screening, uncalibrated; consent records agreement to
  send, not rights to the material (Sections 3.8, 9, Ethical considerations).
- **Production practice** (DAW). The stale-edit guarantee is stated for turn-taking or branch-based work; articulation
  and per-note expression are outside the controlled parameters; section plans state arrangement targets but no
  automation; MidiGenesis runs outside any DAW (Sections 2, 3.6, Appendix G.3).

After the second wave the rubric, now counting a claim-level concession like a conceded reason, gives 0 claims at A,
15 at B, 5 at C and none at D: C06, C15 and C16 fell to B because each now states an unmeasured weakness of its own
mechanism (`archive/review-wave1/claim-strength.md`, Round 2). Simulated waves do not replace review by people with standing in
these fields; they can miss what such people would see and agree with themselves more than independent referees
would.

---

## 8. Limitations

Beyond the threats above (full list of the earlier limitations in Appendix I.2):
1. **One machine and one build;** X8's cross-build identity covers two builds of one project, 10 changed core files
   apart.
2. **No language model was run;** X8 replays one recorded, accepted answer per cell (Section 5.8).
3. **The prose parser** caused the X2 ceiling, mapped 18 of 23 non-default genres to one preset and, in X8, missed keys
   in two phrasing classes; an unrecognised genre name falls back to the default preset without notice.
4. **Metrics:** two misassigned, one failed velocity invariance, two were gameable in the earlier metric study, and 71
   of 110 (gap fill among them) cannot be reached from the command line.
5. **X4** has one principal, sequential command-line edits and no false-refusal measure, which SeraEdit's R1 manuscript
   reports and we lack; unchanged state after a refusal follows from the design (Appendix I.2).
6. **X5 and X8 roundtrips** use compile, decompile and compile only; MIDI export and re-import was not run.
7. **Unrealised constructs:** 79 of 183 recorded plans carry constructs the compiler validates but does not generate.
8. **Untested:** the direct-notes path, 11 of 20 roles and every human-facing property; some inventory counts come from
   an unpinned binary (Appendix E.1), and much of the design rationale is literature by analogy (Appendix C).
9. **Musical scope:** the 52 genre profiles are Western popular, art and jazz idioms; scales are twelve-tone
   equal-tempered pitch-class sets; the key and chord-tone metrics assume functional tonality; there is no tuning
   table or microtonal engine. Results and metrics say nothing about other traditions.
10. **Platform dependence of determinism:** the Gaussian sampler, the four chaotic maps and at least six further
   generator files call the C math library (for example `log`, `exp`, `pow`, `sin`, `cos`), whose results can differ between runtime versions; these calls reach default humanisation and
   `contour_wave`, so X1's `generate` pairs and X8's plans depend on them. X1's identity holds for one machine at
   one update level.
11. **Lock authority:** locks bind roles, not authenticated callers; every command-line call acts as the person, who
   may unlock, so an agent with shell access can clear a lock.
12. **No cost or energy accounting** for the language-model stage beyond the recorded spend of exploratory runs.
13. **Selection toward typical output:** guard bands, a reviser that rejects guarded regressions and ranking on the same
   measures favour output close to the band, typical within the style; no novelty or surprise measure balances them, and
   this selection pressure is unmeasured.
14. **How much the plan determines** the music is unmeasured; a plan-sensitivity analysis (vary one plan field, hold
   the seed) is future work.
15. **Thin direct literature for some claims** (REV-09 audit of the 392 counted links). By direct evidence, the
   weakest claims are C07, C09, C08, C19 and C03. C12's direct evidence all comes from outside music (general LLM
   systems and other fields). 8 of the 80 reasons have no direct work: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2,
   C12-R3, C18-R3 and C19-R1; analogous or background sources fill their two-work minimum.
16. **Metric validity** (REV-12 audit). Only 8 of the 124 metrics in the current registry (110 in the unpinned
   inventory above) have any construct evidence (a known-groups or invariance check), from the earlier metric study
   and X6. Every metric check so far used
   the system's own outputs only, with no outside reference material. Our MIDI export does not write the chord
   map, motif records, planned section energy and tension, or track roles (Section 3.8), so metrics that read them
   lose or change their input after export and re-import. No metric has listener evidence; no listening study was run.
17. **The X8 inputs are lost.** The raw MG-286 record, from which X8's plans came, was found missing on 2026-12-07.
   X8's committed counts stand as recorded but cannot be recomputed. The repair-turn split (48, 77, 58), the
   tool-call counts and the 125 within one turn came only from the raw file and cannot be re-verified. A regenerated
   corpus (X38) is a new sample, not a restore (Section 5.8, deviations 23-25).
18. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**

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
5. That roles, tools, critics or several agents help. Apart from the paid supplement's exploratory arm C against arm D
   (Section 5.13), those comparisons did not run at matched budget.
6. That Claude and Qwen, or any two models, differ in ability.
7. That any metric measures musical quality, or that Pareto or composite selection picks better pieces.
8. That the plan/engine split causes any result. No ablation isolates it.
9. That realised plans have long-range or album-level structure that a listener would perceive.
10. Determinism beyond one machine and build, or for the LLM step. LLM outputs are recorded but not shown to be
    reproducible: hosted API outputs often differ at temperature 0, and local Qwen repeatability is untested.
11. Independent reproduction. Same-team reruns are repetitions, not reproduction.
12. Edit safety beyond the paths tested (one CLI principal in X4), or safety of AI-proposed edits in general.
13. A privacy guarantee, or that no data leaves the machine, beyond what a run observed.
14. Tamper-evident provenance, or note-level attribution of who wrote what.
15. Originality, freedom from memorised melodies, or legal non-infringement.
16. Novelty of the architecture as a whole, or that any component is "first". Prior art exists for each part.
17. That literature about other systems is evidence about this one.
18. That any RC1 result is confirmatory, or that a registered primary "supports" a claim beyond its exploratory
    estimate.
19. That simulated, AI-assisted reviews are peer review.
20. That RC1 data are a fresh test set for the $400 study. Data seen in RC1 are never reused as a holdout.

The "$400 study" is the later 400 USD study named in the abstract. The notes below give the evidence behind some of
these items; they are kept from the earlier text of this section.

- **No better music, quality, coherence or creativity,** absolutely or against any system in Table 1.
- **Not that a plan language beats direct LLM notes.** The direct-notes arm is blocked, and X8 compares plans only with
  a rule parser on declared metadata. In StruSpec, a correct contract shown before generation lowered first-attempt
  success (Ding 2026), so a typed intermediate language is not automatically a better interface.
- **Not that "compiles" means correct, or that models write valid MGL unaided.** MGL validation is an admission check
  (compare StruSpec's 81.03% compiled and 15.98% correct; Ding 2026); X8's 79 plans with unrealised constructs show
  that accepted is not realised, and its inputs were accepted after up to two repair turns.
- **Not that roles or tools help, or how models compare.** Those arms are blocked; X8 contrasts no models.
- **Not that metrics measure quality,** or that Pareto selection picks better pieces (X6, X7, the earlier metric
  study).
- **Not cross-machine or LLM-level determinism** (X1, X8: one machine).
- **Not a privacy guarantee, edit safety beyond X4, or safety for AI-proposed edits.**
- **Not that the plan/engine separation causes any result.** No ablation tested it.
- **Not that realised plans have long-range structure.** No long-range structure measure was computed on realised
  plans against a human reference, and the plan route was not compared with learned full-song generators.
- **Not that generated melodies are free of memorised material.** MGL's `THEME ... MOTIF` carries literal pitch
  sequences written by the model (137 of the 183 replayed plans contain one), and the compiler realises them; the
  only screen compares output with a user-approved library, not with any model's training material. The 137 sequences
  were not screened against any melody collection; an offline screen against public-domain tune corpora would give a
  lower bound only.
- **Not tamper-evident provenance or note-level attribution.** The record is inspectable by its user, but it lives in a
  user-writable file; the model label is kept only on agent patches and approvals, and records are per revision of the
  whole score, so they do not show which notes a person or a model wrote.
- **Not originality or legal non-infringement.** Similarity screens can flag near-literal overlap with stated
  references (Yin et al. 2022; Malandrino et al. 2022; studies with no copying ground truth or with cutoffs fitted on the authors' own cases); but see Velardo et al. (2016): melodic similarity has no
  agreed definition or shared ground truth. Similarity and diversity measures are corpus-relative diagnostics, not legal
  tests; a similarity screen is not a sound check and must not become a revision target. The screen was not tested
  here.

---

## 10. Conclusion

MidiGenesis puts a schema- and range-validated plan language, seeded engines and one revisioned workspace between a language model and the
notes. We audited that substrate offline on one pinned build. Its strongest result concerns model output: the 183
plans an earlier build had accepted from Claude and Qwen (of 229 recorded cells, 58 (a count from the raw record, which was lost and cannot be re-checked) after a
second repair turn) all
remained valid, realised byte-identically on rerun and identically to the earlier build's output, and roundtripped
with 8 lost notes. Separately, the 176 scored plans copied the stated key and hinted tempo into their metadata, where
the rule parser missed keys in two phrasing classes; on the 30 tuning prompts, counting failed cells, the Qwen
pipelines met the stated key in 23 and 13 prompts against the parser's 20, which measures the parser's phrasing
coverage, not the models. Seven planned experiments add that the engines repeated exactly on one machine and build, that
the workspace refused every injected stale, locked and invalid whole-score edit, that the engines emit same-pitch
overlaps MIDI cannot hold, and that several metrics fail or were misassigned. They also show the limits of our own
plan: a ceiling, a truncated parameter test and a ranking endpoint that a random ranking matches. None of this says
the music is good, that plans beat notes, or that roles, tools or models differ. When those arms run, replay lets the
engine stage be re-executed exactly for each plan and seed on the same binary and runtime library, so engine output can be held fixed or sampled
deliberately. Recorded trails make inspection possible without ensuring it (Pineau et al. 2021; Raji et al. 2020),
and LLM results remain recorded but not shown to be reproducible (hosted outputs often differ at temperature 0; local
Qwen repeatability is untested). The registered primary question stays unanswered here and passes
unchanged to the later 400 USD study, which cites this report only as design rationale.

### Future work

1. Run the blocked provider arms (direct notes, roles, tool-grounded diagnosis, model comparison) under an approved
   cap, with matched budgets, several runs per cell, pinned model versions and the product's repair limit.
2. Run the reruns of Table 8 under a new plan committed before the runs, and extend X6 and X7 to X8's recorded plans
   and to a random floor as outside reference groups.
3. Score realised (not declared) attributes and the sections and chords a brief requests.
4. Add an in-process metric harness for all 110 metrics, and repeat X1 and X8 across machines and compilers.
5. Run the deferred tests (crash injection, traffic capture, reference-overlap screening; for traffic, an
   operating-system egress capture of one offline and one declined-consent run is the cheapest test), and check SeraEdit and M6(GPT)3
   against their versions of record.

---

## Reproducibility statement and artifact availability

Source, scripts, briefs, both analysis plans, the deviations file, the manifest and the run logs are in the
repository (internal; no public URL for this report) at pinned commit `f30c9b8d`, under the MIT licence; executables are identified
in Section 4.2, and run outputs, stored outside version control, by the hashes in `artifact-manifest.json`. Commit ids in this paper were re-pointed on 2026-12-05 after a rewrite of the
repository history that gave every commit a new id with source content unchanged; the frozen preregistration and
X8 analysis plan keep the pre-rewrite id of the same pinned build. X8's 187
inputs are hashed in `exp/x8-results.json`; `x8_run.py` and `x8_analyze.py` regenerated its results until the inputs were lost (deviation 23); the hashes remain
and would verify a restore. Before the loss, a same-team repetition by a second agent session (not an independent
reproduction; its working note is not in the repository) reproduced those results byte for byte. Every deterministic result (X1, X4 and X5) is a count the scripts recompute; X8 measures 1-4 were recomputed the same way
until their inputs were lost (deviation 23), and can be recomputed again only from a hash-verified restore; the model step is not shown to be reproducible (hosted outputs often differ at temperature 0, and local Qwen repeatability is untested). Outside readers cannot yet
re-execute the study: run outputs are outside version control and the release tag is on hold, so the claim rests on
same-machine repeatability. Continuous-integration (windows-2022, Visual Studio 2022, Qt 6.8.3) and study (Visual Studio 2026, Qt 6.11.1) builds pass
the same pinned MIDI hashes when CI is green: 21 SMF hashes of the MGL corpus (2 using `contour_wave`) and 26 song hashes
through default humanisation. This is agreement across two toolchains on one operating system family, not a
cross-machine study (deviation 18); we did not check whether any CI run failed on a hash alone, and running the X1
census in CI is future work.

The fixture hashes are of files with LF line endings and fail on a default Windows checkout that converts them to
CRLF (0 of 20; 20 of 20 after LF normalisation), and X1 kept booleans, not output hashes, for the fixture compiles.
The artifact is not yet ready for an artifact evaluation. This report will not be submitted; the later 400 USD study needs its own artifact. Known gaps: no persistent
identifier; run outputs in a folder outside version control; X8 outside `artifact-manifest.json` and recorded with
absolute paths; the X4 command line not filled in; no compiler version recorded; and no generator for the manifest.
Licences differ by class: the code is MIT; the model-written plans and their outputs fall under the providers' output
terms; SoundFonts used for listening renders keep their own licences. A per-class licence statement will accompany the
release.

## Ethical considerations

MidiGenesis is meant for people who write music and want a model to draft or revise a symbolic plan that they then
edit; by design and in repository tests it is offline by default (no traffic was captured; Section 3.4), sends nothing until the person consents, and keeps the person's edits and locks
authoritative over model proposals, though locks bind roles, not callers (Section 3.6). Three effects lie outside what we tested. First, a studio that
drafts whole songs and albums can substitute for paid arranging and composing work as well as assist it; we measured
neither. Second, exported MIDI and MusicXML carry no mark that a model took part, so labelling AI involvement for
listeners and collaborators is left to the person; the project record keeps it. Whether transparency duties for
generated content, such as Article 50 of the EU AI Act, apply to plans and MIDI made this way is an open question on
which we give no legal view. Third, model-written motifs can carry
melodies from the models' training data (Section 9). The genre profiles and metrics encode Western tonal idioms
(Section 8), so defaults and metric guards can steer revisions toward them. We ran no study with people.

## Statement on AI assistance

This internal report has no target venue. Facts: the research session that wrote the MGL
fixtures, analysis plans and scripts and drafts of this manuscript is an LLM coding agent (Claude Code) directed by
the authors; most of the audited product code was also written by LLM coding agents under the authors' direction; the
literature reviews, red teams, review rounds, the claims-versus-code audit and the simulated review panel of Section
7.1 were agent work, and X8's repetition check was a second agent session of the same team, not a person; X8's plans were
written by Claude and Qwen; no experiment called a model.

---

## References

**Preprint** marks works read only as a preprint (a preprint server or a non-archival workshop version). Provenance notes on how each entry was
identified and read are in Appendix J.3.

- Sophia Abraham and Ben Bucknall (2026). Silent Updates: Measuring and Closing the Post-Deployment Disclosure Gap. AAAI/ACM Conference on AI, Ethics, and Society (AIES 2026). doi:10.1609/aies.v9i1.43123; arXiv:2608.11803.
- Rishabh Agarwal, Max Schwarzer, Pablo Samuel Castro, Aaron Courville and Marc G. Bellemare (2021). Deep Reinforcement Learning at the Edge of the Statistical Precipice. NeurIPS 2021. arXiv:2108.13264.
- Kat R. Agres, Adyasha Dash and Phoebe Chua (2023). AffectMachine-Classical: a novel system for generating affective classical music. Frontiers in Psychology 14:1158172. doi:10.3389/fpsyg.2023.1158172.
- Junaid Akhter, Paul David Fährmann, Konstantin Sonntag, Sebastian Peitz and Daniel Schwietert (2026). Common Pitfalls to Avoid While Using Multiobjective Optimization in Machine Learning. SIAM Review 68(3):656-683. doi:10.1137/24m1658875; arXiv:2405.01480.
- Allmendinger, Jaszkiewicz, Liefooghe and Tammer (2022). What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization. Computers & Operations Research 145, 105857. arXiv:2106.03275.
- Torsten Anders (2007). Composing Music by Composing Rules: Design and Usage of a Generic Music Constraint System. PhD thesis (Music Technology), School of Music & Sonic Arts, Queen's University Belfast. https://strasheela.sourceforge.net/documents/TorstenAnders-PhDThesis.pdf.
- Berk Atil, Sarp Aykent, Alexa Chittams, Lisheng Fu, Rebecca J. Passonneau, Evan Radcliffe, et al. (2025). Non-Determinism of "Deterministic" LLM System Settings in Hosted Environments. In Proceedings of the 5th Workshop on Evaluation and Comparison of NLP Systems (Eval4NLP 2025), pp. 135-148. doi:10.18653/v1/2025.eval4nlp-1.12; arXiv:2408.04667.
- Hal Berenson, Phil Bernstein, Jim Gray, Jim Melton, Elizabeth O'Neil and Patrick O'Neil (1995). A critique of ANSI SQL isolation levels. Proceedings of the 1995 ACM SIGMOD International Conference on Management of Data, pp. 1-10. doi:10.1145/223784.223785; arXiv:cs/0701157.
- Philip A. Bernstein, Vassos Hadzilacos and Nathan Goodman (1987). Concurrency Control and Recovery in Database Systems (Chapter 6, Centralized Recovery). Addison-Wesley, Reading MA (book; author-hosted free copy at Microsoft Research). https://www.microsoft.com/en-us/research/people/philbe/book/.
- Bhandari et al. (2026). Text2Score: Generating Sheet Music From Textual Prompts. arXiv preprint. arXiv:2605.13431v2. **Preprint.**
- Stella Biderman, Hailey Schoelkopf, Lintang Sutawika, Leo Gao, Jonathan Tow, Baber Abbasi, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint (v3, 31 May 2026, read). arXiv:2405.14782. **Preprint.**
- Andrew D. Birrell and Bruce Jay Nelson (1984). Implementing remote procedure calls. ACM Transactions on Computer Systems 2(1):39-59. doi:10.1145/2080.357392.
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
- Elkins et al. (2025). DAWZY: A New Addition to AI powered "Human in the Loop" Music Co-creation. NeurIPS 2025 AI for Music workshop. arXiv:2512.03289v1. **Preprint.**
- André Ricardo Ducca Fernandes, Jean-Pierre Briot, Simone Diniz Junqueira Barbosa and Hélio Côrtes Vieira Lopes (2026). From One-Shot Generation to Incremental Music Composition: Adapting a General-Purpose Instruction LLM for Persistent Symbolic Editing. arXiv preprint. doi:10.48550/arxiv.2609.34994; arXiv:2609.34994. **Preprint.**
- Jose David Fernández and Francisco Vico (2013). AI Methods in Algorithmic Composition: A Comprehensive Survey. Journal of Artificial Intelligence Research 48:513-582. doi:10.1613/jair.3908; arXiv:1402.0585.
- Francesco Foscarin, Florent Jacquemard and Raphael Fournier-S'niehotta (2019). A diff procedure for music score files. 6th International Conference on Digital Libraries for Musicology (DLfM 2019), pp. 58-64. doi:10.1145/3358664.3358671.
- A. R. R. Freitas and F. G. Guimaraes (2011). Melody Harmonization in Evolutionary Music Using Multiobjective Genetic Algorithms. Proceedings of the Sound and Music Computing Conference (SMC 2011). doi:10.5281/zenodo.849964.
- Leo Gao, John Schulman and Jacob Hilton (2023). Scaling Laws for Reward Model Overoptimization. ICML 2023. arXiv:2210.10760.
- Gao (2026). SeraEdit: Scoped and validated language-guided MusicXML editing. SoftwareX 36, 103158. doi:10.1016/j.softx.2026.103158.
- Luyu Gao, Aman Madaan, Shuyan Zhou, Uri Alon, Pengfei Liu, Yiming Yang, et al. (2023). PAL: Program-aided Language Models. ICML 2023 (PMLR 202). doi:10.48550/arxiv.2211.10435.
- Saibo Geng, Martin Josifoski, Maxime Peyrard and Robert West (2023). Grammar-Constrained Decoding for Structured NLP Tasks without Finetuning. EMNLP 2023. doi:10.48550/arxiv.2305.13971; arXiv:2305.13971.
- Jon Gillick, Adam Roberts, Jesse Engel, Douglas Eck and David Bamman (2019). Learning to Groove with Inverse Sequence Transformations. Proceedings of the 36th International Conference on Machine Learning (ICML), PMLR 97. arXiv:1905.06118.
- Tristan Glatard et al. (2015). Reproducibility of neuroimaging analyses across operating systems. Frontiers in Neuroinformatics 9:12. doi:10.3389/fninf.2015.00012.
- Raja Gond, Aditya K Kamath, Ramachandran Ramjee and Ashish Panwar (2026). LLM-42: Enabling Determinism in LLM Inference with Verified Speculation. SOSP 2026, pp. 916-931. doi:10.1145/3830418.3843901; arXiv:2601.17768 (v2 read).
- Zhibin Gou, Zhihong Shao, Yeyun Gong, Yelong Shen, Yujiu Yang, Nan Duan, et al. (2024). CRITIC: Large Language Models Can Self-Correct with Tool-Interactive Critiquing. ICLR 2024. arXiv:2305.11738.
- J. N. Gray, R. A. Lorie, G. R. Putzolu and I. L. Traiger (1976). Granularity of Locks and Degrees of Consistency in a Shared Data Base. Modelling in Data Base Management Systems (G. M. Nijssen, ed.), North-Holland, pp. 365ff. https://www.cs.purdue.edu/homes/bb/cs542-20Spr/readings/cc/granularity-locks.pdf.
- Kai Greshake, Sahar Abdelnabi, Shailesh Mishra, Christoph Endres, Thorsten Holz and Mario Fritz (2023). Not What You've Signed Up For: Compromising Real-World LLM-Integrated Applications with Indirect Prompt Injection. Proceedings of the 16th ACM Workshop on Artificial Intelligence and Security (AISec 2023), pp. 79-90. doi:10.1145/3605764.3623985; arXiv:2302.12173.
- Gaëtan Hadjeres, François Pachet and Frank Nielsen (2017). DeepBach: a Steerable Model for Bach Chorales Generation. Proceedings of the 34th International Conference on Machine Learning (ICML), PMLR 70:1362-1371. arXiv:1612.01010.
- Theo Haerder and Andreas Reuter (1983). Principles of transaction-oriented database recovery. ACM Computing Surveys 15(4):287-317. doi:10.1145/289.291.
- Cheng-Zhi Anna Huang, Hendrik Vincent Koops, Ed Newton-Rex, Monica Dinculescu and Carrie J. Cai (2020). AI Song Contest: Human-AI Co-Creation in Songwriting. ISMIR 2020. arXiv:2010.05388.
- Jan Hajic jr., Jiri Novotny, Pavel Pecina and Jaroslav Pokorny (2016). Further Steps Towards a Standard Testbed for Optical Music Recognition. Proceedings of the 17th International Society for Music Information Retrieval Conference (ISMIR 2016), New York, pp. 157-163. doi:10.5281/zenodo.1418160.
- Dorien Herremans, Ching-Hua Chuan and Elaine Chew (2017). A Functional Taxonomy of Music Generation Systems. ACM Computing Surveys 50(5):69:1-69:30. doi:10.1145/3108242; arXiv:1812.04186.
- Dorien Herremans and Elaine Chew (2019). MorpheuS: Generating Structured Music with Constrained Patterns and Tension. IEEE Transactions on Affective Computing 10(4):510-523. doi:10.1109/TAFFC.2017.2737984; arXiv:1812.04832.
- Dorien Herremans and Kenneth Sörensen (2013). Composing fifth species counterpoint music with a variable neighborhood search algorithm. Expert Systems with Applications 40(16):6427-6437. doi:10.1016/j.eswa.2013.05.071.
- Jie Huang, Xinyun Chen, Swaroop Mishra, Huaixiu Steven Zheng, Adams Wei Yu, Xinying Song, et al. (2024). Large Language Models Cannot Self-Correct Reasoning Yet. ICLR 2024. arXiv:2310.01798.
- Paul Hudak (2012). The Haskell School of Music: From Signals to Symphonies. Version 2.4 (author draft, 22 February 2012), Yale University. https://www.cs.yale.edu/homes/hudak/Papers/HSoM.pdf.
- Youssef Hamdi Zafan Ibrahim, Muhammad Ikram and Mohammed Khalaf Salama (2026). The Illusion of Local Privacy: Confidentiality Boundary Failures in Consumer LLM Serving Systems. arXiv preprint. doi:10.48550/arxiv.2609.18526; arXiv:2609.18526. **Preprint.**
- Natasha Jaques, Shixiang Gu, Dzmitry Bahdanau, Jose Miguel Hernandez-Lobato, Richard E. Turner and Douglas Eck (2017). Sequence Tutor: Conservative Fine-Tuning of Sequence Generation Models with KL-control. ICML 2017, PMLR 70. arXiv:1611.02796.
- Subbarao Kambhampati, Karthik Valmeekam, Lin Guan, Mudit Verma, Kaya Stechly, et al. (2024). Position: LLMs Can't Plan, But Can Help Planning in LLM-Modulo Frameworks. ICML 2024 position track (PMLR 235). doi:10.48550/arXiv.2402.01817; arXiv:2402.01817.
- Sayash Kapoor, Benedikt Stroebl, Zachary S. Siegel, Nitya Nadgir and Arvind Narayanan (2025). AI Agents That Matter. Transactions on Machine Learning Research. arXiv:2407.01502.
- Karystinaios (2025). WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation. ISMIR 2025 / LLM4MA. arXiv:2509.11183v1. **Preprint.**
- Robert M. Keller and David R. Morrison (2007). A Grammatical Approach to Automatic Improvisation. Proceedings of the 4th Sound and Music Computing Conference (SMC'07), Lefkada, Greece, pp. 330-337. doi:10.5281/zenodo.849479.
- Raffi Khatchadourian and Rolando Franco (2025). LLM Output Drift: Cross-Provider Validation & Mitigation for Financial Workflows. arXiv preprint (AI4F at ACM ICAIF 2025 per the arXiv comment; abstract read). arXiv:2511.07585. **Preprint.**
- Arpandeep Khatua, Hao Zhu, Peter Tran, Arya Prabhudesai, Frederic Sadrieh, et al. (2026). CooperBench: Why Coding Agents Cannot be Your Teammates Yet. arXiv preprint. arXiv:2601.13295. **Preprint.**
- Kim, Gandhi, Chung, Neubig and Donahue (2026). Decomposer: Learning to Decompile Symbolic Music to Programs. arXiv preprint. arXiv:2607.01849v1. **Preprint.**
- Martin Kleppmann, Adam Wiggins, Peter van Hardenberg and Mark McGranaghan (2019). Local-first software: you own your data, in spite of the cloud. Proceedings of the 2019 ACM SIGPLAN International Symposium on New Ideas, New Paradigms, and Reflections on Programming and Software (Onward! 2019), pp. 154-178. doi:10.1145/3359591.3359737.
- H. T. Kung and John T. Robinson (1981). On optimistic methods for concurrency control. ACM Transactions on Database Systems 6(2):213-226. doi:10.1145/319566.319567.
- Philippe Laban, Tobias Schnabel and Jennifer Neville (2026). LLMs Corrupt Your Documents When You Delegate. arXiv preprint. arXiv:2604.15597. **Preprint.**
- Alexander Lerch, Claire Arthur, Nick Bryan-Kinns, Corey Ford, Qianyi Sun and Ashvala Vinay (2025). Survey on the Evaluation of Generative Models in Music. ACM Computing Surveys 58(4):1-36. doi:10.1145/3769106; arXiv:2506.05104.
- Percy Liang, Rishi Bommasani, Tony Lee, Dimitris Tsipras, Dilara Soylu, Michihiro Yasunaga, et al. (2023). Holistic Evaluation of Language Models. Transactions on Machine Learning Research (08/2023). arXiv:2211.09110.
- Liang et al. (2024). ByteComposer: a Human-like Melody Composition Method based on Language Model Agent. arXiv preprint. arXiv:2402.17785v2. **Preprint.**
- Callie C. Liao, Duoduo Liao and Ellie L. Zhang (2026). MusiChat: Vibe Composing for Music Creation. arXiv preprint. arXiv:2607.24873. **Preprint.**
- Haoyue Liu and Xiaoying Tang (2026). Do Language Models Need Music Supervision? Verifiable Rewards for Multi-Constraint Symbolic Music Generation (MusicConstraintBench). arXiv preprint. doi:10.48550/arxiv.2609.23665; arXiv:2609.23665. **Preprint.**
- Ryan Louie, Andy Coenen, Cheng Zhi Huang, Michael Terry and Carrie J. Cai (2020). Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models. CHI 2020. doi:10.1145/3313831.3376739.
- Peiling Lu, Xin Xu, Chenfei Kang, Botao Yu, Chengyi Xing, Xu Tan, et al. (2023). MuseCoco: Generating Symbolic Music from Text. arXiv preprint. arXiv:2306.00110v1. **Preprint.**
- Lu et al. (2026). IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW. arXiv preprint. arXiv:2611.29225v1. **Preprint.**
- Michael Maddox, David Goehring, Aaron J. Elmore, Samuel Madden, Aditya Parameswaran and Amol Deshpande (2016). Decibel: The Relational Dataset Branching System. Proceedings of the VLDB Endowment 9(9):624-635. doi:10.14778/2947618.2947619.
- Delfina Malandrino, Roberto De Prisco, Mario Ianulardo and Rocco Zaccagnino (2022). An adaptive meta-heuristic for music plagiarism detection based on text similarity and clustering. Data Mining and Knowledge Discovery 36:1301-1334. doi:10.1007/s10618-022-00835-2.
- Jiri Mayer, Milan Straka, Jan Hajic jr. and Pavel Pecina (2024). Practical End-to-End Optical Music Recognition for Pianoform Music. Document Analysis and Recognition - ICDAR 2024, Lecture Notes in Computer Science, pp. 55-73. doi:10.1007/978-3-031-70552-6_4; arXiv:2403.13763.
- McClellan and Morreale (2025). It's All About Speed: AI's Impact on Workflow in Music Production. AES International Conference on Machine Learning and AI for Audio, London. Read from arXiv:2605.29931.
- Gabor Melis, Chris Dyer and Phil Blunsom (2018). On the State of the Art of Evaluation in Neural Language Models. 6th International Conference on Learning Representations (ICLR 2018), OpenReview forum ByJHuTgA-. arXiv:1707.05589.
- David Monniaux (2008). The pitfalls of verifying floating-point computations. ACM Transactions on Programming Languages and Systems 30(3):12. doi:10.1145/1353445.1353446.
- Kevin Musgrave, Serge Belongie and Ser-Nam Lim (2020). A Metric Learning Reality Check. ECCV 2020, Lecture Notes in Computer Science, pp. 681-699. doi:10.1007/978-3-030-58595-2_41; arXiv:2003.08505.
- Daiki Naruse, Tomoyuki Takahata, Yusuke Mukuta and Tatsuya Harada (2022). Pop Music Generation with Controllable Phrase Lengths. Proceedings of the 23rd International Society for Music Information Retrieval Conference (ISMIR 2022), Bengaluru, pp.125-131. doi:10.5281/zenodo.7316611.
- Tomoki Okuda and Kazuhiro Jo (2023). Investigation of Live Coding Using a Combination of ChatGPT and Fine-Tuned GPT-3. Proceedings of the 4th Conference on AI Music Creativity (AIMC 2023). doi:10.5281/zenodo.8329764 (Zenodo concept DOI; the version read is doi:10.5281/zenodo.8329765).
- Theo X. Olausson, Jeevana Priya Inala, Chenglong Wang, Jianfeng Gao and Armando Solar-Lezama (2024). Is Self-Repair a Silver Bullet for Code Generation? ICLR 2024. arXiv:2306.09896.
- Sageev Oore, Ian Simon, Sander Dieleman, Douglas Eck and Karen Simonyan (2020). This time with feeling: learning expressive musical performance. Neural Computing and Applications 32:955-967 (online 2018). doi:10.1007/s00521-018-3758-9; arXiv:1808.03715.
- Shuyin Ouyang, Jie M. Zhang, Mark Harman and Meng Wang (2025). An Empirical Study of the Non-Determinism of ChatGPT in Code Generation. ACM Transactions on Software Engineering and Methodology 34(2):1-28. doi:10.1145/3697010; arXiv:2308.02828.
- François Pachet and Pierre Roy (2001). Musical Harmonization with Constraints: A Survey. Constraints 6(1):7-19. doi:10.1023/A:1009897225381.
- Liangming Pan, Alon Albalak, Xinyi Wang and William Yang Wang (2023). Logic-LM: Empowering Large Language Models with Symbolic Solvers for Faithful Logical Reasoning. Findings of EMNLP 2023. doi:10.48550/arxiv.2305.12295; arXiv:2305.12295.
- Thanumalayan Sankaranarayana Pillai, Vijay Chidambaram, Ramnatthan Alagappan, Samer Al-Kiswany, Andrea C.
  Arpaci-Dusseau and Remzi H. Arpaci-Dusseau (2014). All File Systems Are Not Created Equal: On the Complexity of
  Crafting Crash-Consistent Applications. 11th USENIX Symposium on Operating Systems Design and Implementation (OSDI
  2014). https://research.cs.wisc.edu/adsl/Publications/alice-osdi14.pdf.
- Joao Felipe Pimentel, Leonardo Murta, Vanessa Braganholo and Juliana Freire (2021). Understanding and improving the quality and reproducibility of Jupyter notebooks. Empirical Software Engineering 26(4), article 65. doi:10.1007/s10664-021-09961-9.
- Joelle Pineau, Philippe Vincent-Lamarre, Koustuv Sinha, Vincent Lariviere, Alina Beygelzimer, Florence d'Alche-Buc, et al. (2021). Improving Reproducibility in Machine Learning Research (A Report from the NeurIPS 2019 Reproducibility Program). Journal of Machine Learning Research 22(164):1-20. arXiv:2003.12206.
- Poćwiardowski, Modrzejewski and Tatara (2025). M6(GPT)3: Generating Multitrack Modifiable Multi-Minute MIDI Music from Text using Genetic Algorithms, Probabilistic Methods and GPT Models in any Progression and Time Signature. IEEE ICME Workshops (ICMEW) 2025, pp. 1-6. doi:10.1109/ICMEW68306.2025.11152218; arXiv:2409.12638v3 (the edition read; the IEEE version is not in the archive).
- Gabriel Poesia, Oleksandr Polozov, Vu Le, Ashish Tiwari, Gustavo Soares, Christopher Meek, et al. (2022). Synchromesh: Reliable code generation from pre-trained language models. ICLR 2022. arXiv:2201.11227.
- Chen Qian, Wei Liu, Hongzhang Liu, Nuo Chen, Yufan Dang, Jiahao Li, et al. (2024). ChatDev: Communicative Agents for Software Development. Proceedings of the 62nd Annual Meeting of the ACL (Volume 1: Long Papers), pp. 15174-15186. doi:10.18653/v1/2024.acl-long.810; arXiv:2307.07924.
- Rupali Rajesh, Sethuraman T, Savya Khosla, Srinidhi Sunkara, Aditya Shanmugham, Rohan Maheshwari, et al. (2026). Derivation Depth Exposes Reasoning Failures in Tool-Augmented Music Analysis. arXiv preprint. arXiv:2610.29060. **Preprint.**
- Inioluwa Deborah Raji, Andrew Smart, Rebecca N. White, Margaret Mitchell, Timnit Gebru, Ben Hutchinson, et al. (2020). Closing the AI accountability gap: defining an end-to-end framework for internal algorithmic auditing. Proceedings of the 2020 Conference on Fairness, Accountability, and Transparency (FAT*), pp. 33-44. doi:10.1145/3351095.3372873; arXiv:2001.00973.
- Lucas Rover, Hugo Siqueira, Anibal Azevedo, Eduardo Bacalhau and Yara Tadano (2026). Same Prompt, Different Answer: Exposing the Reproducibility Illusion in Large Language Model APIs. Research Square preprint, not peer reviewed (abstract read). doi:10.21203/rs.3.rs-9096283/v1. **Preprint.**
- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Controllable Music Generation using Learned and Expert Features. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.
- Seyed Mahmoud Sajjadi Mohammadabadi (2026). PACE: More Agents, More Samples, or More Thinking? Untangling Coordination, Ensembling, and Test-Time Compute in Multi-Agent LLMs. arXiv preprint. arXiv:2611.17610. **Preprint.**
- Sheeba Samuel and Daniel Mietchen (2024). Computational reproducibility of Jupyter notebooks from biomedical publications. GigaScience 13, giad113. doi:10.1093/gigascience/giad113; arXiv:2308.07333.
- Timo Schick, Jane Dwivedi-Yu, Roberto Dessì, Roberta Raileanu, Maria Lomeli, Luke Zettlemoyer, et al. (2023). Toolformer: Language Models Can Teach Themselves to Use Tools. NeurIPS 2023. arXiv:2302.04761.
- Torsten Scholak, Nathan Schucher and Dzmitry Bahdanau (2021). PICARD: Parsing Incrementally for Constrained Auto-Regressive Decoding from Language Models. Proceedings of the 2021 Conference on Empirical Methods in Natural Language Processing (EMNLP). doi:10.18653/v1/2021.emnlp-main.779; arXiv:2109.05093.
- Yi-Jen Shih, Shih-Lun Wu, Frank Zalkow, Meinard Müller and Yi-Hsuan Yang (2023). Theme Transformer: Symbolic Music Generation With Theme-Conditioned Transformer. IEEE Transactions on Multimedia. doi:10.1109/tmm.2022.3161851; arXiv:2111.04093.
- Nolan Smyth, Yorguin-José Mantilla-Ramos, Pascal Jr Tikeng Notsawo, Saskia Helbling, Alberto Tosato, Mohamed Amine Merzouk, et al. (2026). Quantifying Overclaiming Propensity in Frontier LLM Agents. arXiv preprint. doi:10.48550/arxiv.2609.20812; arXiv:2609.20812. **Preprint.**
- Robin Staab, Mark Vero, Mislav Balunovic and Martin Vechev (2024). Beyond Memorization: Violating Privacy via Inference with Large Language Models. ICLR 2024. arXiv:2310.07298.
- Kaya Stechly, Karthik Valmeekam and Subbarao Kambhampati (2025). On the Self-Verification Limitations of Large Language Models on Reasoning and Planning Tasks. In Proceedings of the International Conference on Learning Representations (ICLR 2025). arXiv:2402.08115.
- Sarah Sterman, Molly Jane Nicholas and Eric Paulos (2022). Towards Creative Version Control. Proceedings of the ACM on Human-Computer Interaction (CSCW). doi:10.1145/3555756.
- J. A. C. Sterne, I. R. White, J. B. Carlin, M. Spratt, P. Royston, M. G. Kenward, et al. (2009). Multiple imputation for missing data in epidemiological and clinical research: potential and pitfalls. BMJ 338:b2393. doi:10.1136/bmj.b2393.
- Zhi Rui Tam, Cheng-Kuang Wu, Yi-Lin Tsai, Chieh-Yen Lin, Hung-yi Lee and Yun-Nung Chen (2024). Let Me Speak Freely? A Study On The Impact Of Format Restrictions On Large Language Model Performance. Proceedings of EMNLP 2024: Industry Track, pp. 1218-1236. doi:10.18653/v1/2024.emnlp-industry.91; arXiv:2408.02442.
- Ana Trisovic, Matthew K. Lau, Thomas Pasquier and Merce Crosas (2022). A large-scale study on research code quality and execution. Scientific Data 9:60. doi:10.1038/s41597-022-01143-6.
- Valerio Velardo, Mauro Vallati and Steven Jan (2016). Symbolic Melodic Similarity: State of the Art and Future Challenges. Computer Music Journal 40(2):70-83. doi:10.1162/comj_a_00359.
- Isaac Wallis, Todd Ingalls, Ellen Campana and Janel Goodman (2011). A Rule-based Generative Music System Controlled by Desired Valence and Arousal. Proceedings of the 8th Sound and Music Computing Conference (SMC 2011), Padova, Italy. doi:10.5281/zenodo.849860.
- Ziyu Wang, Lejun Min and Gus Xia (2024). Whole-Song Hierarchical Generation of Symbolic Music Using Cascaded Diffusion Models. ICLR 2024. arXiv:2405.09901.
- Tongshuang Wu, Michael Terry and Carrie Jun Cai (2022). AI Chains: Transparent and Controllable Human-AI Interaction by Chaining Large Language Model Prompts. CHI 2022. doi:10.1145/3491102.3517582; arXiv:2110.01691.
- Xing, Plaat and van Stein (2025). CoComposer: LLM Multi-agent Collaborative Music Composition. arXiv preprint. arXiv:2509.00132v1. **Preprint.**
- Xu (2026). Libretto: Giving LLM Agents a Sense of Musical Structure. arXiv preprint. arXiv:2606.22708v1. **Preprint.**
- Li-Chia Yang and Alexander Lerch (2020). On the evaluation of generative models in music. Neural Computing and Applications 32(9):4773-4784 (online 2018). doi:10.1007/s00521-018-3849-7.
- Wenhao Yang, Runzhi He, Minghui Zhou, Pengfei Gao, Dayi Lin, Qingwei Lin, et al. (2026). Characterizing and Detecting Unfaithful Work Reports by Coding Agents. arXiv preprint. doi:10.48550/arxiv.2611.25760; arXiv:2611.25760. **Preprint.**
- Chih-Hsuan Yang, Xinyang Li, Rajeev Thakur and Feng Yan (2026). Beyond Division of Labor: How Roles Shape Feedback and Recovery in Multi-Agent Systems. arXiv preprint. arXiv:2611.03931. **Preprint.**
- Shunyu Yao, Jeffrey Zhao, Dian Yu, Nan Du, Izhak Shafran, Karthik Narasimhan, et al. (2023). ReAct: Synergizing Reasoning and Acting in Language Models. ICLR 2023. arXiv:2210.03629.
- Yin-Cheng Yeh, Wen-Yi Hsiao, Satoru Fukayama, Tetsuro Kitahara, Benjamin Genchel, Hao-Min Liu, et al. (2021). Automatic melody harmonization with triad chords: A comparative study. Journal of New Music Research 50(1):37-51. doi:10.1080/09298215.2021.1873392; arXiv:2001.02360.
- Zongyu Yin, Federico Reuben, Susan Stepney and Tom Collins (2022). Measuring When a Music Generation Algorithm Copies Too Much: The Originality Report, Cardinality Score, and Symbolic Fingerprinting by Geometric Hashing. SN Computer Science 3:340. doi:10.1007/s42979-022-01220-y.
- Yu et al. (2023). MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models. Proceedings of EMNLP 2023: System Demonstrations. doi:10.18653/v1/2023.emnlp-demo.21. arXiv:2310.11954v2.
- Ruibin Yuan, Hanfeng Lin, Yi Wang, Zeyue Tian, Shangda Wu, Tianhao Shen, et al. (2024). ChatMusician: Understanding and Generating Music Intrinsically with LLMs. Findings of the Association for Computational Linguistics: ACL 2024, pages 6252-6271 (Bangkok, Thailand). doi:10.18653/v1/2024.findings-acl.373; arXiv:2402.16153.
- Shaokun Zhang, Ming Yin, Jieyu Zhang, Jiale Liu, Zhiguang Han, Jingyang Zhang, et al. (2025). Which Agent Causes Task Failures and When? On Automated Failure Attribution of LLM Multi-Agent Systems. Proceedings of the 42nd ICML. arXiv:2505.00212.
- Yi Zou, Pei Zou, Yi Zhao, Kaixiang Zhang, Ran Zhang and Xiaorui Wang (2022). MELONS: Generating Melody With Long-Term Structure Using Transformers And Structure Graph. ICASSP 2022 - 2022 IEEE International Conference on Acoustics, Speech and Signal Processing, pp.191-195. doi:10.1109/ICASSP43922.2022.9747802; arXiv:2110.05020.

---

# Appendices

Appendices C-I keep the detailed text of the first revision, moved out of the main text unchanged except for section and table numbers, removed HTML comments (Appendix J), marked X8 notes and dated corrections. They cover X1-X7 unless they say otherwise; X8 is reported in Section 5.8 and Appendix G.8.

## Appendix A. Changes after the pinned build

Every experiment ran on the pinned build `f30c9b8d`, which Section 3 describes. The rows below record behaviour and
documentation that changed on the main branch afterwards (the first ten rows 2026-12-03, the next eight 2026-12-04 and the last four 2026-12-05, UTC), from the
claims-versus-code audit (Section 5.12; item numbers refer to its list in Appendix G.10). None of them changes an X1-X8
number. The 22 rows cover 21 audit item numbers and seven changes without one; 21 rows are fixes, and after the
later rows only items 8 and 13 remain partly open. Item 1 is listed for completeness, because the album layer was merged
after the pin rather than fixed.

**Table A1.** Changes after the pinned build.

| Audit item | Pinned behaviour (described in the paper) | Change on main | Effect on our results |
|---|---|---|---|
| 9, 21: tool-result redaction | Tool results were not redacted; withheld track names reached the provider through `song.summary` and `song.notes` (Section 3.4) | 6a3fe843: `sanitizeRequest` redacts and caps tool results and replaces withheld track names with "<role> <n>" aliases in system text, turns, tool results and earlier tool inputs; the real names are restored in the reply. The loopback-bind check is still absent | None: no experiment used a provider |
| 18 (and 4): per-call records | The product audit held no latency; only the developer wire log recorded wall time and the provider's stop reason (Section 3.4) | 791e516d: audit format 2 records `latency_ms` and `stop_reason_raw`; the default and opt-in transcript fields are listed in code and in `docs/guides/privacy-security.md`, checked by `docs.audit_fields` | None: no result uses latency |
| 7, 20: section locks | Section locks guarded only section metadata at commit; a whole-score edit to a locked section's notes passed (Section 3.6) | 027ec269: a commit that changes notes, controller events or chords inside a locked section's bars on any track is refused (`ws.service.locked`, exit 7) | None: X4 did not test section locks |
| 23 (in part): written grammar | The MG-149 grammar contract named 32 of 53 lexer keywords (Section 3.2) | a68a277c: `docs/mgl/grammar.md` documents all 53 keywords, checked by `docs.mgl_grammar_complete`; the generated model reference still omits four | None: documentation only |
| 6: ranking order | Score-first order inside a front, crowding only for ties (Section 3.7) | 6bb94756 (merged 872a6615): the order and the product caps are documented and exposed as `kRankingOrder`; no behaviour change | None |
| 12: revision loop | Seeded regeneration against the piece's own median; the multi-round loop runs only in tests (Appendix G.9) | 184cb886 (merged 872a6615): documentation states this; no behaviour change; a product entry point is pending | None |
| 5: genre tempo ranges | Soft in generation; the genre specialist checked tempo with a 0.01 BPM tolerance; the AI layer warned beyond ±10% (Section 3.3) | 4f7b94c6 (merged 872a6615): soft everywhere through a shared penalty; the tempo clamp stays an approval-gated proposal | None |
| 11 (in part), 22: key estimate | `estimateKey` weighted the chord map's final root by 1.25, and section estimates used the song's final chord (Appendix I.1.1) | b95cdac8: a notes-only option (`KeyEvidence::NotesOnly`), used for section estimates and shown by `promptAdherence`, which still scores the declared key; the default keeps the weight; accuracy unmeasured | None: X2 scored the declared key |
| (P1a) plan-prompt tempo | The plan prompt added a default `Tempo: 120 BPM` line when no structured tempo was given (Section 5.11) | 08892d1e: when the structured fields are unset, the brief now reads a tempo or metre stated in the prose, so the plan prompt no longer defaults to 120 BPM in that case | None on X1-X7; the P1a Claude arm ran after this fix, the Qwen arm before it |
| 1 (not a fix): album layer | No album, setlist or collection layer (Section 3.9) | MG-629/630, passed at the batch gate on main ef73eb90: `midigenesis_ws album`; palette and harmonic signature stored but never checked; one fixed arc template | None: RQ18 not run; the layer is not evaluated |
| 2, 3, 19: resend, model pinning, capabilities | A durable retry policy, called only by tests, would retry HTTP 500, 502, 503 and 408 up to twice; Claude connect picked the newest Opus, with no requested-versus-served check; capability checks used declared capabilities (Section 3.4, Appendix E.4) | dde52f17: an uncertain outcome (500, 502, 503, 408, timeouts) is sent once and then held for the person; only rate limits and an unresolved host name before sending (proven unsent) are resent automatically; an optional pinned Claude model is used as is, and connect fails with `connect.pinned_unavailable` instead of falling back; the audit writes `requested_model` when the served id differs; capabilities are labelled declared, not probed | None: no experiment used a provider; X8 replayed recorded answers |
| 8 (in part), 10 (in part): lineage and export | The engine version was stored per workspace, not per revision; MusicXML export dropped later tempo and key changes without notice (Section 3.8) | 99d77469: workspace schema 9 stores `engine_version` per revision; MusicXML exports tempo and key changes and reports what it cannot write in `quality_report.json` and as CLI `musicxml_not_exported:` lines. Still open: the screen's stored provenance (item 8), MODULATE key changes and a MIDI overlap report (item 10) | None: no experiment used MusicXML or revision lineage |
| 14: TENSION and CADENCE | Section TENSION was stored and measured but realised by no engine; CADENCE produced only a no-effect warning (Appendix G.10) | 5189a7a7: the MGL engines realise section TENSION (melody notes move toward tension or stable chord tones) and harmony CADENCE (the goal chord is voiced with the target on top and the root at the bottom); goldens re-pinned; c9b11ec8: the song-engine path (plan JSON `tension` field, full-song composition) realises section TENSION through the same shared step | None: no result uses TENSION or CADENCE as a realised control |
| 11 (rest), 12 (route): adherence reach, plan tempo, revision loop | Adherence scorers ran only from test tools; an accepted plan's TEMPO and METER replaced the brief's without comparison; the critique/revision loop ran only through `real_validation` (Appendices G.9, G.10) | c6c4fc05: `midigenesis adherence` and MCP `evaluate.adherence`; a differing plan tempo or metre is announced and the brief's value kept unless the person chooses the plan's; `midigenesis_ws compose` runs the offline full song with critique/revision rounds on draft branches; the reviser is still seeded regeneration | None for the pinned results; X8 scored the tempo each plan declared, which this build would replace with the brief's |
| 10 (rest): MODULATE and MIDI overlaps | MGL MODULATE changed no song key; MIDI export version 2 rewrote same-pitch overlaps without a report (Sections 3.8, 5.5) | 2894e557: MODULATE writes song key changes; MIDI export reports every same-pitch overlap it rewrites | None for the counts: X5 and X8 counted the overlaps through the decompiler's warnings, which this report would duplicate, not change |
| (X8) rule-parser key and tempo reading | The rule parser read the stated key in 18 of 30 prompts and fell back to the genre default without notice; tempo reading covered few written phrasings (Section 5.8, Appendix G.8) | 1fe09d72: the parser reads the stated key in all 30 tuning prompts, reads written tempi (units, tempo words, ranges as the midpoint) and announces a default key or tempo; the MG-286 benchmark keeps the earlier grammar so its committed report stays reproducible | The P-text and P-hint key rows and the 18-of-30 count describe the pinned parser; the LLM rows are unaffected |
| 13, 15, 23 (rest): metric reach, density, model reference | `analyze` reported 39 of 110 metrics; fractional `density` was truncated without warning; drum `energy` had an undocumented no-effect zone from 0 to 0.5; the model reference omitted BPM, TENSION, LOCK and CLEAR (Sections 3.2, 3.7, 5.3, 5.6) | c68c9b4d: `analyze --all` reports all 118 catalogue metrics; fractional `density` still truncates but warns (`mgl.sem.param_truncated`); the drum energy mapping is documented as it behaves; the model reference covers TEMPO BPM, TENSION, LOCK BARS and CLEAR | None for the pinned results: X3 still samples three integer levels and X6 gap fill stays not measured on the pinned build; a rerun could measure gap fill |
| (X5, X8) decompile of same-pitch overlaps | The decompiler dropped same-pitch overlapping notes with a warning (`mgl.decompile.overlap`); the X5 roundtrip lost 2,521 events and the X8 roundtrip 8, all such overlaps (Sections 5.5, 5.8) | f75e3cb3 (MG-665): overlapping notes move to overflow lanes (`<track>_overlap`) and `mgl.decompile.overlap` becomes a note naming the lanes; engineering's rerun of the X8 plans lost 0 and added 0 notes | The X5 and X8 loss counts describe the pinned decompiler; X5 was not rerun on this build. `exp/x8_analyze.py` now counts the code as moved, not dropped, when the lane wording is present |
| (C12-R3) resend by the HTTP library | The application does not resend an uncertain request; whether the HTTP library below it resends on HTTP/1.1 was untested (Section 3.4) | 185e8261 (merged 72c88a48): provider POSTs use a one-shot upload body the library cannot rewind, so a transport loss after the body was sent is reported as `net.uncertain_delivery`, with no resend and no provider switch; a 401-challenge control shows the library does resend without it. On Qt 6.11.1 over Windows loopback, the drop-after-body case delivered one POST even before the fix | None: no experiment called a provider |
| (reproducibility) fixture line endings | The fixture hashes are of LF files and failed on a default Windows checkout that converts them to CRLF (0 of 20); three manifest entries were hashed as CRLF working-copy bytes (reproducibility statement) | abe6b4e4: `.gitattributes` keeps the MGL fixtures, the experiment scripts, `briefs.json` and `preregistration.json` LF on every checkout; on a fresh CRLF-converting clone the manifest fixtures match 20 of 20 and the scripts 10 of 12; the other two scripts and `briefs.json` had been hashed as CRLF bytes and were re-recorded as their stored LF bytes (contents unchanged) | None: the hashed contents are unchanged |
| (reproducibility) X1 census in CI | X1 kept booleans, not output hashes, for the fixture compiles; running the census in CI was future work (reproducibility statement) | abe6b4e4: CTest `regression.x1_census` and a negative test pin 132 output hashes (20 fixtures by seeds 1-3 compiled, 24 briefs by seeds 1-3 generated) for the current main build, not the pinned one; the seed-1 compile outputs equal the recorded renders | None for the pinned X1 counts; the table pins a later build |
| (limitation 10) library transcendental functions | The Gaussian sampler and four chaotic engines called the C math library (`log`, `sin`, `cos`), whose results can differ between runtime versions, so X1 identity held for one runtime library (Section 5.1, limitation 10) | b9fd5893: a portable implementation (fdlibm/musl algorithms, no fused multiply-add, error at most 2.3e-16) replaces `sin`, `cos`, `log` and the Box-Muller step in the Gaussian sampler and the four chaotic engines, checked against 600 reference values and bit-exact goldens (`core.portable_math`); `ds_ikeda_dynamics` output changed and was re-pinned as version 2. Other generator files that call the C library were not part of this change | None for the pinned results; the X1 scope statement describes the pinned build |

## Appendix B. Exploratory provider-run counts

**Table B1.** Counts behind the failure modes of Section 5.11. Each cell is one configuration, mostly one run; cells
differ in model, settings, prompt version and build, so no row may be compared with another.

| Run | Model and settings | Outcome counts | Tool calls | Cost |
|---|---|---|---|---|
| P1a, 4 briefs | Qwen 3.8-27b, local, before engineering proposal EP-25 | 2 of 4 plans refused after one repair turn; 0 of 2 accepted songs at the briefed tempo (both 120 BPM); both at target length for the tempo used | 0 role tool calls; reasoning 95% of output tokens | 0 USD |
| P1a, 2 briefs | Claude Opus 5.5, effort medium, after EP-25 | 2 of 2 plans accepted on the first attempt, at the briefed tempo and length | 31 and 36 role tool calls | 1.21 USD together |
| MG-286 real arms (one sample per cell, matched subset of tuning prompts) | Claude, direct MGL | 54 accepted, 2 failed | - | part of the total below |
| | Claude, 2 MGL tools | 55 accepted, 0 failed | 86 | |
| | Qwen, direct MGL | 46 accepted, 13 failed | - | 0 USD |
| | Qwen, 2 MGL tools | 28 accepted, 31 failed (`cells.jsonl`; the first revision said 30) | not recorded here | 0 USD |
| MG-375 (140 full-song windows) | Claude, effort low, tool-use variant | 132 merged, 2 quarantined, 6 failed | 0 | |
| | Qwen, plan-only / tool-use | 104 / 70 of 140 merged; failures mostly output cut off by reasoning | 391 (tool-use) | 0 USD |
| | Claude, effort medium, 10 curated tools, plan-only / tool-use | 140 / 140 of 140 merged (one run per variant) | 520 (tool-use) | 9.46 / 21.72 USD |
| MG-607 (connect plus one AI song) | Claude | 22 role calls, 1 proposal applied; 20 bars for a 60-second brief | 35 | |
| | Qwen | 10 requests, 2 proposals applied; 30 bars; 7,524 of 8,208 output tokens reasoning | 0 | 0 USD |

Total Claude spend over the earlier engineering runs was about 62.24 USD.

## Appendix C. Design rationale by component

This appendix holds the literature behind each design choice of Section 3. The reasons motivate the design; they
are not evidence that it works. Each paragraph follows the revised reason wording of the matching argument node.

**C.1 Plan language.** Explicit intermediate attributes give a generator checkable targets. The comparisons with
direct LLM note writing are three preprints whose mechanisms are not isolated: MuseCoco on 21 unmatched prompts with a trained second-stage realiser (Lu
et al. 2023), the twelve-tone harness, which bundles the plan with verify-repair and many more calls (C. Dai et al. 2026) and Text2Score (Section 2.1). See also von Rütte et al. (2023)
for fine-grained attribute control, close for instruments and time signature but partial for chords, from descriptions extracted from existing pieces and without an LLM comparison. Music-trained generators are the stronger comparator class; they lie outside our comparison by design, and nothing
here shows that plans beat them. For general-purpose LLMs without music training, a
plan's expected advantage lies mainly where direct writing fails structurally: validity, and bar-duration and
bar-count bookkeeping (Section 2.1). A plan-free LLM reads an explicitly requested key and time signature as well.
Checking or verifier training can raise adherence without a plan. The plan's fidelity to the brief is lossy and
unmeasured, and the compiler's advantage over direct writing is untested, as is the compiler's own correctness beyond repository tests. Direct LLM symbolic
output contains malformed content (unparseable, unresolved or out of range, though not semantic errors) that a grammar or parse check detects, and typed output exposes such errors to a
validator (Yuan et al. 2024; Poesia et al. 2022; Scholak et al. 2021). But see Tam et al. (2024), where strict output
formats lowered LLM accuracy on reasoning tasks.

Hierarchy (sections, named motifs, timelines) is meant to expose form and recurrence. In trained symbolic generators, hierarchical or cascaded generation conditioned on a whole-song structure layer (a form or a bar-relation graph) is associated with better whole-song structure than flat generation (Wang et al. 2024; Zou et al. 2022, against an unconditioned baseline and with repeated bars copied by construction); form labels alone, given to a flat generator, did not produce it (Wang et al. 2024). The studies are few and unreplicated, rate few samples per model (three selected samples in Wang et al. 2024), use unvalidated structure measures, and none tests
LLM-written form plans. The support is not uniform: in Zou et al. (2022), a generator conditioned on its own generated structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure (2.31 against 2.41; no test reported) and slightly above it with a real-song graph (2.54), so an explicit structure layer is not shown to be sufficient by itself. Explicitly given themes make their recurrence countable, by construction in a constraint-based system (Herremans and Chew 2019) and only as a learned tendency, without control over when the theme recurs, in one theme-conditioned architecture, a plainer theme-conditioned model having done worse than an unconditioned baseline (Shih et
al. 2023); recurrence is not development. In real pop songs (major mode only), phrase and section ends carry cadential harmony, and long notes mark mainly section ends (S. Dai et al. 2020), and the melodic tonic is more frequent at phrase ends than elsewhere (S. Dai et al. 2022). A generator given explicit phrase
positions marks boundaries more often than its ablations, though still less clearly than real songs (Naruse et al.
2022); all three pop results come from one corpus, POP909. The same generator did not make phrases with a repeated label alike, so naming a section does not by itself
produce recurrence. Section plans therefore state schematic targets (section sequence, recurrence, boundaries, length) and
arrangement targets (tracks, density, static energy per section) that can be checked outside the generator; formal
functions, dramaturgy and arrangement automation lie outside them; whether
LLM-authored plans improve brief adherence or the music is untested.

**C.2 Engines.** "Training-free" here describes the engines only; the planner is a pretrained LLM whose training data
we do not know. In small studies, some explicit parameters of training-free procedural generators, such as affect
settings or target tension profiles, shifted output or ratings in the intended direction (Herremans and Chew 2019, one tension example fitted to a template's own profile; Wallis et al. 2011; Agres
et al. 2023, correlations over pooled trials and regressions on five level means); none tests a freely chosen setting. Parameters interact, and such checks certify compliance, not quality. The one direct measurement we found splits
the same way: in a training-free counterpoint generator, the rules written as hard constraints held by construction,
while no reported result of a 2,304-run experiment satisfied all 38 rules written as soft objectives (Herremans
and Sörensen 2013). Measured gains in text-to-music
adherence mostly come from trained models. A checked or verifier-trained LLM is an alternative to a procedural
realiser, and the two have never been compared.

**C.3 Provider layer.** One reason per mechanism. Work on the offline path issues no provider request, so it sends no data to a remote operator (Kleppmann et
al. 2019, a design argument about where data is stored; no counted source captures traffic); a local model server may still keep its own plaintext
prompt log (Ibrahim et al. 2026). Free text sent to an LLM can carry inferable personal information (Staab et al. 2024). Default-deny destinations narrow exfiltration channels that LLM-integrated applications could otherwise expose (Greshake et al. 2023, who present such channels as possible and demonstrate disclosure in single sessions), provided the allowed hosts do not relay or redirect. Agent designs that retry or sample repeatedly can raise LLM call costs without a natural bound, agent costs can differ by almost two orders of magnitude at similar accuracy and are rarely reported, and evaluations should control cost (Kapoor et al. 2025); so the caller caps spend before dispatch. After an uncertain failure the caller cannot know whether a remote call executed (Birrell and Nelson 1984, for RPC, whose remedy is callee-side duplicate suppression; no counted source studies LLM API calls), so refusing automatic resend avoids silent duplicate execution.
These boundaries can reduce unnecessary disclosure (fewer requests, fewer content categories in prompt and turn text,
fewer destinations); at the pin, tool-using role tasks also sent note content and track names through `song.notes`,
which 11 of 20 role tool sets include. Minimization does not bound what can be inferred from what is sent, and after
consent the accepted provider receives what is sent under its own retention and training terms, which consent does
not cover. Consent records the person's agreement to send; it does not record that the person holds the rights to the
material sent. Caps, per-role shares and at-most-once dispatch bound the request count and each call's declared output by
construction; the money bound is an estimate, and overruns are recorded after the call. They expose detectable incompleteness through stop reasons. They cost completion, throughput and interactive latency (unmeasured: the pinned audit records
no latency) and miss
runs that end normally but incomplete, which agents often produce and report as complete (Smyth et al. 2026; W. Yang et
al. 2026), and no gain in overall predictability was measured. The
common task contract, capability checks and per-call records can make comparisons of stated configurations (model
version, precision, runtime, hardware, provider) more interpretable. They do not make comparisons of local against
hosted execution interpretable, and this is untested.

**C.4 Workspace.** The workspace applies standard transaction, recovery and groupware mechanisms to a music score.
Commit-time validation against the state a proposal was based on detects proposals invalidated by intervening
commits, but only at the granularity of what is checked, and it misses write skew (Kung and Robinson 1981; Berenson
et al. 1995). Atomic commit avoids partial changes only when it is correctly implemented on the actual storage stack.
But see Pillai et al. (2014), who found 60 crash vulnerabilities in the update protocols of 11 widely used
applications, including SQLite and Git. Locks on hierarchical units, such as a track over its notes, keep other actors from modifying the locked unit, and lock granularity trades concurrency against locking overhead (Gray et al. 1976); by analogy, a coarser lock also refuses more permitted edits. A refused proposal is never applied to the committed store, so rejection leaves accepted state
unchanged. This follows from the previous mechanisms and is not independent evidence of benefit; it holds only at the
checked granularity and costs refused valid proposals, which we did not measure. Logged
transactions with crash recovery are designed to return storage to the last transaction-consistent state, provided
the device, file system, fsync handling and transaction scope behave as assumed (Haerder and Reuter 1983).
Never-overwriting revision history keeps earlier committed states addressable (Maddox et al. 2016). The history records
workspace changes, not their causes, and restoring a stored state is not regenerating it. These are design properties
checked by repository tests. Archive transfer is between MidiGenesis installations and was tested on one machine;
history, branches, locks and provenance do not survive export to a DAW.

## Appendix D. Related work in full

This appendix keeps the full closest-work comparison that Section 2 condenses.

We compared MidiGenesis with sixteen systems. Seven were the closest works we started from. Four (IteraSong,
Text2Score, WeaveMuse, DAWZY) were added during the first comparison because they are close on the editing, planning,
local-model or tool-use side. Five were added after an adversarial review of our first draft: M6(GPT)3 and MusicAgent,
which the review flagged, and StruSpec, Decomposer and Okuda and Jo, found by an arXiv and OpenAlex search
(2026-12-03) for work in which an LLM writes code in a music or live-coding language. We read fifteen of the sixteen in
full text (main body; some appendices were not read). SeraEdit (Gao 2026) we read from the author's deposit on Zenodo
(doi:10.5281/zenodo.23117392): the R1 manuscript and the source code. That manuscript is a preparation-stage snapshot,
**not the published version of record**, which we could not reach; its abstract matches the published abstract word for
word, but section wording and numbers may differ from the journal text. Statements about SeraEdit below cite the R1
manuscript or its code. No matched comparison with any of these systems was run.

### D.1 What the language model writes

**Notes directly.** ComposerX (Deng et al. 2024) has role agents write ABC notation. ABC is parsed but not compiled
from a plan. CoComposer (Xing, Plaat and van Stein 2025) also writes ABC directly. ChatMusician (Yuan et al. 2024) is a
fine-tuned LLaMA2-7B that writes ABC. Libretto (Xu 2026) defines an LLM-native note grammar (bar blocks, chord labels,
pitch at onset slot with duration). The grammar renders to MIDI by direct encoding, so the notes still come from the
model. In all of these, converting the LLM's text to MIDI is deterministic; what differs from MidiGenesis is that no
generative engine adds notes the LLM did not write.

How well general-purpose LLMs meet explicit constraints when they write notes directly has now been measured; all
three works below are preprints. On MusicConstraintBench, Llama-3.1-70B writing ABC satisfied every constraint on 0.630 of
single-constraint items but on 0.044 of four-constraint items (each count pools a different item suite, 354 to 700 items, so this is not a controlled stacking effect), and it wrote a parseable score for 0.970 of mixed items
while satisfying all their constraints on only about 0.38 (Liu and Tang 2026). Across families, zero-shot general LLMs did far worse on the metre family, which checks the requested time signature and every bar's duration (at most 0.248), and on length (at most 0.281) than the two strongest did on a key check that accepts the relative major or minor (0.719 and 0.767); a 4B model trained on the benchmark's deterministic verifiers, with no plan layer, reached 0.580 all-satisfied over all items (Liu and Tang 2026). An 8B instruction model editing a persistent ABC score was
admissible to an operation checker in 29.37% of 1,750 attempts, partly through format failures (Fernandes et al.
2026). On 40 twelve-tone briefs with four paired models, a pipeline that compiles the brief to a structured
specification, plans, assigns pitch content symbolically and verifies raised schedule-relaxed constraint-checked delivery from 13.3% to
48.1% of 480 runs against raw one-shot LLM writing (7.9% to 35.4% on the stricter blueprint check); the components, and about 157x the tokens, are not isolated (C. Dai et al. 2026).

**Code in a music language.** StruSpec (Ding 2026, a preprint) has LLMs write Strudel live-coding programs; a bounded,
deterministic subset is executed by the pinned official runtime and checked against typed contracts, with
counterexample-guided repair. Decomposer (Kim et al. 2026) has frontier LLMs and fine-tuned open Qwen3 models write
Strudel programs that a deterministic headless runtime renders to MIDI; random modifiers are forbidden to keep rendering
deterministic. Okuda and Jo (2023) had a fine-tuned GPT-3 write TidalCycles code that ChatGPT then modified during live
performance. A validated code language between the LLM and the rendered notes is therefore not new (StruSpec admits only a bounded, deterministic Strudel subset and checks it against typed contracts). In these works the
program's expressions denote the notes and their repetitions, so the LLM still writes the patterns that become notes.
StruSpec also shows that admission is not correctness: of 4,000 generations from four models, 81.03% compiled but only
15.98% met every hard constraint, and showing the correct contract before generation lowered first-attempt success
(23.17% without it, 18.67% with it).

**A plan or attributes, executed by another stage.** M6(GPT)3 (Poćwiardowski et al. 2025) is the closest of the sixteen on the
plan side. An LLM writes a JSON song template (sections, tempo, metre, scales, tracks with instruments, chord
progressions, repeats, valence-arousal points), which the user can have the LLM revise. A genetic algorithm, Markov
chains and rules then write melody, bass, motif, chord and drum tracks of a multi-minute, multitrack MIDI song. Its
engines are randomised, and no seed or replay test is reported. This is the same architecture class as an MGL plan
compiled by engines. Its listening test (hand-picked pieces, 23 listeners, no significance test) is the only
comparison we found, among the works read, of an LLM plan plus a training-free realiser against LLM-only output, so whether such realisers
complement an LLM planner is unmeasured. ByteComposer (Liang et al. 2024) has an expert LLM choose musical attributes; the generator is
GPT-4 writing ABC or a trained TunesFormer-Plus sampler. MuseCoco (Lu et al. 2023) maps text to attributes with a
fine-tuned BERT classifier, not a generative LLM, and a trained transformer samples the notes. Text2Score (Bhandari et
al. 2026) has an LLM write a structured bar-wise plan (instruments, range, density, tempo, metre, key, pitch-class
harmony, dynamics). A trained decoder with a plan encoder generates ABC. Text2Score also reports a matched comparison of
its plan-then-execute approach against direct LLM composition (ComposerX re-run with a newer model), in its favour, and
tests open-weight planners. In that comparison ComposerX produced valid output for only half of the prompts, but on
its valid outputs it matched the requested key and time signature every time, the key significantly more often than
the plan route; the mechanism behind the plan route's advantage is not isolated. Any general statement that plans beat direct notes is therefore Text2Score's result, about trained executors and mainly validity, bar bookkeeping and instrument match, and not ours.


**Tool calls.** IteraSong (Lu et al. 2026) is the closest of the sixteen on the tool side. A single LLM agent (hosted Qwen-Max)
calls MCP editing primitives at global, track, section and bar or note level on a persistent multitrack project. A
rule-based pop generator produces drafts and generative edits. WeaveMuse (Karystinaios 2025) has a manager agent route
tool graphs to neural generators. MusicAgent (Yu et al. 2023) has an LLM task planner decompose a request into
subtasks and select music tools, mostly trained neural models. DAWZY (Elkins et al. 2025) generates Lua scripts and MCP
calls for a digital audio workstation, mainly for audio, effects and track operations.

**Edits.** SeraEdit (Gao 2026) has an LLM write JSON patch operations on an existing MusicXML score, which deterministic
operations apply. Its code also has a small composition path (the R1 manuscript only mentions an LLM-refined high-level plan, §2.2): an LLM fills a schema-constrained
JSON plan, and a seeded local realizer writes pitches for existing notes of a selection.

MidiGenesis writes a schema- and range-validated plan language with sections, arrangement, engine choices and optional explicit theme notes,
and seeded engines compile that plan. Relative to M6(GPT)3 the difference is a schema- and range-validated language and seeded,
replayable engines, not the plan-plus-engines idea. Relative to the Strudel and TidalCycles works, the difference is
that the plan level leaves the notes to generative engines. A direct-notes path also exists in the product, but this
paper does not compare the two (Section 6).

### D.2 Roles and multiple agents

ComposerX, CoComposer and WeaveMuse use several role or specialist agents. ByteComposer uses staged modules rather
than peer roles, MusicAgent one LLM in planner and selector steps, and Okuda and Jo two models in a loop. The evidence
on benefit is mixed. In CoComposer's own comparison (its Table 2), a single GPT-4o agent scored above ComposerX on all
four axes of an automatic audio-aesthetics predictor, and close to CoComposer on three of them; on production
complexity CoComposer reports an advantage over the single agent. In Text2Score's comparison, ComposerX's multi-agent
output was valid for only half of the prompts. In the wider literature, role prompts partition a task into
subproblems, and one agent can follow the same partition. That evidence comes from code and symbolic-music agents and
is not budget-matched: roles come bundled with extra calls, review loops or demonstrations (Deng et al. 2024; Qian et al. 2024; Dong et al. 2024). At the same workload, two coding agents that split the work between them succeeded less often than one agent doing all of it, for every model tested (Khatua et al. 2026).

A separate critic exposes errors mainly when it brings information or capability the generator lacks (Olausson et
al. 2024; Stechly et al. 2025, where a sound verifier plus resampling, not critique content, carried the gain). Du et al. (2024) report that multi-agent debate raised accuracy above single-agent
reflection, rising with up to four rounds, at several times the calls. But see Huang et al. (2024): there, multi-agent
debate did worse than self-consistency with an equal number of responses, so reported multi-agent gains may come from
larger inference budgets. For the reason that explicit staged workflows make
failures attributable to a stage or role, support is partial: people traced errors to a step in chained or
part-by-part tools (Wu, Terry and Cai 2022; Louie et al. 2020), but automated attribution found the decisive step in
14.2% of failure logs (Zhang et al. 2025), so we conceded this reason. MidiGenesis has 20 role profiles, but only 9
run in its AI song flow, and we did not test roles against a single agent (Section 6).

### D.3 Edits, transactions and safety

IteraSong commits edits as revisions, validates targets and arguments before mutation, leaves state unchanged on
failure, and supports undo, redo and rollback. It reports 40 of 40 safe rejections and 200 of 200 state-consistency
checks over 20 ten-turn sessions. It does not describe locks or a stale-base check. DAWZY uses atomic scripts with
undo and refreshes state before mutation; it does not describe locks or revision checks either.

SeraEdit covers the stale case, which our first draft left open. Each patch is bound to the score and to a SHA-256
fingerprint of its canonical source, and a mismatch is refused before any change. Each patch also declares a target
scope and a protected scope; protected content is compared event by event after a preview, and any difference rolls
back the whole patch. Commits are atomic, with rollback, undo and redo by revision, and user review before apply. The
R1 manuscript reports a constructed-error study over 9 fault families and 20 scores in which all 180 invalid patches
were rejected (after one detector fix), including 20 of 20 stale-source and 20 of 20 protected-scope patches, and 3
of 20 valid controls were also rejected. It also reports that, with one live model on development tasks, none of the 73 scores the full SeraEdit pipeline produced had a measured non-target change, but the pipeline erroneously refused 34 of 110 executable tasks. These numbers are from the
R1 manuscript and have not been checked against the version of record. SeraEdit therefore measures the trade-off between protection and completion. We
have no false-refusal or completion measure (Section 8). SeraEdit's protected scopes are declared per patch; we found no
persistent lock state in its code. Like X4, its stale check has no stale-but-non-conflicting case. StruSpec's repair
loop has a related guard: a repair is accepted only if every previously satisfied obligation stays satisfied.

### D.4 Objective evaluation

Seven of the sixteen systems report listening tests or expert ratings: ComposerX, ByteComposer, MuseCoco, ChatMusician, Text2Score,
DAWZY and M6(GPT)3 (23 listeners comparing it with ComposerX and another model). Several also report objective
measures. ByteComposer reports error rates. ChatMusician reports parse success and structure proxies. Text2Score labels
its playability and readability metrics as diagnostic proxies. M6(GPT)3 reports MusPy statistics. CoComposer uses an
automatic audio-aesthetics predictor. Decomposer reports onset and instrument F1 and an LLM-judged readability rubric.
StruSpec reports typed constraint checks over 4,000 generations and validates its checker itself (runtime
differential, metamorphic relations and blind review). Libretto uses 29 corpus-percentile structural axes, calibrated
gates, a copy-risk check and a revise loop, and it checks its axes for redundancy and genre signal. Neither Libretto nor
StruSpec reports invariance, known-groups or gaming tests of symbolic metrics meant as quality diagnostics. Such checks are standard
construct-validity practice, so our X6 and MG-287 tests are a methodological difference, not a new method; they test
the system's own metrics, which capture selected constructs only (Yang and Lerch 2020; Lerch et al. 2025).
SeraEdit reports constructed-error
detection, false refusals and a same-reviewer task review. IteraSong reports functional task success and no perceptual
evaluation. Okuda and Jo give a qualitative performance report. WeaveMuse and MusicAgent report no evaluation.

### D.5 Local models and availability

WeaveMuse runs local quantized models. ChatMusician is an open 7B model. ByteComposer uses a LLaMA2-70B variant.
Text2Score tests open-weight planners. Decomposer fine-tunes open Qwen3 models. SeraEdit states that local processing
supports offline use, with optional remote models; no local LLM is described. M6(GPT)3, MusicAgent and Okuda and Jo use hosted models, and StruSpec names four frontier model profiles (DeepSeek V4 Pro, GLM-5.2, GPT-5.6-terra and Claude Sonnet 4.6) without describing a local deployment. Most systems release code, though several repositories have no licence file. MidiGenesis is
offline by default by design and in repository tests (no traffic was captured), can use a local Qwen model through LM Studio on the loopback interface, and is MIT-licensed.

### D.6 Works considered but not compared

NotaGen, MIDI-LLM, Text2midi and MetaScore are trained end-to-end generators and are further from our design. The
music-language search also found works we could read only as abstract or title, or that use no LLM: a live-coding
companion in which an agent writes Strudel layers (abstract only), a closed-access evolutionary live-coding system,
a chat model that replies in ABC or chord symbols for clips (abstract only; notation-level), reinforcement-learning
agents that write TidalCycles mini-notation (no LLM), and a Max/MSP programming demo (title only). They are listed in
our novelty matrix and are not counted among the sixteen. We found no work in which an LLM writes music21, LilyPond,
Csound, ChucK, Faust or SuperCollider code as its composition output; absence from two indexes is not proof of absence.
Rule-based and procedural algorithmic composition is decades old. Composition knowledge has long been formalised
as rules and constraints over musical symbols, increasingly in constraint-satisfaction formalisms, and systems have
imposed cadences, recurrent patterns and form as hard constraints (Fernández and Vico 2013; Herremans et al. 2017).
But see Hadjeres et al. (2017), who report, about an earlier rule-based chorale system (Ebcioğlu's), the effort such
rule bases take and their limited stylistic fidelity; this contrary evidence is second-hand. Typed and declarative
composition languages, grammars and constraint systems that drive generative engines therefore predate LLMs, and MGL
is not new as a language of that kind. What remains different, relative to that work and to the sixteen systems
above, is narrow: a general-purpose LLM is the intended author of a plan in a schema- and range-validated language whose notes come from
seeded engines that the LLM does not control note by note, and the realisation can be replayed. We have not yet
compared MGL with specific pre-LLM composition languages; that comparison needs a verified reading of those works.

### D.7 Summary and full table

Table D1 condenses the comparison. "Level of the LLM output" is *notation* (the LLM writes every note), *pattern code*
(a music-language program whose expressions denote the notes), *plan* (parameters or directives; an engine writes notes
the LLM did not write), *edits* or *tool calls*. "Who writes the notes" separates deterministic transcription or
interpretation of the LLM's text from a generative engine that adds notes. The third column records whether that
generative step is seeded and whether a replay test is reported; for notation and pattern code the conversion is
deterministic by construction ("n/a").

**Table D1.** Closest-work comparison (full; Table 1 in Section 2 is condensed) (from our novelty matrix, where the evidence locations are given).

| System | Level of the LLM output | Who writes the notes | Seeded; replay tested | Roles | Tool use | Edit transactions / locks | Evaluation | Local model |
|---|---|---|---|---|---|---|---|---|
| MidiGenesis | Plan in a schema- and range-validated language (MGL), may carry explicit theme notes; a direct-notes path also exists | Non-neural seeded engines | Seeded; byte-identical replay tested on research-authored MGL (X1) and on 183 recorded LLM-written plans (X8) | 20 profiles, 9 run | Curated propose-only per role; MCP | Revisions, persistent locks, stale refusal (design). Tested: CLI refusal of stale-token, lock-flag and invalid whole-score edits, one principal, no AI actor, no false-refusal measure (X4) | Objective only; no listening | Optional (Qwen via LM Studio) |
| ComposerX | Notation (ABC) | The LLM | n/a | Yes | None | None | Objective + listening | No |
| ByteComposer | Attributes + notation (ABC) | The LLM, or a trained sampler | Sampling; no replay test | Staged modules | Evaluation tools | Memory tree, no transactions | Objective + expert ratings | Open-weight 70B |
| CoComposer | Notation (ABC) | The LLM | n/a | Yes | None | None | Audio-aesthetics predictor | No |
| Libretto | Notation (note grammar) | The LLM (direct encoding) | n/a | Single agent | Revise loop with retrieval | Best candidate, no transactions | 29 axes, gates; no listening | No |
| SeraEdit (R1 manuscript and code) | Edits (JSON patches on MusicXML); plan path in code only | The LLM, applied by deterministic operations | Rule path repeats identically; LLM path not replayed | Not described | Not described | Yes: source-fingerprint (stale) refusal, per-patch protected scopes, rollback; no persistent locks found | Constructed errors; false refusals measured | Offline local processing; no local LLM |
| MuseCoco | Attributes (BERT, not an LLM) | Trained transformer | Sampling; no replay test | No | No | None | Attribute accuracy + user study | Trained models |
| ChatMusician | Notation (ABC, fine-tuned 7B) | The LLM | n/a | No | No | None | Objective + listening | Open 7B |
| IteraSong | Tool calls (MCP edit primitives) | Primitives plus a rule-based generator | Not described | Single agent | Yes, MCP | Revisions, rollback; no locks or stale check | Functional task success | No (hosted) |
| Text2Score | Plan (bar-wise) | Trained decoder | Sampling; no replay test | No | No | None (plan editable) | Objective + experts; matched baseline | Open-weight planners tested |
| WeaveMuse | Tool calls | Trained neural tools | Not reported | Yes | Yes | None | None reported | Yes |
| DAWZY | Scripts and tool calls (Lua, MCP) | Scripts and tools; trained beat model | Not reported | No | Yes, MCP | Atomic scripts, undo; no locks | Task success + MOS | Partly |
| M6(GPT)3 | Plan (JSON song template) | Non-neural engines (genetic algorithm, Markov chains, rules) | Randomised, no seed; no replay test | No | No | None (re-prompt and regenerate) | Listening test + MusPy statistics | No |
| MusicAgent | Tool calls (task planner) | Trained neural tools | Not reported | One LLM, staged | Yes | None | None reported | No |
| StruSpec | Pattern code (Strudel) | Deterministic interpretation | n/a; runtime differential tested | No | No (typed contracts, repair loop) | Preservation set in repair | Contracts over 4,000 generations; no listening | No |
| Decomposer | Pattern code (Strudel) | Deterministic interpretation | n/a | No | No | None | Onset and instrument F1, readability; no listening | Fine-tuned open Qwen3 |
| Okuda and Jo | Pattern code (TidalCycles) | Deterministic interpretation | n/a | Two models in a loop | No | None | Qualitative report | No |

## Appendix E. System details at the pinned build

This appendix keeps the first revision's fuller system text, with code locations; Section 3 summarises it.

### E.1 Provenance of counts, repository gate and architecture

The last full repository gate at a known commit ran on `8e738030`, the parent of the pin, with a clean tree: the
Release suite passed 1,059 of 1,059 tests and the core-only suite passed 468 of 468. The pin is the record commit
that follows that gate. The strategy, genre-preset and MGL-construct counts in this section were taken from the pinned
Release binary (`midigenesis.exe`, sha256 `d5590d71...`; commands `strategies`, `presets` and `mgl coverage`) and equal
the earlier inventory values. The pinned build has no command that lists metrics, mutation operators, crossover
kinds, arrangement templates or MCP tools, and the paper build tree contains no MCP server executable. Those counts
come from the baseline inventory (MCP `metrics.catalog` and `tools/list` over stdio, and `midigenesis_mcp
--print-catalog`), taken on a main-checkout Release binary with uncommitted engineering edits, and are marked as such
below (Section 8).

The core library is free of Qt and of networking by design (an architecture decision record). It holds the plan
language, engines, analysis, evolution and export. A separate service layer holds provider transport. The MCP tool
server runs as its own process. The command line, the desktop studio, the workspace command line and the MCP server
all act on one durable song workspace, which is the single authority for the score.

The AI song flow has these steps:
1. A brief (prose, optionally with structured fields) is turned into plan-prompt text.
2. The selected provider writes an MGL plan.
3. The plan is validated. If validation fails, the model gets one repair turn. If the plan is still invalid, it is
   refused. There is no silent offline fallback.
4. Seeded engines compile the plan to a multitrack project.
5. Role tasks may propose changes, which are staged as proposals.
6. Accepted changes are committed to the workspace as new revisions.

### E.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5, tested-X8)

MGL describes sections, arrangement, harmony and metre timelines, named themes and motifs, engine choices with
parameters, patches and explicit notes. The pinned build lists 126 constructs (`mgl coverage`). Of these, 101 change
the compiled notes, 9 are validated only, and 16 are recorded only. The first figure is generous by at least one:
`section.tension` is counted as compiled because it is stored on the section and measured by a metric
(`tension.curve_correlation`), but no engine reads it, so it changes no notes. Recorded constructs, such as energy
ramp ends, the DEVELOPMENT and VARIATION intents and voicing, are kept in the plan but do not change notes (explicit theme
transforms such as TRANSFORM and THEME B FROM A do, on engine-less theme tracks); cadence goals are only
validated against a harmony's last two chords. In the pinned build the written grammar contract (MG-149) named 32 of
the 53 lexer keywords, so there was no single written grammar of the accepted language. A validator checks
semantics, and the compiler takes a seed. A decompiler turns a project back into MGL. Material the plan cannot carry
is written as explicit notes, and the decompiler reports it; same-pitch overlapping notes are dropped with a counted
warning (Section 5.5). The repository has 78 MGL-named tests.

The layer exists to give the generator explicit, checkable targets and to expose malformed model output to a
validator (Lu et al. 2023; Yuan et al. 2024). The comparisons with direct LLM note writing are three preprints whose
mechanisms are not isolated: MuseCoco on 21 unmatched prompts with a trained second-stage realiser (Lu et al. 2023), a twelve-tone plan-and-verify
harness on 40 briefs that bundles the plan with repair and many more calls (C. Dai et al. 2026) and Text2Score (Section 2.1). We do not test whether
LLM-written MGL is better than LLM-written notes. Appendix C.1 gives the fuller rationale and its counterevidence.

### E.3 Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators. The pinned catalog lists 292 strategies (`strategies`) and 52 genre profiles
(`presets`). The baseline inventory (unpinned binary, see above) also lists 66 mutation operators, 5 crossover kinds
and 108 arrangement templates. Strategies expose typed parameters with declared ranges. An exploratory lab sweep found
that 5 of 7 lead engines largely ignore the chord under each note, and that fractional values for integer parameters
are truncated without warning; the same truncation shaped X3 (Section 5.3). Genre tempo ranges were handled
inconsistently: generation treats them as soft, the genre specialist checks tempo against the preset range with a
0.01 BPM tolerance and proposes a clamp, and the AI layer warns only beyond ±10%. The engines need no model training. Rules
encode known constraints, so written constraints hold by design, whenever the engine returns a result, when encoded as hard constraints, at the cost of
encoding them by hand (Fernández and Vico 2013; Herremans et al. 2017). Appendix C.2 summarises the evidence on parameter control.
Section 5.3 shows how far parameter control holds for two of our parameters.

### E.4 Provider layer (implemented, tested-repo, observed)

A provider-neutral factory serves Claude through its official API and a local Qwen model through LM Studio on the
loopback interface. The logs we cite used one model version each: `claude-opus-5-5` and `qwen/qwen3.8-27b`. The Claude
connect step selects the newest Opus model available to the key, so versions are recorded, not pinned (recorded names
can be aliases, and the pinned snapshots on offer were not used), and no check compares the requested with the served
model. When a non-Claude provider does not report structured-output or tool-use support, the build assumes it and turns
it off only after the server rejects a request (`model_parameters.cpp:242-246`). The run records keep the Claude effort
setting but not the sampling parameters, a checksum of the local weights file or the LM Studio and llama.cpp version.
The layer is designed to enforce the following project requirements:
- an offline default, with no outbound connection until the person accepts;
- recorded consent for cloud use;
- a host allowlist;
- minimized payloads and redacted logs;
- budget reservation with a preflight estimate before each request, and caps on reserved spend (overruns are
  recorded after the call);
- no automatic resend by the application of a request whose outcome is uncertain (resend by the HTTP library on
  HTTP/1.1 is untested);
- no silent switch between remote providers.

These parts are tested in the repository. Request redaction covered the system text, turn text and tool descriptions
but not the content of tool results, so track names, which the prompt withholds by default, reached the provider
through the `song.summary` and `song.notes` tool results; `song.notes` also sent each note's bar, tick, duration,
pitch and velocity, up to 200 notes per call. Nothing checks that the local server binds to loopback. On
the shipped paths, automatic resend after a provider failure is limited to rate-limit refusals and one exception:
with a key file of several accounts, a 401 or 403 rejection resends the same request with the next account's key
(`src/ai/keyfile.cpp:373-392`, wired through `src/qt/provider_factory.cpp:258` and `src/gui/mainwindow.cpp:1342`).
A 401 or 403 is a known refusal, so a call whose outcome is uncertain is still never resent automatically. A durable
retry policy in the workspace library would retry HTTP 500, 502 and 503 (and a 408 or an unresolved host name) at
most twice and hands timeouts, 504 and network errors to the person (`src/workspace/retry_policy.cpp:60-76`, `:94`),
but only tests call it. The product's per-call records held token usage, cache counts, a cost estimate from
user-entered prices and a normalised stop reason, but no latency (`AuditRecord` in `include/midigenesis/ai/audit.h`,
`AttemptRecord` in `include/midigenesis/ai/budget.h`); the app kept only the last exchange's elapsed time, and only
the developer wire log of the real-provider validation tool (`tests/tools/real_validation.cpp`) recorded each call's
wall time and the provider's stop reason. By default the audit stores hashes, identities, counts and outcomes, not
prompt or reply text; redacted text is kept only with opt-in transcripts. This covers MidiGenesis's own records only; with the local Qwen arm, LM Studio may
keep its own plaintext prompt log (sensitive-data logging was on in the default configuration of the one installation
measured, LM Studio 0.4.21 on Linux; Ibrahim et al. 2026). With transcripts, `ReplayProvider`
(`src/ai/audit.cpp`) feeds the recorded answers back offline and stops with `replay.diverged` when a request's hash
differs from the recorded one (commit 72aae59f, before the pin). Capability checks use the capabilities each
provider declares and the per-model parameters from the provider's model list and a documented capability table
(`src/ai/provider.cpp:184-187`, `src/ai/claude_connect.cpp:175`, `src/ai/model_parameters.cpp:94-123`); no empirical
capability probe is shipped. There is no traffic capture, so we claim no privacy guarantee. The provider layer is
design rationale, not an evaluated result; no study we found evaluates such a layer. Appendix C.3 gives one reason per
mechanism.

### E.5 Roles and tools (implemented, tested-repo, observed)

There are 20 role profiles. The coordinator's runnable list has 9 of them, so the other 11 (the melody, harmony, bass,
rhythm, percussion, orchestrator, counterpoint, expression, form and genre specialists, and the coordinator profile
itself) never run as roles in the AI song flow. Each role gets a
curated subset of at most 16 tools from the MCP registry (`kMaxRoleTools`; a provider request carries at most 20 strict tools). The tools only read, analyze or propose. Tool
changes are staged as proposals. No role gets shell, network, file or code tools. In the baseline inventory
(unpinned binary) the MCP server listed 70 tool contracts (65 distinct operations and 5 variants); the README states
69. The paper build tree has no MCP server executable, so this count was not re-taken on the pinned build and the
discrepancy is unresolved. In exploratory logs, tool use ranged from 0 to 520 calls depending on settings (Section 5.11).

### E.6 Song workspace (implemented, tested-repo, tested-X4)

The workspace holds the score with persistent revisions and branches. Commits are atomic and validated. A commit
that names an older base revision is refused (`ws.service.stale`). A commit that changes a locked track is refused
(`ws.service.locked`). The workspace command line returns exit code 7 for these refusals. An edit through
`change.commit` supplies a whole replacement score; there is no operation that names a track or note by reference.
Section locks guarded only section metadata at commit, so a whole-score edit to a locked section's notes passed; X4
did not test section locks. The workspace also has a request journal, periodic checkpoints, startup recovery and
archives meant to be portable (transfer tested on one machine; Appendix C.4). These are covered by 13 recovery and archive tests in the repository, but not by experiments in
this paper. The design reasons come, by analogy, from transaction, recovery and groupware work, where these
mechanisms are standard: commit-time validation detects proposals invalidated by intervening commits, but only at
the granularity of what is checked (Kung and Robinson 1981; Berenson et al. 1995). Appendix C.4 gives the fuller
rationale. No experiment here tests recovery, restoration, branching or transfer.

### E.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

The metric registry lists 110 metrics with directions and validity tooling (baseline inventory, unpinned binary; the
pinned CLI has no metric-listing command). The command line `analyze` of the pinned build reports 39 of them
(Appendix F.2, deviation 5). A ranking module provides non-dominated sorting and crowding distance; inside a front it orders
candidates by the weighted preference score first and uses crowding distance only to break ties, and it then keeps a
small diversity archive (up to five candidates at least 0.05 apart in root-mean-square objective distance;
`src/analysis/ranking.cpp:142-157`). A candidate with an unknown objective is incomparable for dominance, so it stays
in the first front, and is ordered by a score averaged over its known objectives only. Other components handle
unknown values differently: the composite excludes them and rescales, and the diversity search imputes 0.5
(`src/evolution/diversity_search.cpp:187`); the claims-versus-code audit (Section 5.12), read on the main branch,
counts four different rules. The discovery lab's shortlist skips semantic near-duplicates in rank order; MCP
`evolve.search` does not use the archive and evaluates at most 64 candidates (population at most 16, at most 8
generations). The command-line `campaign`, by contrast, evolves on the composite score alone
(`src/evolution/campaign.cpp:159`), so this ranking rule does not cover it. This is not NSGA-II crowded-comparison
selection: crowding does not keep diversity in the order itself. A composite score is also
reported; it is a fixed weighted sum over the analyzer's metrics, with a weight profile chosen by the project's genre
preset. Two analyzer limits matter for interpretation: the analyzer reads only the first lead track, and the theme
recurrence metric is unknown (not measured) for MGL songs because their themes are not tagged, and the composite
leaves it out. Metrics capture selected constructs
only (Yang and Lerch 2020; Lerch et al. 2025), so we treat all metrics as diagnostics, not as quality measures: each
needs a matched reference and can be exploited under strong optimisation, and agreement with listeners at the level of
systems would not license judging the individual candidates that MidiGenesis ranks.

### E.8 Reproduction and export (implemented, tested-repo, observed, tested-X1)

An export bundle can be replayed with `reproduce`. During the baseline inventory, `generate --preset
progressive_trance --seed 2026` matched the README's stated result exactly (160 bars, 7 tracks, 6,970 notes), and
`reproduce` reported identical canonical MIDI. MusicXML 4.0 export exists; it drops percussion tracks and says so, but, without listing them, it also drops tempo changes after the
first tick, key changes and duplicate pitches and unifies the durations within one chord to the longest, and MIDI export
rewrites same-pitch overlaps without a count. We therefore claim neither deterministic nor lossless roundtrip through
these formats.

## Appendix F. Method details

Full text of the X1-X7 method; Section 4 summarises it.

### F.1 Units and statistics

The independent unit is the brief. Seeds 1, 2 and 3 are nested within the brief and averaged per brief before
paired tests. X3 uses the strategy as its unit, a deviation from the brief unit declared in the preregistration.
- **Paired tests:** Wilcoxon signed-rank, exact (by enumeration, for every n). Zero differences are dropped and their
  count is
  reported. Effect size is the median difference and the matched-pairs rank-biserial r.
- **Single constraints on seed 1:** exact McNemar test.
- **Proportions:** Wilson 95% intervals where the units are sampled (briefs, seeds, strategies). Outcomes of
  deterministic checks over enumerated cases (X1 repetition, X4 fault classes) are reported as counts with the cases
  and fault types they cover, not as rates with intervals; the plan's Wilson intervals for them are in the run
  outputs. Differences of proportions get Newcombe intervals (promised, but computed
  only post hoc; deviation 11).
- **Monotonicity (X3):** Spearman ρ between level and measure over 12 runs per strategy.
- **Ranking agreement (X7):** Kendall τ against 200 random weight vectors drawn from Dirichlet(1).
- **Multiple comparisons:** Holm-Bonferroni within each experiment family, α = 0.05, two-sided.
- **Intervals for means:** 95% percentile cluster bootstrap over briefs (seeds stay inside their brief), 10,000
  resamples, RNG seed 20261203.
- **Missing data:** a failed generation, refused input or unknown metric value counts as a failure in the primary
  analysis and is excluded in a sensitivity analysis. All counts are reported.

### F.2 Deviations (all 22 entries)

The deviations file has 22 entries. Entries 1-7 were written during the runs; entries 8-16 were added after the
adversarial review and disclose departures the first draft had missed; entries 17-21 were added later the same day
(19 and 20 updated on 2026-12-04, UTC); entry 22, for X8, was added after its run. Entries 19-21 record the literature
process and a wording correction; the other 19 concern experiments. None changes a preregistered result. In
summary:
1. **Key spelling check (before the runs).** The `--key NOTE:scale` flag was checked on a non-paper preset for F#,
   Eb, Bb, C# and Ab. All were stored correctly. Nothing was tuned.
2. **X3 parameters.** The pinned catalog has 6 strategies with `density`, 6 with `energy` and none with `velocity`. The
   preregistered "velocity or dynamics parameter where exposed" was not available under that name. We ran `energy`
   as an exploratory secondary on notes per bar and mean velocity. Levels 0.2-0.8 were mapped onto each parameter's
   own range (see entry 13 for the consequence).
3. **X4 deferred.** The workspace command line was not in the first build. It was built later from the same pin.
4. **Pinning.** The paper commits on top of the pin touch no source path (see 4.2).
5. **X6 gap fill (found after the run).** `analyze` reports 39 of the 110 registered metrics, and `interval.gap_fill`
   is not among them. All 120 of its X6 values are missing. We record this as "not measurable through the command
   line", neither a pass nor a metric failure.
6. **X2 ceiling (found after the run).** Both arms met every scored constraint, so the paired test has no non-zero
   differences. We report a ceiling result. The template prose is regular for tempo, key, metre and duration, not for
   genre (entry 12).
7. **X4 procedure.** Because an edit replaces the whole score, a dangling reference to a nonexistent track or note
   cannot be expressed. The invalid-edit faults were instead an unallocated note id, a duplicate note id and a
   duplicate track id, across 10 invalid types taken from the validator code; the harness that fixes them was
   committed only after the run (entry 8). Refusals with exit code 4 (`ws.command.param`) count as refused under the
   preregistered rule (an explicit refusal with `ok: false`); the stricter exit-5/7-only rate is reported beside it.
   The log stores full command output. A harness smoke test ran once on a brief outside the X4 set before the
   recorded run, and no case was changed after it. Locked-track cases lock the target track first if needed (41
   setup commits, all accepted).
8. **Internal preregistration; X4 harness committed after the X4 run** (Section 4.1).
9. **Unlogged analyze runs.** X6 and X7 values come from 360 second `analyze` runs that were not logged and whose
   return codes were not checked; the 360 logged runs of the same commands all exited 0. A reproduction must rerun
   these 360 commands with logging.
10. **Accent alignment misassigned** to the X6 "should drop" list, like interval entropy.
11. **Newcombe intervals** for differences of proportions were promised and are computed only post hoc.
12. **X2 genre fallback** (post hoc): the prose arm recognised 5 of 23 non-default genre names (6 of 24 briefs
    including the one that requested the default preset).
13. **X3 integer truncation:** `density` is an integer in [1, 4]; the mapped levels sampled 1, 2, 2 and 3 and never 4.
14. **X5 procedure:** the preregistered MIDI export and re-import, and the tempo and metre map comparison, were not
    run. Decompiler messages were kept as 300-character tails and not categorised; they were re-captured post hoc.
15. **X4 interval unit:** the plan's Wilson intervals treat 80 sequential cases in 8 workspaces as independent; we
    now report X4 as enumerated counts (Section 5.4).
16. **X7 interpretation corrected:** the τ endpoint does not vary the composite's own weights, and the 0.68 endpoint
    has a random-ranking expectation of 0.70.
17. **RQ18 blocking reason superseded:** the plan blocks RQ18 for want of an album layer; that held for the pinned
    build, and an album layer has since been merged on the main branch (Appendix A). RQ18 is still not run.
18. **Compiler version not recorded:** the plan promised it, the manifest records only "MSVC". It was recovered post
    hoc from the build tree (Section 4.2). CI (Visual Studio 2022) and local builds (Visual Studio 2026) run the same
    pinned-hash tests; that implicit cross-compiler agreement holds for green runs only and is not reported as a
    result.
19. **Keyless OpenAlex calls in two literature red teams** (C09, C11), against the project rule; results disclosed and
    re-run with the key on 2026-12-04 (UTC), with identical totals and matching identities. No experiment is affected.
20. **Two cached full-text files re-rendered by Europe PMC** (version change, content unchanged); hashes updated, no
    verdict changed.
21. **Latency wording narrowed:** the pinned build's product audit records no latency, but the validation tool's
    developer wire log does (Section 3.4). No result uses latency.
22. **X8 analysis script written after its run.** The X8 plan was committed before any measurement, but
    `x8_analyze.py` was first committed with the results, about 3 minutes after the last command; the scoring rules
    were fixed by the plan, and a later edit only added a duplicate-key guard. The post hoc additions are listed in
    Appendix G.8; tempo p values against P-text were removed (decided by design), and the key p values moved from the
    main text to Appendix G.8. No planned X8 measure changed.

### F.3 Execution

The X1, X2, X3 and X5-X7 runs issued 1,096 logged commands (336 for X1/X2, 144 for X3 and 616 for X5-X7). All exited
with code 0. Each logged command records its arguments and wall time; total logged wall time was about 27 seconds
(26.8 s, so about 25 ms per command). In addition, X5-X7 ran each of its 360 `analyze` commands a second time,
unlogged, to capture full output (deviation 9). X4 was scripted through the shipped `midigenesis_ws command`
interface; its 2,387 logged requests (including setup, export and validation) took 132 seconds in total. The post hoc
analyses (Sections 5.2, 5.3, 5.5 and 5.7) read the saved outputs; two of them also re-ran the pinned binary offline
(`mgl decompile` on the 44 X5 inputs, and `preview` level maps for X3).

### F.4 Analysis plan, build and briefs

The analysis plan (`preregistration.json`) is internal and written by the same team; we do not call it a
preregistration in the registry sense, and "preregistered" below means only "fixed in that plan". It was committed to the repository at
8e671c2c (2026-12-03 04:36 UTC), 11 minutes before the first logged run (04:47 UTC), and was not lodged with any
third-party registry. It fixes the experiments, units, endpoints, tests, multiple-comparison policy, interval methods
and missing-data rules. It does not name the X4 fault types or their order; the X4 harness (`exp/x4_run.py`) that
fixes them was committed after the X4 run. The rule on tuning is strict: no brief, seed, parameter level or threshold
may change after the first run. Every departure is recorded in an append-only deviations file with its reason and
timing (Section 4.5). Analyses added after the adversarial review are labelled post hoc and exploratory.

The source was pinned at commit `f30c9b8df05c47f5569f60d12fd0d29c05294b0a`. The paper worktree carried only
paper-document commits on top of the pin. A diff of all source, test and build paths against the pin was empty, so the
built source equals the pin. We built the Release configuration with the `windows-msvc` preset (MSVC, Qt 6.11.1
msvc2022_64) on Windows 11 x64 (10.0.26300). The analysis plan promised the compiler version in the artifact
manifest, which records only "MSVC" (deviation 18). Recovered post hoc from the build tree's CMake files, whose
binaries still match the manifest hashes, the compiler was MSVC 19.51.36260.0 from Visual Studio 2026 (version 18)
Community; this value is not in the manifest. Analysis scripts ran on Python 3.12.10. The executables were:
- `midigenesis.exe`, sha256 `d5590d71cc7a0a892859617780ce7884d2b655ed5f3c4d27b0dcfc7dbe5f67b7`;
- `midigenesis_ws.exe`, sha256 `69333a7542cf4e28f24ae5fbb7b989f1f5e6beee280eb569f89e361be0e83371`.

The artifact manifest records hashes of the briefs, the preregistration, every script, every MGL fixture and every
output file. No experiment used the network or a language model.

We wrote 24 new briefs with a deterministic generator (seed 20261203) before any run. Each brief samples one of the
52 genre presets without replacement. It also samples a key (12 tonics, major or minor), a tempo (the preset default
scaled by a factor in [0.8, 1.2], rounded and clamped to 40-200 BPM), the preset's metre, and a target duration of 60,
90, 120 or 180 seconds. The prose comes from a fixed template, for example "Jig instrumental in F# major at 111 BPM,
6/8 time, about 180 seconds long." The prose names the genre by the preset's display name, and the brief's metre is
the preset's metre by construction, so the structured arm's metre (and, through flags, its tempo and key) is satisfied
by construction. We did not reuse the sealed holdout set of an earlier protocol, which is reserved for a separate
evaluation.

The X4-X7 material is the prose arm's output. Because the offline parser mapped 18 of the 23 non-default genre
names to its default preset (Section 5.2), 19 of the 24 seed-1 prose projects are `progressive_trance`; the material is therefore
far less varied in genre than the 24 sampled presets suggest.

The MGL fixtures are 20 files written for earlier lab studies (four EP pilot songs and 16 song-trial plans), hashed in
the manifest. All 20 were written by the research session, an LLM coding agent (Claude Code) acting as songwriter
under the authors' direction: in the song-trial H variants it wrote the melodies note by note, and the E variants
give the melody to an engine. None was written by the product's in-app provider, and no model was called during the
experiments.

In X1 and X2, `generate --prompt` reads the prose with the product's **offline** parser. No language model is
involved. The experiments therefore test the deterministic path, not LLM planning.

## Appendix G. Results detail

Full X1-X7 result text of the first revision (Sections 5.1-5.7 summarise it), the X8 detail, the earlier negative results, the earlier provider-run text and the claims-versus-code audit list.

### G.1 X1: Determinism (RQ20, RQ01, RQ03)

- `generate --prompt` repeated in a second process gave byte-identical MIDI in **72 of 72** (brief, seed) pairs.
- `mgl compile` of the 20 MGL fixtures at seeds 1-3 was byte-identical in **60 of 60** pairs.
- Canonical note events were identical in all of these pairs.
- Seed sensitivity: every one of the 24 briefs gave 3 distinct outputs for seeds 1-3.

These are counts over enumerated inputs, not a sampled rate: a deterministic path either repeats for a given input
or does not, so we give no interval.

This is determinism for one build, one input and one seed on one machine, re-run seconds later in the same working
directory and environment. No perturbation was tried: no other working directory, environment, locale, thread count,
build directory or machine. The 20 MGL fixtures were written by the research session, not by the product's provider
path. Distinct hashes across seeds show only that outputs differ, not by how much. X1 says nothing about other
machines or compilers, where missing dependencies and environment drift are measured leading causes of failed
re-execution (Trisovic et al. 2022; Pimentel et al. 2021), nor about the model step, where in contrast to the engine
hosted LLMs varied across runs even at temperature 0 (Atil et al. 2025, accuracy by up to 15% over 10 runs; Ouyang et
al. 2025, no equal test outputs for 48% to 76% of code tasks over five requests), so LLM results are recorded but not
shown to be reproducible (by default as hashes and the musical result; prompt and reply text only with opt-in
transcripts, Section 3.4). In one preprint, API-served models repeated their own temperature-0 outputs in 22.1% of
4,104 runs and locally deployed models in 95.6% (Rover et al. 2026, abstract only, not peer reviewed); in another,
two 7-8B models repeated exactly, one of them hosted, so the hosted path often fails to repeat, not always
(Khatchadourian and Franco 2025). Whether the local Qwen path repeats under fixed hardware, software and settings is
untested here: self-hosted serving can be made deterministic (LLM-42, Gond et al. 2026), but LM Studio is not such a
design. Repetition on one machine is not replication, robustness or correctness.

### G.2 X2: Brief-constraint adherence, prose vs structured (RQ01, RQ17; offline path)

**Table G2.** X2 constraint satisfaction.

| Constraint | Prose arm | Structured arm |
|---|---|---|
| Tempo, key, metre (seed 1) | 24 of 24 (Wilson 0.86-1.00) | 24 of 24 (Wilson 0.86-1.00) |
| Metre, all seeds | 72 of 72 | fixed by the preset |
| Duration within ±10%, all seeds | 72 of 72 | not scored (no flag; preregistered) |
| Paired difference per brief | 0 for every brief | |
| Wilcoxon | no non-zero differences, p = 1 | |
| Difference per constraint, seed 1 (post hoc Newcombe 95%) | 0 (-0.14 to 0.14) for tempo, key and metre | |
| *Genre preset as requested, seed 1 (post hoc, not scored)* | *6 of 24 (Wilson 0.12-0.45); 5 of 23 non-default* | *24 of 24 (0.86-1.00)* |

On the scored attributes, every constraint was met in both arms on all 24 briefs and 3 seeds. This is a
**ceiling result** (deviation 6), and it is partly built into the design: the brief's metre is the preset's metre,
and tempo and key reach the structured arm as flags, so the structured arm meets them by construction. Key was scored, as preregistered, from the project's declared key,
not estimated from the notes (Appendix I.1.1). In the
structured arm the durations are the preset defaults (for example 77.8 s for a 180 s request), and duration was not
scored there, as preregistered.

**Post hoc, exploratory: genre** (`exp/posthoc_genre.py`; deviation 12). Genre could have
separated the arms, but it was not a scored constraint. The project metadata shows that the offline parser read tempo,
key, metre and duration from the template prose but produced the requested genre preset in only 6 of 24 briefs at
seed 1 (18 of 72 over seeds 1-3). One of the six, B12, requested `progressive_trance`, the parser's default, so the
parser recognised only 5 of the 23 non-default genre names. The other 18 fell back to the default preset; for example
"Jig instrumental in F# major ..." gave a progressive_trance project with a four-on-the-floor drum engine. The
structured arm got 24 of 24. On genre the arms therefore differ (exact McNemar, b = 18, c = 0, p = 7.6e-6; difference
0.75, Newcombe 95% 0.51-0.88). The preregistered X2 result stands, but it should be read as "tied on the scored
attributes; different on the unscored genre".

X2 does not show adherence for free-form prose or for LLM-written plans. Separately, and only as an exploratory
observation on a different evidence class, the P1a pilot (Section 5.11) found a brief attribute lost in the LLM plan
path: a default `Tempo: 120 BPM` line overrode the tempo stated in the prose. That defect was fixed after the pin
(Appendix A).

### G.3 X3: Parameter control (RQ16, RQ03)

**`density`** is exposed by 6 strategies, all `contour_*` lead engines. It is an **integer** parameter (catalog: min
1, max 4). Our preregistered levels 0.2-0.8 were mapped onto that range as 1.6, 2.2, 2.8 and 3.4, which the engine
truncates to 1, 2, 2 and 3 without warning (deviation 13). The test therefore sampled three integer levels and never
level 4; levels 0.4 and 0.6 gave identical output in every strategy and seed. Over the sampled levels, all 6
strategies had Spearman ρ ≥ 0.8 between level and notes per bar (ρ 0.88-0.89; Wilson 0.61-1.00), with means of about
3.3, 6.3 and 9.35 notes per bar; the change from the lowest to the highest sampled level was 12 to 51 times the
pooled between-seed SD. The "step function" of our first draft is this truncation, not a property of the
engine, and the test does not establish whether `density` gives finer control than its four integer settings.

*Post hoc, exploratory* (`exp/posthoc_x3_levels.py`, pinned binary, offline, seeds 1-3, 8 bars): the integer levels
1-4 give four distinct outputs in every strategy, at about 3.2-3.5, 6.1-6.6, 9.2-9.5 and 12.0-13.0 notes per bar
(ρ 0.97-0.98). Values 1.6 and 1; 2, 2.2, 2.8 and 2.99; and 3.4 and 3 give byte-identical output.

**`energy`** (6 drum strategies, range 0-1; exploratory, deviation 2):
- Notes per bar: ρ ≥ 0.8 in only 1 of 6 (ρ 0.26-0.89). The ρ endpoint ignores magnitude. The one "passing" strategy,
  `drums_ambient_pulse`, changed by 0.125 notes per bar (2%), while `drums_four_on_floor` changed by 2.2 notes per bar
  (19%) and "failed". Across the six strategies the change from the lowest to the highest level was 1-19% of the
  starting density, or 0.5 to 9 times the pooled between-seed SD (`drums_ambient_pulse` has no seed variation);
`drums_rock`, for example, went from 13.6 to 14.6 notes per bar.
- Mean velocity: ρ ≥ 0.8 in 0 of 6.
- Post hoc, every value from 0 to 0.5 gave byte-identical output in all six strategies, and the 11 values 0-1.0 gave
  only 2 to 4 distinct outputs per strategy. `energy` acts as a few thresholds, mostly above 0.5.

Measured in isolated 8-bar previews, `energy` is a weak, thresholded control of density and does not control
velocity. Velocity
and timing, with articulation, which MidiGenesis does not measure, carry performance variation (Gillick et al. 2019; Cancino-Chacón et al. 2018; Oore et al. 2020), so this
dimension is left uncontrolled by `energy`. A monotone response, where it exists, is not evidence that the change is
musically useful: in a deterministic engine, explicit parameters make attributes settable and measurable by
construction, in the sense that each accepted value maps deterministically. The distinct levels are not stated to the
plan author: the X8 plans wrote 6 of 21 PARAM energy values and 468 of 899 section ENERGY values at 0.5 or lower,
where drum output is identical, and the targets they meet are style- and tempo-relative ranges set by hand.

### G.4 X4: Transactional edit safety (RQ07)

X4 used 8 workspaces (briefs B01-B08, prose arm, seed 1) and 10 cases per class per workspace, in a fixed order:
controls, then stale, then invalid, then locked. Control, stale and locked edits each changed one note's velocity by a random
nonzero amount (-20 to +20, drawn per case and kept within 1-127); invalid edits made no velocity change and injected
one of 10 field or id faults instead, so the stale and locked classes differ from the controls only in their fault. Every commit came from one command-line principal; no AI actor and no
actor or permission distinction was exercised.

**Table G4.** X4 results.

| Class | n (workspaces) | Refused, state unchanged | Fault types | Refusal paths (exit, code: cases) |
|---|---|---|---|---|
| Stale base revision | 80 (8) | 80; all 8 workspaces | 1 (older token, whole older score) | exit 7 `ws.service.stale`: 80 |
| Locked track | 80 (8) | 80; all 8 workspaces | 1 (edit to a track flagged locked) | exit 7 `ws.service.locked`: 80 |
| Invalid content | 80 (8) | 80; all 8 workspaces | 10 (7 out-of-range fields, 3 id faults) | exit 4 `ws.command.param`: 56; exit 5 `ws.envelope.ids`: 24 |
| Control (valid edit) | 80 (8) | 80 accepted, state changed | 1 (one velocity change) | - |

All 41 lock-setup steps succeeded, and `validate` returned 0 for every workspace at the end. These are outcomes of
deterministic checks over enumerated cases, so we report counts and coverage rather than rates: the 240 faults
exercise 12 fault types and four refusal paths (the stale check, the lock check, the score reader's range checks
and the envelope id check). The cases are sequential within a workspace and the lock set accumulates, so they are not 80
independent trials per class; the analysis plan's Wilson intervals, which treat them as such, are kept only in the
run outputs (deviation 15).

What the three fault classes test is narrower than their names:
- **Stale:** each stale edit is a whole older score plus one velocity change, sent with the older revision token. It
  would also revert every intervening commit, so any check (token equality or content comparison) refuses it. No
  stale-but-non-conflicting edit was sent, so X4 does not test whether a stale check refuses too much.
- **Locked:** the lock is a flag (`locked: true`) carried inside the submitted whole score. Not tested: a commit that
  clears the flag and edits in the same request, a `lock_change` from a non-person actor, and edits to an unlocked
  track while another track is locked.
- **Invalid:** 56 of the 80 invalid edits are out-of-range field values (pitch 128 or -1, velocity 0 or 128, duration
  ≤ 0, start < 0), refused by the score reader with exit 4 (`ws.command.param`). These are schema or range checks,
  not semantic faults. If only exit codes 5 and 7 counted as refusals, the invalid class would be 24 of 80. The 56
  exit-4 cases return `ok: false` with an explicit code, which meets the preregistered rule.

So X4 shows that the command line refused whole-score replacements sent with a non-head token, edits to tracks
flagged locked in the submitted score, and schema-invalid scores, and accepted one kind of valid edit. All controls
ran before any lock existed, so false refusals under locks are untested. Scope: single process, sequential commands,
one machine, command-line path only. Concurrent writers, crash recovery, and the studio and MCP paths were not
tested.

### G.5 X5: Roundtrip compile → decompile → compile (RQ08)

The main X5 finding is an engine defect that the roundtrip exposed. The engines emit same-pitch overlapping notes on
one track. A standard MIDI file cannot pair such notes unambiguously, because a note-off does not say which same-key
note it ends. They did so in 22 of the 24 generated projects: 2,505 of their 57,529
canonical note events (4.4%), from 24 to 302 events per affected piece (median over all 24 projects 84.5; 1.8-6.2% of
an affected piece's events). MIDI export rewrites these overlaps without a count (Section 3.8), and the decompiler
drops them with a counted warning. A breakdown by engine was not computed. The MGL fixtures are a weaker test: their
roundtrip mostly exercises explicit-note serialisation (below), so their 19 of 20 says little about the engines.

**Table G5.** X5 results.

| Material | Identical canonical note events | Preserved fraction (median; minimum) |
|---|---|---|
| MGL-authored fixtures (serialisation only) | 19 of 20 | 1.0; 0.993 |
| Projects made by `generate` | 2 of 24 | 0.954; 0.938 |
| All | 21 of 44 (Wilson 0.34-0.62) | |

**What is lost** (post hoc, `exp/posthoc_x5_losses.py`; deviation 14). Across the 23 non-identical roundtrips, 2,521
note events were lost and none were added. All 2,521 lost events overlap another note of the same pitch on the same
track: the decompiler drops same-pitch overlapping notes, whose note-offs a standard MIDI file cannot pair
unambiguously. In `02_long_watch` this is 16
pad notes; in the five largest generated losses it is 302 (B01), 245 (B17, B23), 210 (B04) and 171 (B07). The
decompiler reports these drops: a warning `mgl.decompile.overlap` states the number of dropped notes, and over the 23
pieces its counts sum to exactly 2,521. Our run log, however, kept only a 300-character tail of the decompiler output,
which cut that warning off, and the first draft attributed the losses to recorded engine tracks, metadata entries and
chord splits. That attribution was wrong: `01_ignition` gets the same "recorded engines kept" note and is identical,
and chord splits act on chord symbols, not note events. We re-captured the full messages post hoc with the pinned
binary; the re-run decompiled files are byte-identical to the run's in 44 of 44.

The losses are therefore reported by the decompiler, but only as a count in a warning; the preregistered
categorisation of reported unsupported semantics was not done in the run. For the MGL fixtures, the roundtrip mostly
exercises explicit-note serialisation, because the decompiler writes recorded engine output back as explicit notes.
The preregistered MIDI export and re-import roundtrip and the tempo and metre map comparisons were not run. Measuring
loss after canonicalization follows score-diff and optical music recognition work,
where normalizing encodings to a canonical form makes differences countable (Foscarin et al. 2019; Hajic et al. 2016;
Mayer et al. 2024). Such counts differ between diff tools and between metrics and only moderately track human-judged
severity, so our counts hold for one canonical comparison (note events) only; that work does not concern generator
roundtrips.

### G.6 X6: Metric behaviour under predeclared perturbations (RQ13)

X6 replicates the tests of the earlier MG-287 study on new material: the 24 prose-arm pieces at seed 1. The
perturbations were tempo ×1.3, velocity ×0.82, transposition +5 semitones, and a within-track pitch shuffle (seed
20261203). A metric passes invariance if at least 90% of pieces change by at most 0.05. It passes known groups if at
least 70% of pieces are lower after the shuffle, with Wilcoxon p ≤ 0.05 (Holm over metrics) and r < 0.

**Table G6.** X6 results.

| metric | invariant to tempo / velocity / transpose (≥ 90% within 0.05) | shuffle: lower / n | mean change | r | Holm p | known-groups pass |
|---|---|---|---|---|---|---|
| melody.phrase_development | yes / yes / yes | 19/24 (5 unchanged) | -0.105 | -1.00 (over 19 non-zero) | < 0.001 | yes |
| melody.leap_recovery | yes / yes / yes | 22/24 | -0.128 | -0.93 | < 0.001 | yes |
| harmony.chord_tone_ratio | yes / yes / yes | 24/24 | -0.442 | -1.00 | < 0.001 | yes |
| melody.stepwise_ratio | yes / yes / yes | 24/24 | -0.256 | -1.00 | < 0.001 | yes |
| melody.motif_recurrence | yes / yes / yes | 24/24 | -0.223 | -1.00 | < 0.001 | yes |
| melody.interval_entropy | yes / yes / yes | 3/24 | **+0.078** | +0.83 | < 0.001 | misassigned (rises, as an entropy should) |
| rhythm.accent_alignment | yes / **no (11/24)** / yes | 0/24 (24 unchanged) | 0 | - | 1 | misassigned (rhythm metric) |
| interval.gap_fill | not measurable through the CLI (39 of 110 metrics reported; deviation 5) | - | - | - | - | missing |

In summary: **5 of 5 testable pitch metrics passed** the known-groups test; 2 metrics were misassigned by our
analysis plan; 1 was not measurable. Zero differences are dropped by the Wilcoxon test, so phrase development's
r = -1.00 is over 19 pieces; 5 of 24 did not change.

Readings:
- **Interval entropy** rises when pitches are shuffled, as an entropy measure should. Listing it among the metrics
  that "should drop" was a design error in our analysis plan. We report it as it is.
- **Accent alignment** cannot change under a pitch shuffle, because it is a rhythm metric, and MG-287 had already
  reported it unchanged. Listing it among the metrics that "should drop" was the same kind of design error (deviation
  10). It is not invariant to velocity scaling: 13 of 24 pieces moved by more than 0.05. In MG-287, its 36 pieces
  stayed within tolerance (maximum change 0.046). This replication is a partial failure for velocity invariance.
- **A low bar, and a confound.** A full within-track pitch shuffle is a blunt manipulation, and engines that place
  chord tones on strong beats make chord-tone ratio easy to lower. The base was analysed from the original file and
  every perturbation from a re-serialised file, so each invariance result and each known-groups change mixes the
  perturbation with any effect of re-serialisation. There was no identity re-serialisation (null perturbation) to
  separate the two, and no graded degradation. Accent alignment's velocity failure could therefore be partly a
  serialisation effect; this is untested. The material is also narrow: 19 of the 24 pieces share one preset.
- **Agreement with MG-287:** leap recovery passes here but failed in MG-287 (19% lower). Phrase development passes
  here (79% lower) but narrowly failed there (69%). Material, n and generator differ, and 19 of our 24 pieces share one
  preset (`progressive_trance`), so genre diversity cannot explain the difference. Its cause is unknown.

These are construct checks only. No metric here is a quality measure.

### G.7 X7: Pareto vs a single score (RQ14)

For each brief, the pool was 10 prose-arm generations (seeds 1-10), scored on five objectives: chord-tone ratio,
motif recurrence, groove consistency, role separation, and the negative of register collisions (pitch-range
overlaps and part crossings in the score; tuning of pitched drums and spectral masking after rendering are outside it).

The composite score is the `analyze` composite: a fixed weighted sum over the analyzer's metrics, with a weight
profile chosen by the project's genre preset. Because of the genre fallback (Section 5.2), 190 of the 240 composites
used the `progressive_trance` profile. Its weights were never varied.

- Non-dominated candidates per brief: median 8 of 10 (range 5-10).
- **Of the non-dominated candidates, a mean 0.68 lay outside the composite score's top 3** (cluster-bootstrap 95%
  interval 0.64-0.71).
- Against 200 random weightings of the five objectives per brief, the composite ranking had median Kendall τ 0.42. In
  62% of draws τ was below 0.5.
- Pairwise objective correlations within a brief were near zero (median |ρ| ≤ 0.22). The largest was between
  chord-tone ratio and groove consistency (median ρ -0.22).

**Post hoc reference values** (`exp/posthoc_x7_null.py`; deviation 16):
- Under any ranking that is random with respect to dominance, the expected fraction of non-dominated candidates
  outside a top 3 of 10 is 1 - 3/10 = 0.70, whatever the number of non-dominated candidates. A permutation null over
  the observed non-dominated sets (uniform random top 3, 20,000 draws, RNG seed 1) has mean 0.700, 95% range
  0.663-0.737, and P(null ≤ 0.680) = 0.15. The floor, reached when the top 3 are all non-dominated, is 0.59.
- For τ: two random weightings of the same five objectives agree at median τ 0.56 (40% of draws below 0.5), and the
  composite against an equal-weight sum of the five gives median τ 0.47.
- Bootstrap 95% intervals (over briefs) for the median within-brief correlations: chord-tone ratio vs groove
  consistency -0.29 to -0.13; every other pair's interval lies within -0.36 to 0.30. Each within-brief coefficient
  rests on 10 candidates.

Read with these references, the composite's top 3 kept non-dominated candidates no better and no worse than a random
ranking would, and the composite agreed only moderately with weighted sums of the five objectives, somewhat less than
two random weightings agree with each other. The τ endpoint compares different objectives (the composite's metrics
and weights against the five X7 objectives); it does not measure how much the composite depends on its own weights.
With weakly correlated objectives and only 10 seeds, nearly every candidate is non-dominated. Nondominated selection
returns a set of trade-off alternatives where a weighted sum returns one point per weighting (Akhter et al. 2026;
Freitas and Guimaraes 2011), and musically relevant objectives can conflict (Freitas and Guimaraes 2011; Jaques et al.
2017, measured across training variants rather than within a candidate pool), though here the correlations were small. Nondominated selection with diversity maintenance can retain
trade-offs that one fixed weighted sum discards only when a few objectives genuinely conflict and the pool is large
enough to populate the front; X7 missed that condition (nearly unrelated objectives, pools of 10, composite weights
never varied), so it shows nothing that a few weightings would miss. X7 does not show that Pareto search finds better
music. Because most
candidates are non-dominated, Pareto filtering is also of limited use on pools this small, consistent with Allmendinger
et al. (2022), where the share of non-dominated solutions grows quickly with the number of objectives.

### G.8 X8 detail

All values are from `exp/x8-results.json` and `exp/x8-results.md` (generated by `x8_analyze.py`), except the repair-turn and code-distance paragraphs, which come from the MG-286 `cells.jsonl`, `real-run-meta.json` and git (post hoc, pass 3). The repair-turn paragraph, the tool-call counts and the generation timestamps cannot be re-verified: their source
files were lost (deviation 23). The code-distance paragraph comes from git and can still be checked. The plan is
`exp/x8-plan.md`. Binaries: `midigenesis.exe` d5590d71...f67b7 and `midigenesis_ws.exe` 69333a75...e83371, both
hash-verified and not rebuilt; only `midigenesis.exe` was run. Plan commit 0f939fec (2026-12-03T18:53:39-05:00);
first command 23:54:48Z, last 23:55:14Z; 1,036 commands, 0 with a non-zero exit; 0 USD, 0 provider calls (the run and
analysis scripts contain no provider or network path); 187 inputs hashed (183 plans, two `cells.jsonl` files, the
MG-286 comparative report and the prompt set).

**Inputs per arm.** Recorded cells / accepted / plan files / plan sha256 equal to the record: Claude direct 56 / 54 / 54
/ 54; Claude with tools 55 / 55 / 55 / 55; Qwen direct 59 / 46 / 46 / 46; Qwen with tools 59 / 28 / 28 / 28 (229 cells,
all keys unique). Qwen direct and Qwen with tools include 4 seed-99 cells each from a first pass (4 and 3 accepted).

**Repair turns** (added in pass 3; post hoc). In the MG-286 `cells.jsonl`, `repairs` counts the further attempts after
a plan the compiler rejected: the benchmark's real-arm loop (`bench::generateRealArm` in
`src/evolution/comparative_benchmark.cpp` at d1a4b24a) increments it before each new attempt and sends the compiler
diagnostics back with "Answer again with the complete corrected MGL 1 document only", for at most `maxRepairs = 2`
(`real-run-meta.json`: `"repairs": 2`); `requests` = `repairs` + 1 for direct cells. In the tool arms the model could
also call `mgl_check` (parse and compile with the cell seed) inside the tool loop, which is not counted as a repair,
and a tool-loop failure ended the cell without a repair turn. The product's song-session planner allows one repair
turn (`kMaxLlmPlanRepairTurns = 1` in `include/midigenesis/orchestration/llm_song_plan.h` at f30c9b8d). Accepted cells
with 0 / 1 / 2 repair turns: Claude direct 0 / 12 / 42; Claude with tools 14 / 41 / 0 (6 of the 14 with tool calls);
Qwen direct 6 / 24 / 16; Qwen with tools 28 / 0 / 0 (all 28 with tool calls); in all 48 / 77 / 58. Within the product's
limit of one repair turn, 125 of the 183 were accepted. Because the harness's repair message carried full diagnostics
with hints and the product's carries only codes and locations without the rejected plan, this figure does not estimate
how often the product would accept these plans.

**Generation build and code distance to the pin.** The Claude cells' first request (2026-12-01 21:43:34 UTC) came one
minute after commit d1a4b24a; the Qwen cells ran 2026-12-02 11:37-18:08 UTC on the same branch, whose head moved from
df6fd00a to cb7a4656 during the run; `git diff d1a4b24a df6fd00a -- src` is empty and `git diff d1a4b24a cb7a4656 --
src` touches only `src/orchestration/full_song_workflow.cpp`. `git diff --stat d1a4b24a f30c9b8d` over `src/` and `include/midigenesis/`
for mgl, generators, theory, analysis, arrange, core, midi, export and evolution: 10 files changed, 164 insertions, 19
deletions (src/core/project.cpp 12, src/core/score.cpp 16, src/core/validate.cpp 71, src/evolution/comparative_benchmark.cpp
4, src/export/package.cpp 10, src/export/production_midi.cpp 4, src/midi/smf.cpp 40, and headers core/project.h,
core/validate.h, midi/smf.h); no change under src/mgl, src/generators, src/theory, src/analysis, src/arrange or
src/cli. The non-merge commits behind these paths are 522bafc3 (SMF export version 2; the benchmark's identity hash
pinned to version 1), 679fb3ca and df653226 (faster large-song validation and score reading with identical results;
bounds for 1,000,000-note project import). The range holds 315 commits (233 without merges) and changes 186 files
under `src/`. Both builds ran from the same repository path and Qt installation (machine identity was not recorded); the pinned build used MSVC
19.51.36260.0, and the generation build's compiler version was not recorded.

**Deviations and post hoc items.** The analysis script was written after the run and first committed with the
results, about 3 minutes after the last command; the scoring rules were fixed by the plan, and a later edit added
only a duplicate-key guard (deviation 22). Post hoc additions, not in the plan, are the per-arm satisfied-count table,
the parser-miss analysis, the single exploratory key p per pairing (which replaced 128 uncorrected p values of the
first version), the declared-scale note share, the counts of plans with unrealised constructs, two extra construct
counters, the overlap counts, the median preserved fraction in the table and, in pass 3, the repair-turn counts and
the code distance above. Tempo p values against P-text were removed, because that contrast is decided by design.

**Compiler messages on accepted plans** (warnings and notes, no errors; no plan printed an engine-fallback line):
Claude direct `mgl.arr.instrument_role` 26, `mgl.compile.unrealized` 38, `mgl.sem.role_mismatch` 5; Claude with tools
16, 23, 5; Qwen direct 3, 5, 2; Qwen with tools 6, 13, 2. Each `mgl.compile.unrealized` count equals the number of
plans carrying the note (energy-ramp ends and cadence goals validated but not generated).

**Roundtrip.** Median preserved fraction 1.0 in every arm; minimum 0.989209 (Qwen with tools). The 8 lost note events
come from qwen_local-llm-tools_P012_2026 (275 of 278 kept, 3 overlaps dropped) and qwen_local-llm-tools_P025_7 (3,061
of 3,066 kept, 5 dropped); none was added.

**Census rule.** If a realisation has no same-pitch overlap within any track, MIDI export versions 1 and 2 are equal and
the CLI bytes are compared with the recorded hash directly (181 plans). Otherwise a Python re-encoder is used, trusted
only because in version-2 mode it reproduced the CLI bytes for all 183 realisations (2 plans; their CLI version-2 bytes
equal the recorded hash in 0 cases, as expected). Drift rows 0; not comparable 0.

**Table G8a.** Stated attributes, satisfied / cells with the attribute stated (ITT) and / realised cells (PP).

| Arm, seed | Cells | Realised | Tempo ITT | Tempo PP | Key ITT | Key PP | Metre ITT | Metre PP | Genre (proxies) |
|---|---|---|---|---|---|---|---|---|---|
| Claude direct, 2026 | 30 | 28 | 28/30 | 28/28 | 28/30 | 28/28 | 2/2 | 2/2 | not estimable |
| Claude direct, 7 | 26 | 26 | 26/26 | 26/26 | 26/26 | 26/26 | 1/1 | 1/1 | not estimable |
| Claude tools, 2026 | 30 | 30 | 30/30 | 30/30 | 30/30 | 30/30 | 2/2 | 2/2 | not estimable |
| Claude tools, 7 | 25 | 25 | 25/25 | 25/25 | 25/25 | 25/25 | 1/1 | 1/1 | not estimable |
| Qwen direct, 2026 | 30 | 23 | 23/30 | 23/23 | 23/30 | 23/23 | 2/2 | 2/2 | not estimable |
| Qwen direct, 7 | 25 | 19 | 19/25 | 19/19 | 19/25 | 19/19 | 1/1 | 1/1 | not estimable |
| Qwen tools, 2026 | 30 | 13 | 13/30 | 13/13 | 13/30 | 13/13 | 1/2 | 1/1 | not estimable |
| Qwen tools, 7 | 25 | 12 | 12/25 | 12/12 | 12/25 | 12/12 | 0/1 | 0/0 | not estimable |
| P-text, 2026 | 30 | 30 | 1/30 | 1/30 | 20/30 | 20/30 | 2/2 | 2/2 | 3/10 |
| P-text, 7 | 26 | 26 | 1/26 | 1/26 | 17/26 | 17/26 | 1/1 | 1/1 | 3/10 |
| P-hint, 2026 | 30 | 30 | 30/30 | 30/30 | 20/30 | 20/30 | 2/2 | 2/2 | 10/10 |
| P-hint, 7 | 26 | 26 | 26/26 | 26/26 | 17/26 | 17/26 | 1/1 | 1/1 | 10/10 |

Tempo was stated as a hint for 30 prompts, key for 30 (mode in 23) and metre for 2 (P021 6/8, P028 7/8). The proxies
are deterministic functions of the prompt and options, so seed 7 is a second sample only on the LLM side. P-hint genre
is satisfied by construction (the hint is passed as a preset); P-text genre is the parser's own reading. The metre ITT
misses (Qwen with tools, P021, both seeds) are failed recorded cells, not wrong values.

**Table G8b.** Paired counts within provider, prompt and seed (n, b = LLM only, c = proxy only). Key against P-text
(P-hint gives identical key outcomes); tempo against P-hint only.

| Seed | LLM arm | Key ITT n, b, c | Key PP n, b, c | Tempo vs P-hint ITT n, b, c | Tempo vs P-hint PP n, b, c |
|---|---|---|---|---|---|
| 2026 | Claude direct | 30, 10, 2 | 28, 10, 0 | 30, 0, 2 | 28, 0, 0 |
| 2026 | Claude tools | 30, 10, 0 | 30, 10, 0 | 30, 0, 0 | 30, 0, 0 |
| 2026 | Qwen direct | 30, 7, 4 | 23, 7, 0 | 30, 0, 7 | 23, 0, 0 |
| 2026 | Qwen tools | 30, 4, 11 | 13, 4, 0 | 30, 0, 17 | 13, 0, 0 |
| 7 | Claude direct | 26, 9, 0 | 26, 9, 0 | 26, 0, 0 | 26, 0, 0 |
| 7 | Claude tools | 25, 9, 0 | 25, 9, 0 | 25, 0, 0 | 25, 0, 0 |
| 7 | Qwen direct | 25, 6, 3 | 19, 6, 0 | 25, 0, 6 | 19, 0, 0 |
| 7 | Qwen tools | 25, 3, 7 | 12, 3, 0 | 25, 0, 13 | 12, 0, 0 |

Exploratory p (post hoc choice of one test per pairing, uncorrected): exact McNemar for key, PP, seed 2026, LLM vs
P-text: Claude direct b = 10, c = 0, p = 0.00195; Claude tools 10, 0, 0.00195; Qwen direct 7, 0, 0.0156; Qwen tools 4,
0, 0.125. Tempo against P-text is decided by construction (the hint is withheld from P-text) and is not reported as a
comparison; its counts are kept in the JSON, labelled.

**Post hoc parser-miss analysis** (seed 2026; stated tonic pitch class and mode -> declared): P007 4 (mode unstated) ->
9 minor; P008 10 minor -> 2 minor; P010 3 major -> 2 minor; P011 0 (mode unstated) -> 2 minor; P012 6 minor -> 2 minor;
P014 10 major -> 2 minor; P017 8 (mode unstated) -> 2 minor; P018 7 (mode unstated) -> 2 minor; P024 5 (mode unstated)
-> 2 minor; P030 3 major -> 2 minor: 10 of 30 misses. The parser fails on every bare-tonic prompt (P004, P007, P011,
P013, P017, P018, P024); its two scored hits among them (P004, P013) coincide with default keys (verification control
runs with "in G" in the same sentences gave the same declared key). It reads the stated key in 18 of 30 prompts; the
misses are hyphenated accidentals and bare tonics.

**Post hoc declared-scale note share** (duration-weighted share of non-drum note time inside the declared scale; median,
minimum, plans below 0.8): Claude direct 0.9802, 0.8569, 0/54; Claude tools 0.9927, 0.8678, 0/55; Qwen direct 1.0,
0.6522, 2/45 (one plan with an unmapped scale left out); Qwen tools 0.9894, 0.8518, 0/28; P-text (2026) 0.9777,
0.8962, 0/30; P-hint (2026) 0.9777, 0.9319, 0/30.

**Table G8c.** MGL construct usage (plans using / plans). MOTIF and RHYTHM are required sub-clauses of THEME, and
TRANSFORM is the required clause of THEME ... FROM, so their counts coincide by grammar; MOTIF and TRANSFORM are matched
as substrings.

| Construct | Claude direct | Claude tools | Qwen direct | Qwen tools |
|---|---|---|---|---|
| PPQ | 0/54 | 0/55 | 29/46 | 6/28 |
| More than one TEMPO | 0/54 | 0/55 | 0/46 | 1/28 |
| Metre other than 4/4 | 7/54 | 7/55 | 5/46 | 2/28 |
| More than one METER | 0/54 | 0/55 | 0/46 | 0/28 |
| ENERGY ramp (TO) | 20/54 | 9/55 | 3/46 | 9/28 |
| HARMONY | 54/54 | 55/55 | 45/46 | 28/28 |
| More than one HARMONY | 21/54 | 15/55 | 11/46 | 21/28 |
| THEME (= MOTIF = RHYTHM) | 54/54 | 40/55 | 26/46 | 17/28 |
| THEME ... FROM (= TRANSFORM) | 47/54 | 25/55 | 2/46 | 5/28 |
| PHRASE | 29/54 | 1/55 | 1/46 | 0/28 |
| PATCH | 7/54 | 2/55 | 4/46 | 5/28 |
| ENGINE (explicit) | 54/54 | 55/55 | 45/46 | 28/28 |
| Per-section IN override | 53/54 | 51/55 | 33/46 | 28/28 |
| MUTE | 51/54 | 44/55 | 29/46 | 22/28 |
| DENSITY | 54/54 | 50/55 | 37/46 | 22/28 |
| REGISTER | 54/54 | 55/55 | 44/46 | 28/28 |
| INSTRUMENT | 48/54 | 39/55 | 14/46 | 18/28 |
| ROLE | 54/54 | 55/55 | 45/46 | 28/28 |
| Median SECTION / TRACK count | 5 / 5 | 5 / 5 | 5 / 5 | 5 / 5 |

**Same-team repetition.** A separate read-only review (an agent session; its working note is not in the repository, and its fixes are commit 660fa39a) reran `x8_analyze.py` and obtained byte-identical
`x8-results.json` and `x8-results.md`; recompiled 10 randomly drawn plans plus 3 Qwen direct plans and 1 overlap plan
twice in separate processes (all pairs byte-identical and equal to the run's hashes); repeated 3 roundtrips (values
equal to the run's); and checked the plan's commit order, the input counts and that no measure, arm, exclusion or
test departed from the plan. Its presentation fixes (post hoc labels, removal of tempo p values against P-text, one key
p per pairing, b and c counts, the parser-coverage reading) are applied above and in Section 5.8.

### G.9 Earlier negative results

Two earlier computational studies in the repository ran under their own protocols, not under this paper's
analysis plan. We report them because they are negative, and negative findings delimit hypotheses only for the configurations tested (Dacrema et al.
2019; Melis et al. 2018; Musgrave et al. 2020).

**MG-286 offline benchmark (tuning set, 0 USD; the offline arms of the plan benchmark whose real-provider arms X8
replays).** Arm A1 (MGL with algorithmic critique) was compared with arm A0
(the earlier procedural generator) on the primary objective O3 (`longform.energy_arc_fit`). The mean difference was
-0.152 with r = -0.920, and the Holm-corrected test rejected the null. The direction was **opposite to the
preregistered hypothesis H2**. Removing critique (A2 vs A1) gave an O3 difference not distinguishable from zero.
Objectives O1 and O2 were unknown for the MGL arms because they had no chord map. The sealed holdout evaluation of
that protocol was never run. The critique fitness of arm A1 includes two metrics that MG-287 later found gameable
(leap recovery and accent alignment), so this result is also partly circular. No experiment in this paper tests
revision. The literature supports bounded revision only with a sound deterministic check the reviser cannot edit, with
gains that depend on the model and with resampling as a competitive baseline in code and math studies; the product's reviser instead reseeds a
window against the window's distance from the song's own median (`src/orchestration/revision_specialist.cpp:192-214`,
`src/analysis/localization.cpp:136-147`), the default studio session runs one pass, and the multi-round loop runs only
in tests. This is the pinned build's behaviour; a later documentation-only change is listed in Appendix A.

**MG-287 metric validity study.** The material was 36 original synthetic pieces in three styles, plus the MG-286
tuning report. No human data was used. The study recorded **11 failures**:
- O3 `longform.energy_arc_fit` was unknown on all 36 pieces (counted as failures).
- Known groups (pitch shuffle): phrase development failed (69% lower, 11 unchanged); gap fill failed in the wrong
  direction (33% lower, mean +0.262, r +0.67); leap recovery failed (19% lower, r +0.29, p 0.15). Chord-tone ratio
  passed (100% lower, mean -0.456).
- Gaming (single-metric random mutation, 40 proposals, 6 pieces): leap recovery (mean +0.232, maximum +1.000) and
  accent alignment (+0.159) were gameable, while other metrics moved slightly down. Phrase development and gap fill
  were inflatable (+0.222, +0.150). Both gameable metrics are part of the MG-286 critique fitness.
- Rank stability of the MG-286 arm rankings, after a re-run: bootstrap agreement O1 0.55, O2 1.00, O3 0.51, O4 0.81,
  O5 0.49. Only O4 gave a stable full ranking.

Its conclusion was that every studied metric remains a diagnostic and none is a quality proxy. Under strong
optimization pressure, a proxy can rise while the target falls (Gao, Schulman and Hilton 2023; Jaques et al. 2017); MG-287 applied
only weak pressure (40 random single-metric mutations), so it shows that two metrics can be inflated, not that
optimizing them harms anything. The product's evolutionary search, however, iterates selection on such metrics, so
exploitation remains a live risk there. The unknown values above change how the remaining results can be read (Sterne et al. 2009), and the unstable bootstrap rankings above show that point comparisons of these metrics need interval estimates (Agarwal et al. 2021).

### G.10 Claims-versus-code audit

After the first draft, the paper's statements were read against the code, as a check of the paper rather than of the
product. **Method.** A separate planning session listed every place where a statement in the manuscript, an
argument node or the analysis plan rested on design text, documentation or node wording, and re-read the cited code
on the main branch of the day (inventory and re-reads at commits f008bc68 to b7fdcf55); the research lead added items
from the literature review rounds and from its own code checks. Each item names the statement, the code locations
and the fix. The list is kept with the round-6 planning documents (`paper-code-mismatches.md`).

**Result.** The audit found 23 items; three extend earlier ones, so 20 distinct issues (two further items, 24 and 25, were added on 2026-12-04 UTC from the X8 analysis; Appendix A):
- 10 paper statements that the code contradicted (for example, the absence of an album layer; resend only after rate
  limits; pinned model versions; section locks that also protect notes; redaction of every provider-bound text; an
  enumerable list of export differences);
- 7 statements whose scope had to be stated (for example, adherence scorers reachable only from test tools; a
  revision loop that reseeds against the piece's own median and runs only in tests; a CLI that reports 39 of 110
  metrics; a TENSION target that no engine reads; integer truncation of `density`);
- 4 items from the review rounds (missing latency records; capability checks that use declared capabilities, not
  probes; whole-score edits inside locked sections; track names in tool results);
- 2 items from code verification (a key estimate that partly reads the declared chord map; a written grammar that
  covered 32 of 53 keywords).

Every item except one is now stated in the manuscript for the pinned build; the exception (item 17) concerns how
work not yet gated is cited, and no sentence depends on it. Engineering has since fixed 20 of items 1-23 on
the main branch (items 8 and 13 in part; items 6 and 12 in documentation, item 12 later also by a product route), and
items 24 and 25; items 16 and 17 need no code change (a cross-compiler signal and a citation rule), and item 1 is
stated rather than fixed because the album layer was merged after the pin (Appendix A). The fixes landed on 2026-12-03
and 2026-12-04 (UTC); Table A1 dates each by commit. No item changed an X1-X7 number: the experiments ran on the pinned build, and no X number depends on a
corrected statement. The audit is itself a finding about method. In a system paper whose components were first
described from design documents, 23 statements needed correction or scoping once the code was read, which is why
Section 3 labels every component with what was read, tested in the repository, tested here, or only observed.

### G.11 Exploratory provider observations: a catalogue of failure modes

The runs in this subsection are **exploratory**. They were not preregistered by this paper. Each used a single model
version, mostly **one run per cell**, and none is a matched comparison. None used the pinned build of X1-X7: the P1a
pilot's Claude arm ran on a build that includes a post-pin prompt fix (Appendix A), and the earlier engineering runs
used the builds of their time. We therefore report them as a catalogue of failure modes, not as rates. The counts
are in Appendix B (Table B1); the cells differ in model, settings, prompt version and build, so the counts must not
be read as Claude-vs-Qwen, plan-vs-notes or tools-vs-no-tools comparisons. The runs come from the P1a pilot (the
product's AI song flow on four briefs from the earlier lab EP pilot) and from earlier owner-approved engineering
runs (MG-286 real arms, MG-375 full-song windows, MG-607 connect plus one song each; total Claude spend about 62.24
USD).

1. **Plans refused by deterministic checks.** Invalid plans were refused after one repair turn rather than passed
   on. In P1a, two local-model plans were refused, one with seven duplicate-name errors and one that ran out of MIDI
   channels; compiler refusals occurred in two of the four MG-286 real arms (Claude direct 2, Qwen direct 13).
2. **Brief attributes lost between brief and plan.** In P1a, the plan prompt added a default `Tempo: 120 BPM` line
   when no structured tempo was given, and the model followed it over the tempo stated in the prose, so neither
   accepted local-model song used the briefed tempo. In MG-607, one song had 20 bars for a 60-second brief.
3. **Output cut off by reasoning.** Most local-model failures in MG-375 were output cut off by reasoning; reasoning
   was 95% of output tokens in the P1a local arm and 7,524 of 8,208 in the MG-607 local run.
4. **Tool use depends on settings.** Role tool calls ranged from 0 (Claude at effort low in MG-375; the local model in
   P1a and MG-607) to 520 in one MG-375 run, and in that run cost rose with tool use.
5. **A misleading diagnosis tool.** An exploratory MCP trial found the diagnosis tool misleading on 2 of 4 songs.

Tool observations can ground a model's reasoning in computed facts and reduce hallucinated claims, but this was
shown for search, a calculator (one fine-tuned model) and, by small or mixed margins, interpreters, not for note inspection (Yao et al. 2023; Gou et al. 2024; Schick et
al. 2023). Tool access by itself is not enough: in one preprint on long delegated document edits (52 domains, music
notation among them), four GPT models given generic file and Python tools damaged documents more than without tools,
and no tool checked the content (Laban et al. 2026); in one music-analysis preprint, five models followed a tool's
stated conclusion even when it was wrong and failed more often as the reasoning left to them grew (Rajesh et al.
2026). Musical diagnoses are untested, and validators err in both directions. Recorded action-observation traces
let failures like these be classified coarsely by inspection, although automated attribution to a specific step is
still unreliable (Cemri et al. 2025; Zhang et al. 2025). None of this tests whether tools help.

## Appendix H. Blocked and deferred arms

The analysis plan lists eight arms that this paper could not run. Five need provider calls or a product feature.
Three are deferred.

**Table H1.** Blocked and deferred arms.

| Arm | Status | What is needed to run it |
|---|---|---|
| RQ01: direct-notation LLM vs MGL plus engines vs engines only | Blocked (provider) | An owner-approved provider cap; matched briefs, model versions, token budgets and repair turns per arm; the existing direct-notes path (8-bar windows) as the comparison arm; brief adherence scored as in X2 but on free-form prose |
| RQ04: role agents vs a single generalist | Blocked (provider) | A cap; a budget-matched single agent following the same role partition, and uncoordinated-role baselines (published role gains were not budget-matched: Deng et al. 2024; Qian et al. 2024); coordination measured between generated parts (onset alignment against shuffled pairings; pitch-range overlap); ideally the coordinator running more than 9 of the 20 roles |
| RQ05: LLM tool-grounded diagnosis | Blocked (provider) | A cap; offline seeded faults (constructible now); three arms: no tools, precomputed facts, tool calls; scoring of supported vs unsupported diagnoses |
| RQ11: matched Claude vs Qwen | Blocked (provider and LM Studio time) | A cap and local compute time; pinned model versions (at the pin the connect step selected the newest Opus; main now has an optional pinned model and records the requested model when the served id differs (Appendix A)); one prompt contract with multiple prompt variants (Liang et al. 2023; Biderman et al. 2024); several runs per cell; recorded sampling parameters, weights checksum and runtime version, which the MG-286 records lack; results compare stated configurations (model, precision, runtime, hardware), not local against hosted execution, which needs the same open weights run both ways |
| RQ18: album-level shared plan | Not run | The pinned build had no album layer; one has since been merged on the main branch (Appendix A), so the offline arms (shared bible vs independent songs vs shuffled order) can run at 0 USD, off the pinned build. In that layer the album palette and harmonic signature are stored but never checked, and there is one fixed arc template, so the order profile is not user-chosen; a provider cap is needed only for an LLM-planned shared-plan arm; such arms could check album-level constraints, not perceived coherence, heard links or diversity |
| RQ09: persistence under crash injection | Deferred | A paper harness for crash injection and archive roundtrip beyond the existing repository tests, which we cite as tests, not as paper experiments |
| RQ10: network boundary | Deferred | A traffic-capture setup around the command line and MCP server, with canary payloads; even then, no privacy guarantee |
| RQ19: reference-overlap screening error rates | Deferred | A command-line or harness entry point to the core screening (a product change), synthetic positive and negative controls, a commonness-weighted baseline, adjudicated cases and a stated operating point, and lawful reference material; even then, the screen sees only user-chosen references |

In the existing logs, any comparison across these arms is confounded by model, settings, prompt version and run
count. We therefore report them only as exploratory observations (Section 5.11).

## Appendix I. Threats, limitations and claims in full

First-revision text (X1-X7); Sections 7-9 summarise it and add X8.

### I.1 Threats to validity

#### I.1.1 Construct validity

- **Metrics are proxies.** Every outcome in X3, X6 and X7 is a symbolic metric. MG-287 and X6 show that several of
  them fail construct checks, and two are gameable. Metrics capture selected constructs only (Yang and Lerch 2020;
  Lerch et al. 2025), and no metric was validated against listeners.
- **The analysis plan contained two construct errors.** We expected interval entropy to drop under pitch shuffle;
  it rises, as an entropy measure should. We also listed accent alignment, a rhythm metric, as one that should drop.
- **Circularity.** Chord context defines measurable pitch relations (Yeh et al. 2021; Choi et al. 2021). Separately,
  and as our own argument rather than a literature finding, measures such as chord-tone ratio and motif recurrence can
  rise because a plan or engine hard-codes them, not because the music has the property a listener would recognize.
  The system's own metrics were tested on the system's own output. Such checks are guards that need human-referenced
  bands; MidiGenesis's bands are self-calibrated, so they show consistency with the engine's output, not with human
  practice. No reference group from outside the system was tested (for example a
  random-pitch, random-onset floor, or plans written by other authors), so each X6 pass licenses only a narrow
  reading: chord-tone ratio falls when on-beat notes lose the chord membership the engines place; stepwise ratio
  falls when the melody's steps are scrambled into larger intervals; motif recurrence falls when recurring
  four-interval figures are destroyed; leap recovery falls when leaps are no longer answered by a contrary step; and
  phrase development falls when consecutive two-bar phrases stop being related. Leap recovery and phrase development
  failed the same test in MG-287. None of these passes says that a higher value marks better music.
- **Brief adherence was scored on stated attributes only** (tempo, key, metre, duration). Sections, requested chords
  and structure were in scope but were not scored in X2. The key was the project's declared key, not a key realised in
  the notes. The product's own adherence scorers (`promptAdherence`, `evaluateStructureAdherence`) are reachable only
  from test tools, and an accepted LLM plan's tempo and metre replace the brief's without a comparison. In the pinned
  build the product's own key estimate was not a clean note-only alternative: it multiplied
  the weight of the chord map's final root by 1.25, and per section it used the song's final chord (`estimateKey` in
  `src/analysis/analysis.cpp`; `evaluateStructureAdherence` in `src/analysis/structure_adherence.cpp`). A later
  notes-only option is listed in Appendix A; its accuracy is unmeasured, so the scored key remains the declared key.

#### I.1.2 Internal validity

- **X2 design flaw.** The brief's metre equals the preset's metre by construction (`exp/briefs.py`), and tempo and
  key reach the structured arm as flags, so only genre and duration could have separated the arms. Genre was not
  scored, and duration was not scored in the structured arm. The ceiling is a design artefact. Post hoc, the arms
  differ on genre (Section 5.2).
- **Post hoc analyses.** The genre, X3 level-map, X5 loss and X7 reference analyses were added after an adversarial
  review had seen the results. They are exploratory, and they correct interpretations rather than add claims.
- **X4 refusal codes.** The primary refusal rate counts exit-4 parameter errors, which the preregistered rule allows.
  The stricter exit-5/7 rate for invalid content is 24 of 80.
- **X4 fault substitution.** Dangling references could not be expressed, so we used unallocated and duplicate ids,
  and 56 of 80 invalid cases are out-of-range values. These are a narrower fault set than preregistered, and the
  stale and locked classes each exercise one comparison (Section 5.4).
- **X4 dependence.** Cases are sequential within 8 workspaces and exercise 12 fault types; they are enumerated
  checks, not independent samples from a fault distribution, so no refusal rate is estimated.
- **Unlogged runs.** X6 and X7 values come from 360 unlogged `analyze` runs with unchecked return codes (deviation 9).
- **X6 re-serialisation confound.** Perturbed pieces were re-serialised and the base was not, and no identity
  re-serialisation was run, so perturbation and serialisation effects are not separated (Section 5.6).
- **Analyzer limits.** The analyzer reads only the first lead track, and theme recurrence reads 0 for MGL songs.
  Metrics on multi-lead pieces may miss material.

#### I.1.3 External validity

- **One machine, one build, one compiler** (MSVC 19.51, recovered post hoc; deviation 18). X1 says nothing about other platforms; missing dependencies and
  environment drift are measured leading causes of failed re-execution (Trisovic et al. 2022; Samuel and Mietchen
  2024).
- **Offline path only.** No X1-X7 experiment called a language model, although the 20 MGL fixtures were written
  earlier by an LLM coding agent (Claude Code; Section 4.3). The product's LLM-planning path is covered by exploratory
  logs and by X8's offline replay of recorded plans (Section 5.8); no model is called.
- **Material.** The briefs sample 24 of 52 presets with template prose, but 19 of the 24 seed-1 prose projects used
  for X4-X7 are `progressive_trance`. The MGL fixtures were written by one LLM coding agent (Claude Code). Neither set
  represents real users' requests.
- **Small pools.** X7 used 10 candidates per brief.

#### I.1.4 Conclusion validity

- Several endpoints are descriptive with Wilson intervals and no test, as preregistered.
- X3 has only 6 strategies per parameter, so its Wilson intervals are wide (0.61-1.00). Its ρ ≥ 0.8 endpoint ignores
  magnitude: one drum strategy passes with a 2% change.
- X7's within-brief correlations rest on 10 candidates each (standard error about 0.33 per coefficient).
- Exploratory provider runs have one run per cell and cannot support inference.

### I.2 Limitations

1. **Single machine.** All runs used one Windows 11 machine, one MSVC build and Qt 6.11.1. The manifest does not
   record the compiler version; it was recovered post hoc from the build tree (MSVC 19.51.36260.0; deviation 18).
2. **Template briefs caused the X2 ceiling,** and the offline parser mapped 18 of the 23 non-default genre names to
   its default preset. A paraphrase or free-form follow-up would be exploratory and is not reported here.
3. **Metric construct issues.** Interval entropy and accent alignment were misclassified in the analysis plan.
   Accent alignment failed velocity invariance. Earlier, leap recovery and accent alignment were gameable.
4. **Gap fill not exposed.** The command line reports 39 of the 110 registered metrics, so `interval.gap_fill` (and 70
   others) could not be measured without an in-process harness, which this paper does not add.
5. **X4 scope.** Single process, sequential commands, one principal, command-line path only. No AI actor, no
   concurrent writers, crash recovery, studio or MCP path, no stale-but-non-conflicting edits, and no edits under
   locks that should have been accepted.
6. **No false-refusal measure.** We measured protection, not completion. SeraEdit's R1 manuscript reports measured
   false refusals (34 of 110 live-model tasks; 3 of 20 valid controls; not checked against the version of record), and IteraSong reports task completion; our lack of either is a
   gap, not a strength. That refused proposals leave accepted
   state unchanged follows from deferred-update designs (Kung and Robinson 1981; Bernstein et al. 1987); it says
   nothing about how often valid work is refused.
7. **Literature is mostly indirect.** The reasons for transactional edits (C07) and persistence (C09) rest on
   transaction, recovery and groupware literature by analogy. The network boundaries (C10) and the provider layer
   (C11) are design rationale, and persistence (C09) is designed, not measured. For role
   specialization (C04), the in-domain comparisons found are mixed and unmatched, and the one single-agent comparison is
   mixed on an automatic aesthetics predictor (the single agent beat ComposerX on all four axes but not CoComposer;
   Xing, Plaat and van Stein 2025); support
   for the reason that staged workflows make failures attributable to a stage or role is partial (people trace errors
   to a step; automated attribution is unreliable), and the reason is conceded.

8. **No human evaluation.** No listening, rating or usability data exist for this paper. Owner listening notes in
   lab files are excluded.
9. **Some counts come from an unpinned binary.** Strategies (292), genre presets (52) and MGL constructs (126) were
   re-taken from the pinned Release binary and match the earlier inventory. Metrics (110), mutation operators (66),
   crossover kinds (5), arrangement templates (108) and MCP tool contracts (70) have no listing command in the pinned
   build, whose tree has no MCP server executable; they come from a main-checkout binary with uncommitted edits. The
   MCP count (70 there vs 69 in the README) is unresolved.
10. **Single model versions.** All provider observations used one Claude version and one Qwen version. Hosted model
    versions cannot be pinned by the platform.
11. **The direct-notes path and 11 of the 20 roles are untested** in any experiment here.
12. **Incomplete X5 procedure.** The preregistered MIDI export and re-import roundtrip and the tempo and metre map
    comparisons were not run.
13. **No systems measurements** beyond command wall time (about 25 ms per logged command for X1-X3 and X5-X7; 132 s
    for 2,387 X4 requests). Project sizes, memory and build time were not measured.

### I.3 Claims this paper does not make

- **No better music, quality, coherence or creativity,** in absolute terms or against any system in Table 1. No
  listening test was run. No matched comparison with ComposerX, CoComposer, ByteComposer, Libretto, Text2Score,
  IteraSong, M6(GPT)3, SeraEdit, StruSpec or any other system in Table 1 was run. M6(GPT)3 reports a listening test
  against ComposerX; we have nothing comparable.
- **Not that a plan language beats direct LLM notes.** The RQ01 arm is blocked. X2 hit a ceiling and had no LLM arm.
  Published evidence for plan-then-execute (Text2Score, MuseCoco) concerns trained executors and other
  representations. In StruSpec, showing a correct structured contract before generation lowered first-attempt success
  (Ding 2026), so a typed intermediate language is not automatically a better generation interface.
- **Not that "compiles" or "validates" means correct.** In StruSpec, 81.03% of LLM-written programs compiled but only
  15.98% met every hard constraint (Ding 2026). MGL validation is an admission check, not evidence that a plan meets
  the request.
- **Not that roles help.** RQ04 is blocked, only 9 of 20 roles run, and the in-domain contrary result (CoComposer's
  Table 2) stands.
- **Not "first" anything:** not the first MCP music system (IteraSong and DAWZY predate us); not the first
  transactional, stale-checked or scope-protected music editing (SeraEdit, IteraSong); not the first design in which
  an LLM plans and a generator writes the notes, including non-neural generators (M6(GPT)3, ByteComposer, Text2Score);
  not the first in which an LLM writes music-language code that is rendered deterministically (StruSpec, Decomposer,
  Okuda and Jo); not the first local-model music agent (WeaveMuse); and not the first open multitrack LLM composer.
  Our statements are limited to the sixteen works in Section 2, and are worded "not found among the sixteen systems
  examined".
- **Not that tools improve outcomes.** Tool use ranged from 0 to 520 calls with settings, LLM tool-grounded diagnosis
  is blocked, and the diagnosis tool misled on 2 of 4 songs in an exploratory trial.
- **Not that metrics measure quality.** X6 and MG-287 are construct checks with failures. X7 shows that most
  candidates are non-dominated, not that Pareto selection picks better pieces, and not that the composite discards
  trade-offs more than a random ranking would.
- **Not cross-machine or LLM-level determinism.** X1 covers one build, one machine and fixed inputs.
- **Not a privacy guarantee.** There is no traffic capture; RQ10 is deferred.
- **Not edit safety beyond X4,** and not safety for AI-proposed edits. X4 covered single-process, sequential
  command-line edits from one principal, with the lock carried as a flag in the submitted score and no false-refusal
  measure. Persistent locks across actors are design only.
- **Not that the plan/engine separation causes any result.** No ablation tested it.
- **Not originality or legal non-infringement.** Similarity measures can flag near-literal overlap with stated
  references (Yin et al. 2022;
  Malandrino et al. 2022), at an error rate we did not measure; but see Velardo et al. (2016): melodic similarity has
  no agreed definition or shared ground truth, so a flag is not proof of copying. Screening exists in the core but
  was not tested here. Neither provenance records nor such a screen trace material a language model imports from its
  training data, and reference and licence labels are user declarations checked only for form. The app version is
  stored per workspace, not per revision.

### I.4 Future work (first revision)

1. Run the blocked provider arms (RQ01, RQ04, RQ05, RQ11) under an approved cap, with matched budgets, several runs
   per cell and pinned model versions.
2. Replace template briefs with paraphrased and free-form briefs, scoring sections and requested chords as well.
3. Add an in-process metric harness so all 110 metrics, including gap fill, can be measured; fix the interval-entropy
   direction (and accent alignment's assignment) in future preregistrations.
4. Extend X4 to concurrent writers, crash injection, the MCP and studio paths, and a false-refusal measure on
   realistic valid edits; add stale-but-non-conflicting edits, a commit that clears a lock and edits at once, a
   `lock_change` from a non-person actor, valid edits to unlocked tracks while others are locked, a randomised class
   order, and an AI actor.
5. Re-run X3 at the declared integer levels as a test fixed in a plan before the run, and report response magnitude, not only ρ.
6. Complete X5 with the MIDI export and re-import roundtrip, tempo and metre map comparisons, and categorised
   decompiler messages.
7. Add a null-perturbation control and graded degradations to X6, and environment perturbations (working directory,
   environment, thread count, second machine) to X1.
8. Run the deferred tests: traffic capture (RQ10), crash injection and archive roundtrip (RQ09), and reference-overlap
   screening error rates (RQ19).
9. Repeat X1 across machines and compilers.
10. Check the cited SeraEdit sections and numbers against the SoftwareX version of record, and the M6(GPT)3 plan
    schema and evaluation against its IEEE ICMEW version, once those are reachable; measure false refusals as SeraEdit
    does.

### I.5 Conclusion (first revision)

MidiGenesis is designed so that a language model writes a plan in a schema- and range-validated language, seeded engines write the notes, and every
change goes through one revisioned workspace. This paper tested the deterministic substrate of that design, offline,
at one pinned build on one machine, with no language model. On that path, X1 found byte-identical repetition (same machine and build) for
fixed inputs and seeds. X4 found that the command line refused every injected stale-token, locked-flag and invalid
whole-score edit and accepted one kind of valid edit, made before any lock existed. X5 found that MGL fixtures
roundtripped almost without loss, while engine-generated projects lost same-pitch overlapping notes, which the
decompiler drops with a counted warning. No ablation tested whether the plan/engine separation causes any of these
results. The same experiments also show limits. Our template briefs tied the arms on the scored attributes, partly
by design, and the offline parser mapped most genre names to one default preset (X2, post hoc). The density test
sampled only three
integer levels, and an energy parameter acted only as a few thresholds (X3). Several metrics failed or were
misassigned in construct checks (X6, MG-287). The composite score's top three kept non-dominated candidates at the
rate of a random ranking (X7). An earlier benchmark went against its own hypothesis (MG-286). An adversarial review
found several of these points after our first analysis; we report them as corrections.

The paper does not test the questions that matter most for an LLM-first composition tool: whether plans beat notes,
whether roles or tools help, and how models compare. Those arms are specified and
blocked. When they run, replay removes engine variance from those comparisons, because everything after the
model's output can be re-executed on the same build and machine. Pinning and
archiving a complete environment is expected to address a leading cause of
failed re-execution, though not data, path or nondeterminism failures (Trisovic et al. 2022; Pimentel et al. 2021; no cited study compares pinned with unpinned environments),
and available code, documented settings and recorded derivation trails make it possible for reviewers to inspect how
results were produced, which does not mean that they do (Pineau et al. 2021; Raji et al. 2020). LLM results remain
recorded but not shown to be reproducible; local Qwen repeatability is untested.

## Appendix J. Verification notes

This appendix holds the drafting metadata removed from the text: the draft status note, the argument-node tags that
mapped each passage to the claims C01-C20, and the verification and citation notes. Section numbers are those of
the first revision, whose text now sits in Appendices C-I (Appendix C rewritten per component).

### J.1 Draft status note (first revision header)

Status: RP-036 final-audit draft with integrated citations, revised after the adversarial review
(`adversarial-review.md`) and the second closest-work reading (`novelty-matrix.md`, 16 works), 2026-12-03; audit log in
`final-audit.md`. Not submitted. Every literature citation is author-year
and is taken only from the counted (independently verified) links of the matching reason in
`claim-evidence-matrix.csv`; "but see" marks contrary evidence from `counterarguments.md`. Sentences that rest on the
literature follow the revised reason wording in `evidence/literature/C01.json`..`evidence/literature/C20.json`.
Authors, affiliations, repository URL and the venue-required statement on AI assistance are left as placeholders.
(2026-12-09: superseded. The report is now internal RC1 exploratory research, not for submission; see the status
note at the top.)

### J.2 Argument-node tags by passage

| Passage (first-revision heading) | Now in | Argument nodes |
|---|---|---|
| 2.1 What the language model writes | Section 2; Appendix D.1 | C01; C03 |
| 2.2 Roles and multiple agents | Section 2; Appendix D.2 | C04, C06 |
| 2.4 Objective evaluation | Section 2; Appendix D.4 | C13 (open) |
| 3.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5) | Section 3.2; Appendix E.2 | C01; C01, C02, C15, C17 |
| 3.3 Procedural engines (implemented, tested-X1, tested-X3) | Section 3.3; Appendix E.3 | C03 |
| 3.4 Provider layer (implemented, tested-repo, observed) | Section 3.4; Appendix E.4 | C10, C11, C12 |
| 3.6 Song workspace (implemented, tested-repo, tested-X4) | Section 3.6; Appendix E.6 | C07, C09 |
| 3.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7) | Section 3.7; Appendix E.7 | C14; C13 (open) |
| 3.8 Reproduction and export (implemented, tested-repo, observed, tested-X1) | Section 3.8; Appendix E.8 | C08 |
| 5.1 X1: Determinism (RQ20, RQ01, RQ03) | Section 5.1; Appendix G.1 | C20 |
| 5.2 X2: Brief-constraint adherence, prose vs structured (RQ01, RQ17; offline path) | Section 5.2; Appendix G.2 | C01, C17 |
| 5.3 X3: Parameter control (RQ16, RQ03) | Section 5.3; Appendix G.3 | C03, C16 |
| 5.4 X4: Transactional edit safety (RQ07) | Section 5.4; Appendix G.4 | C07 |
| 5.5 X5: Roundtrip compile → decompile → compile (RQ08) | Section 5.5; Appendix G.5 | C08 |
| 5.6 X6: Metric behaviour under predeclared perturbations (RQ13) | Section 5.6; Appendix G.6 | C13 (open), C15 |
| 5.7 X7: Pareto vs a single score (RQ14) | Section 5.7; Appendix G.7 | C14 |
| 5.8 Earlier negative results | Section 5.10; Appendix G.9 | C06; C13 (open) |
| 5.9 Exploratory provider observations: a catalogue of failure modes | Section 5.11; Appendix G.11 | C05 |
| 6. Blocked | Section 6; Appendix H | C04; C11; C18; C19 |
| 7.1 Construct validity | Section 7; Appendix I.1 | C15, C13 (open) |
| 8. Limitations | Section 8; Appendix I.2 | C04, C07, C09, C10, C11 |
| 9. Claims | Section 9; Appendix I.3 | C01; C04; C05; C13 (open), C14; C20; C10; C07; C19 |
| 10. Conclusion | Section 10; Appendix I.5 | C20 |
| Appendix C.1 Plan language | C.1 | C01; C02, C15, C17 |
| Appendix C.2 Engines | C.2 | C03 |
| Appendix C.3 Provider layer | C.3 | C10; C12; C11 |
| Appendix C.4 Workspace | C.4 | C07; C09 |

### J.3 Verification and citation notes

- References (moved from the reference-list preamble in pass 3): literature entries come from `bibliography.bib`
  (generated from the verified evidence register). A literature citation in the text is used for a reason only where
  that work is a counted link, except where marked "but see" (contrary evidence) and except the sixteen compared
  systems of Section 2 and Table 1, which are cited as objects of comparison. Further exceptions: Allmendinger et
  al. (2022) is listed in `counterarguments.md` as contrary evidence to C14-R2, not a counted link, and is cited in
  Appendix G.7 for the point it supports; Hudak (2012) is cited in Section 2.6 as related work only (reviewed in
  `evidence/literature/review-round11-C03.json` as accurate but bearing on no C03 reason, not counted). Six works are cited only for the limit or qualification they set and are contrary evidence, not counted links (all
  listed in `counterarguments.md`): Atil et al. (2025) and Ouyang et al. (2025), C20-R1 contrary entries in
  `evidence/literature/C20.json` (Atil also C03-R4 and C11-R4; reviewed in `evidence/literature/review-round4-C20.json`, `evidence/literature/review-round5-C03.json`
  and `evidence/literature/review-round7-C11.json`), cited in Section 5.1 and Appendix G.1; Du et al. (2024), a C06-R3 contrary entry in
  `evidence/literature/C06.json`, removed as a C04-R3 link by red team RP-141 (`evidence/literature/C04.json`, `evidence/literature/review-round4-C04.json`), cited in
  Section 2.2 and Appendix D.2 as the reported gain that Huang et al. (2024) qualifies; Ibrahim et al. (2026), a C10-R4
  contrary entry in `evidence/literature/C10.json` (`evidence/literature/review-round12-C10.json`), cited in Appendices C.3 and E.4; Smyth et al. (2026)
  and W. Yang et al. (2026), C12-R4 contrary entries in `evidence/literature/C12.json` (`evidence/literature/review-round12-C12.json`), cited in Appendix
  C.3. Anders (2007), Keller and
  Morrison (2007) and Pachet and Roy (2001) are counted C03-R1 links (supports, indirect; `evidence/literature/C03.json`,
  `evidence/literature/review-round11-C03.json`); Herremans and Sörensen (2013) is the one direct C03-R1 link (supports the narrowed reason; accepted
  manuscript read). The compared systems' identifiers come from `novelty-matrix.md` and Allmendinger's
  from `counterarguments.md`; these are not in `bibliography.bib`. Provenance notes (which version was read, where venue
  details came from) are kept in `evidence/literature/*.json`, not in the reference entries. The 2021 ISMIR paper by S. Dai, Jin, Gomes and Dannenberg was removed from the list in
  pass 3 because no passage cites it.

- 2.2 Roles and multiple agents: bib: Khatua2026cooperbench (counted link C04-R4). Tran and Kiela (arxiv:2604.02460) and OneFlow (arxiv:2601.12307) are evidence/literature/C04.json C04-R1 contrary entries, not counted links, so uncited (RP-002 T060d).
- 5.8 Earlier negative results: verified at pin f30c9b8d (RP-002 T060f): coordinator.cpp:629-646 calls proposeRevisions once per session; DurableCritiqueLoop::run is called only from full_song_workflow.cpp:431, and runFullSongWorkflow only from tests (full_song_check, test_composer_journey, tests/tools/real_validation.cpp:1446); revision_specialist.cpp and localization.cpp identical to origin/main

### J.4 Pass-2 placement of X8

X8 (Section 5.8, Appendix G.8) bears on C01 (plans declare stated attributes; no comparison with direct notes), C08 (compile-decompile-compile on recorded plans), C17 (stated attributes copied into metadata, unchecked by the compiler) and C20 (recorded plans re-execute bitwise on two builds). The node files C01, C08, C17 and C20 record X8 as experiment entries without changing any verdict (C08: 181 of 183 plans roundtrip identical; 8 same-pitch overlaps dropped, none added).
