**Internal RC1 exploratory research. Not for submission.**

# MidiGenesis RC1: technical report (companion to the internal RC1 report)

**Status.** This is the companion to `manuscript.md` (the internal RC1 report) after the REV-16 split. It is internal
RC1 exploratory research. It was not submitted and not peer reviewed; every review was a simulated, AI-assisted pass.
One team worked on one Windows host, with no human participants. The planned blind session was not held, and no listening
result is reported. None is planned before the 400 USD study; a later one would be a private check and is not cited
(Section 7.4, Slot L). Everything from runs is exploratory and descriptive. The split moved the detail out of the manuscript into this report. The report now holds the full
related work, system details, design rationale, post-pin changes, method and results detail, blocked arms, threats,
limitations and claims in full, the simulated review record, reproducibility detail and verification notes. It is the
only copy of that moved text. The REV-16 split map (`docs/lab/research-review-audit/rev16-split-map.md`) assembled it
from the manuscript at commit 51932a979. It carries the fix-pass edits of commit 738e97a45. The split commit febaab8dd
removed the moved text from `manuscript.md`.

**Numbering.** Unprefixed section and table numbers refer to this report. Its tables carry a T prefix (Tables T1-T16), except Tables 7.2a and 7.2b. Source files under `src/`
are named as they stood at the commit a section gives (mostly `f30c9b8d` or the frozen `3190b5597`); many were moved to other folders later.
Tables T13-T15 were added after the first numbering and keep their numbers, so they do not follow the order of
appearance (T13 in Section 2.1, T14 and T15 in Section 6.8).
On 2026-12-24 the manuscript was shortened. "Old manuscript Section N" and "Table N of the old manuscript" refer to
`manuscript.md` as numbered at commit c2afc8fc9a, before that; each such reference names the section of this report
that keeps the old text word for word (Sections 1.8, 2.9, 5.6, 6.12, 7.11, 9.10 and 12.4, with the old limitation lists
in Sections 9.8 and 9.9 and old Table 11 in Section 5.2a). "Limitation N of Section 9.8" is item N of the old
manuscript's list of limitations. Literature is cited author-year
against the list in Section 13, which is a copy of the reference list of `manuscript.md`. "Rulings §N" is section N of the research rulings file named in
Section 7.11 (old manuscript Section 6.1), at the commit given there.

**Reading guide.** This report holds two bodies of evidence. (1) The first-revision offline audit, X1-X8, run on the
pinned build `f30c9b8d` on 2026-12-03 and 2026-12-04 (UTC): Sections 2-6 and 8-10, except Section 9.2a. No language model was called;
X8 replays recorded plans. (2) The RC1 exploratory runs on the frozen build `3190b5597`: Section 7, Section 9.2a
and Section 11. Section 1 (related work) and Section 12 (verification notes) serve both. Read the manuscript
first; this report holds the detail.

**Terminology.** Rounds were the project's former planning batches; work is now tracked in one living backlog.

**Glossary of internal identifiers.**
- MG-NNN: an engineering feature id in the project ledger; RP-NNN and R6-NNN: research ids (R6-242 is the Paper v2
  claim-table item, built as MG-820); EP-NN: an engineering proposal of the P1 pilot record (`docs/lab/p1/RESULTS.md`).
- REV-N: item N of the advisory research review of 2026-12-07 (`docs/lab/research-review.md`); files `docs/lab/research-review-audit/revNN-*.md`, status in
  `rev-status-2026-12-09.md` there.
- 10A.N-M: item M of section 10A.N of the steering document's full-text audit list (status in
  `rev-status-2026-12-09.md`, Section 9).
- OD-R8-N: owner decision N of the engineering master plan.
- Cnn and Cnn-Rk: claim nn of the twenty claims C01-C20, and its reason k. A reason is one of the four supporting
  propositions of a claim; an argument node is the recorded wording of a claim or reason; a counted link is a
  literature work that passed the link review (Section 10).
- O-, M-, RL- and G- rules: the outcome, modifier, round-level and grade rules of `docs/lab/paper/v2/decision-rules.md`.
- X1-X8: the first-revision experiments (Sections 5-6); En: an RC1 entry of `docs/lab/paper/experiments.md`.
- P1a: the earlier pilot P1 (`docs/lab/p1`), not the P1 production lane of Section 7.4, whose first part is written P1-a there.
- bin-root: the folder of frozen RC1 binaries listed in manifest `cddd8b152` (Section 11).
- Track A, A-L1..A-L3, A-ind: legs of the planned RC1 reproduction (Section 11).
- XC-NN: a step of the RC1 closeout checklist.
- MDE: minimum detectable effect. ITT: intention to treat (a failed cell counts as not adherent). PP: per protocol
  (realised cells only). AUC: area under the ROC curve. ICC: intraclass correlation.

---

## 1. Related work in full

This section keeps the full closest-work comparison that Section 1.8 (old manuscript Section 2) condenses.

We compared MidiGenesis with sixteen systems. Seven were the closest works we started from. Four (IteraSong,
Text2Score, WeaveMuse, DAWZY) were added during the first comparison because they are close on the editing, planning,
local-model or tool-use side. Five were added after an adversarial review of our first draft: M6(GPT)3 and MusicAgent,
which the review flagged, and StruSpec, Decomposer and Okuda and Jo, found by an arXiv and OpenAlex search
(2026-12-03) for work in which an LLM writes code in a music or live-coding language. We read fifteen of the sixteen in
full text (main body; some appendices were not read). The sixteenth, SeraEdit (Gao 2026), we read from the author's deposit on Zenodo
(doi:10.5281/zenodo.23117392): the R1 manuscript and the source code. That manuscript is a preparation-stage snapshot,
**not the published version of record**, which we could not reach. Its abstract matches the published abstract word for
word, but section wording and numbers may differ from the journal text. Statements about SeraEdit below cite the R1
manuscript or its code. No matched comparison with any of these systems was run.

### 1.1 What the language model writes

**Notes directly.** ComposerX (Deng et al. 2024) has role agents write ABC notation. ABC is parsed but not compiled
from a plan. CoComposer (Xing, Plaat and van Stein 2025) also has role agents write ABC directly. ChatMusician
(Yuan et al. 2024) is a fine-tuned LLaMA2-7B that writes ABC. Libretto (Xu 2026) defines an LLM-native note grammar
(bar blocks, chord labels, pitch at onset slot with duration). The grammar renders to MIDI by direct encoding, so the
notes still come from the model. In all of these, converting the LLM's text to MIDI is deterministic. What differs
from MidiGenesis is that no generative engine adds notes the LLM did not write.

How well general-purpose LLMs meet explicit constraints when they write notes directly has now been measured. All
three works below are preprints. On MusicConstraintBench, Llama-3.1-70B writing ABC satisfied every constraint on 0.630
of single-constraint items, but on 0.044 of four-constraint items. Each count pools a different item suite (354 to 700
items), so this is not a controlled stacking effect. The same model wrote a parseable score for 0.970 of mixed items,
but satisfied all their constraints on only about 0.38 (Liu and Tang 2026, Sec 5.2). Across families, zero-shot general LLMs did
far worse on metre and length than the two strongest did on key. The metre family checks the requested time signature
and every bar's duration; on it, these models scored at most 0.248. On length they scored at most 0.281. The key check accepts the
relative major or minor; the two strongest scored 0.719 and 0.767 on it (Table 23). A 4B model trained on the benchmark's
deterministic verifiers, with no plan layer, reached 0.580 all-satisfied over all items (Liu and Tang 2026, Table 2). An 8B
instruction model editing a persistent ABC score was admissible to an operation checker in 29.37% of 1,750 attempts,
partly through format failures (Fernandes et al. 2026). One pipeline compiles the brief to a structured specification,
plans, assigns pitch content symbolically and verifies. On 40 twelve-tone briefs with four paired models, it raised
schedule-relaxed constraint-checked delivery from 13.3% to 48.1% of 480 runs against raw one-shot LLM writing (7.9% to
35.4% on the stricter blueprint check). It makes many more calls, about 157x the tokens, and its components are not
isolated (C. Dai et al. 2026).

**Code in a music language.** StruSpec (Ding 2026, a preprint) has LLMs write Strudel live-coding programs. A bounded,
deterministic subset is executed by the pinned official runtime and checked against typed contracts, with
counterexample-guided repair. Decomposer (Kim et al. 2026) has frontier LLMs and fine-tuned open Qwen3 models write
Strudel programs. A deterministic headless runtime renders them to MIDI. Random modifiers are forbidden, to keep
rendering deterministic. Okuda and Jo (2023) had GPT models write TidalCycles code: a fine-tuned GPT-3 wrote it, and
ChatGPT then modified it during live performance. A validated code language between the LLM and the rendered notes is
therefore not new. StruSpec admits only a bounded, deterministic Strudel subset and checks it against typed contracts.
But in these works the program's expressions denote the notes and their repetitions. So the LLM still writes the
patterns that become notes. StruSpec also shows that admission is not correctness. Of 4,000 generations from four
models, 81.03% compiled, but only 15.98% met every hard constraint. Showing the correct contract before generation
lowered first-attempt success (23.17% without it, 18.67% with it).

**A plan or attributes, executed by another stage.** M6(GPT)3 (Poćwiardowski et al. 2025) is the closest of the
sixteen on the plan side; IteraSong is the closest on the tool side (below). In M6(GPT)3, an LLM writes a JSON song template (sections, tempo, metre,
scales, tracks with instruments, chord progressions, repeats, valence-arousal points). The user can have the LLM revise
it. A genetic algorithm, Markov chains and rules then expand the template into a multi-minute, multitrack MIDI song.
They write its melody, bass, motif, chord and drum tracks. Its engines are randomised, and no seed or replay test is
reported. This is the same architecture class as an MGL plan compiled by engines. Its listening test used hand-picked
pieces and 23 listeners, with no significance test. Among the works read, it is the only comparison we found of an LLM
plan plus a training-free realiser against LLM-only output. So whether such realisers complement an LLM planner
stays open. ByteComposer (Liang et al. 2024), MuseCoco (Lu et al. 2023) and Text2Score (Bhandari et al. 2026) hand a
plan or attributes to a later stage, a trained generator in each, though for ByteComposer not only one: an expert LLM
chooses musical attributes, and the generator is GPT-4 writing ABC or a trained TunesFormer-Plus sampler. MuseCoco maps text to attributes with a fine-tuned BERT
classifier, not a generative LLM, and a trained transformer samples the notes. Text2Score has an LLM write a structured
bar-wise plan (instruments, range, density, tempo, metre, key, pitch-class harmony, dynamics). A trained decoder with a
plan encoder generates ABC. Text2Score also tests open-weight planners. It reports a matched comparison of its
plan-then-execute approach against direct LLM composition (ComposerX re-run with a newer model). The comparison favours
the plan route, mainly on validity, bar bookkeeping and instrument match (83.15% against 55.07% on valid files).
ComposerX produced valid output for only half of the prompts. But on its valid outputs it matched the requested key and
time signature every time. It matched the key significantly more often than the plan route did. The mechanism behind
the plan route's advantage is not isolated. Any general statement that plans beat direct notes is therefore
Text2Score's result, not ours. It is about trained executors, and mainly about validity, bar bookkeeping and instrument
match.

**Tool calls.** IteraSong (Lu et al. 2026) is the closest of the sixteen on the tool side. A single LLM agent (hosted Qwen-Max)
calls MCP editing primitives at global, track, section and bar or note level on a persistent multitrack project. A
rule-based pop generator produces drafts and generative edits. WeaveMuse (Karystinaios 2025) has a manager agent route
tool graphs to neural generators. MusicAgent (Yu et al. 2023) has an LLM task planner decompose a request into
subtasks and select music tools, mostly trained neural models. DAWZY (Elkins et al. 2025) generates Lua scripts and MCP
calls for a digital audio workstation, mainly for audio, effects and track operations.

**Edits.** SeraEdit (Gao 2026) has an LLM write JSON patch operations on an existing MusicXML score. Deterministic
operations apply them. Its code also has a small composition path: an LLM fills a schema-constrained JSON plan, and a
seeded local realizer writes pitches for existing notes of a selection. The R1 manuscript only mentions an LLM-refined
high-level plan (its §2.2). MusiChat (Liao, Liao and Zhang 2026, preprint; related work, not counted among the
sixteen) routes conversational edit requests to a deterministic symbolic engine. Requested feature edits were applied
in 61 of 64 single-turn and 36 of 36 multi-turn cases. Three realisers did not differ in a 35-listener rating.

In MidiGenesis the LLM writes a plan in a schema- and range-validated language. The plan has sections, arrangement,
engine choices and optional explicit theme notes. Seeded engines compile that plan. Relative to M6(GPT)3, the
difference is a schema- and range-validated language and seeded, replayable engines, not the plan-plus-engines idea.
Relative to the Strudel and TidalCycles works, the difference is that the plan level leaves the notes to generative
engines. A direct-notes path also exists in the product, but this paper does not compare the two (Section 9.10 (old manuscript Section
10.1)).

**Outside music.** LLM-written formal artefacts run by a deterministic program are established. PAL has the model write
a program that an interpreter runs (Gao et al. 2023b). In PlanCompiler, a model writes a typed plan that is checked and compiled into code; 278 of 300 data tasks succeeded, against 202 and 187 when two other models wrote the code directly, but 13 of the 22 failures had passed validation (Harikumar 2026, single-author preprint, tasks built around its own parts list). Logic-LM translates problems for a symbolic solver, and
translation is the weak step: GPT-4 formulations were executable for 79.9% of FOLIO and 32.6% of AR-LSAT problems (Pan
et al. 2023). Grammar-constrained decoding prevents malformed output at decoding time (Geng et al. 2023); we did not
compare it. The LLM-Modulo position argues against one-way translator-plus-solver pipelines and for external critics
in a loop (Kambhampati et al. 2024). MidiGenesis is a music instance of the translate-then-execute pattern. What differs
among the sixteen systems compared is the instance and its audit, not the pattern.

### 1.2 Roles and multiple agents

ComposerX, CoComposer and WeaveMuse use several role or specialist agents. ByteComposer uses staged modules rather
than peer roles, MusicAgent one LLM in planner and selector steps, and Okuda and Jo two models in a loop. The evidence
on benefit is mixed. CoComposer's own comparison is in its Table 2 (Xing, Plaat and van Stein 2025). There a single
GPT-4o agent scored above ComposerX on all four axes of an automatic audio-aesthetics predictor. It scored close to
CoComposer on three of them. On production complexity, CoComposer reports an advantage over the single agent. In
Text2Score's comparison, ComposerX's multi-agent output was valid for only half of the prompts. In the wider
literature, role prompts partition a task into subproblems, and one agent can follow the same partition. That evidence
comes from code and symbolic-music agents, and it is not budget-matched. Roles come bundled with extra calls, review
loops or demonstrations (Deng et al. 2024; Qian et al. 2024; Dong et al. 2024). At the same workload, two coding agents
that split the work between them succeeded less often than one agent doing all of it, for every model tested (Khatua
et al. 2026). Holding agents, call budget and evaluator fixed, removing role instructions did not lower first-pass
accuracy. A reviewer role that withheld approval reduced recovery (Yang et al. 2026a, preprint, exploratory). An
audit of nine multi-agent studies found a mean difference of -0.042 against sampled or budget-matched baselines
(Sajjadi Mohammadabadi 2026, preprint). One study points the other way. With the same tools, seven specialised
agents scored higher than one agent for each of three Claude models when turning bills into XML (0.948 against 0.872,
0.954 against 0.922, 0.946 against 0.910). The split version also had more written steps, stored state and shorter
contexts, each setting ran once, and cost was not recorded (Bansal, Jindal and Wang 2026).

A separate critic exposes errors mainly when it brings information or capability the generator lacks (Olausson et
al. 2024; Stechly et al. 2025). In Stechly et al. a sound verifier plus resampling, not critique content, carried the
gain. Du et al. (2024) report that multi-agent debate raised accuracy above single-agent reflection, rising with up to
four rounds, at several times the calls. But see Huang et al. (2024). There, multi-agent debate did worse than
self-consistency with an equal number of responses. One preprint points the other way: on logic puzzles, debate raised the share whose majority vote was fully right from 17 to 69% with four players and from 3 to 36% with eight, but it was not compared with more votes at equal cost, and a stronger model could break ties (Wu, Li and Li 2025). So reported multi-agent gains may come from larger inference
budgets. One reason for roles is that explicit staged workflows make failures attributable to a stage or role. Support
for it is partial. People traced errors to a step in chained or part-by-part tools (Wu, Terry and Cai 2022; Louie et
al. 2020). But in one study automated attribution found the decisive step in only 14.2% of failure logs (Zhang et al. 2025a). So we
conceded this reason. Our own records show failures by cause, not by role: 334 failed tool-loop cells were coded, and a
second coder agreed on the cause in 22 of 22 codable sample cells and on the causing step in 16 of 22
(`rules/RP-723-rules.md#rp-242`, rule 16). Repeated offline, all 304 cells with saved answers failed again. They had to, because the saved answers fill the limit or hold the error. What tests the repeat is the other endings: 606 of 609 came out as recorded. Of the 222 that
checked a draft and then hit the request limit, answering at the coded step with an earlier or the current draft cured
28 (14 under the narrower planned correction); in 148 the checker accepted no draft (exploratory;
`research-review-audit/rp342-replay-from-cause.md`). So a coded step says where to start a replay, not what caused the failure. MidiGenesis has 20 role profiles, but only 9 run in its AI song flow. We did not test roles
against a single agent (Section 9.10 (old manuscript Section 10.1)). We claim role partitioning only as an organisational device.

### 1.3 Edits, transactions, safety and co-creation

IteraSong commits edits as revisions, validates targets and arguments before mutation, leaves state unchanged on
failure, and supports undo, redo and rollback. It reports 40 of 40 safe rejections and 200 of 200 state-consistency
checks over 20 ten-turn sessions. It does not describe locks or a stale-base check. DAWZY uses atomic scripts with
undo and refreshes state before mutation. It does not describe locks or revision checks either.

SeraEdit covers the stale case, which our first draft left open. Each patch is bound to the score and to a SHA-256
fingerprint of its canonical source. A mismatch is refused before any change. Each patch also declares a target scope
and a protected scope. Protected content is compared event by event after a preview, and any difference rolls back the
whole patch. Commits are atomic, with rollback, undo and redo by revision, and user review before apply. The R1
manuscript reports a constructed-error study over 9 fault families and 20 scores. All 180 invalid patches were
rejected (after one detector fix), including 20 of 20 stale-source and 20 of 20 protected-scope patches (R1 manuscript Section 3.2 and the deposit's detection report). But 3 of 20
valid controls were also rejected, because grace-note dynamics changed in the MusicXML round trip. The R1 manuscript also reports a run with one live model on development tasks.
None of the 73 scores the full SeraEdit pipeline produced had a measured non-target change. But the pipeline
erroneously refused 34 of 110 executable tasks. It completed 63 of 110 tasks, against 72 when the model rewrote the whole score, and the author claims no gain in editing success. The counts of all invalid patches, valid controls, changed scores, refused and completed tasks are also in the published abstract;
the fault families and the stale and protected cases are from the R1 manuscript and have not been checked against the published article. SeraEdit therefore measures the trade-off between protection and completion. X4 has no
false-refusal or completion measure (Section 9.8 (old manuscript Section 8.2), limitation 5). RC1 entry E06 later measured one narrow case: 0 of 300 allowed one-note edits beside a region lock were refused (Section 7.1). SeraEdit's protected scopes are declared
per patch; we found no persistent lock state in its code. Like X4, its stale check has no stale-but-non-conflicting
case. StruSpec's repair loop has a related guard: a repair is accepted only if every previously satisfied obligation
stays satisfied.

Outside music, RevGuard (Chen et al. 2026, preprint) binds LLM edits of LaTeX repositories to versions and scopes. Its
version-bound scoped contracts committed none of the injected out-of-scope and preservation faults. Unguarded patching
committed 132 and 120 of them. Whole-file replacement, the closest analogue of our whole-score commit, completed 8 of
179 tasks. The mechanisms are standard. RevGuard measures them for LLM edits with injected faults. X4 measures neither
completion nor model-made faults.

**Human-AI co-creation.** People steer generation in parts and stages. In Cococo, novices built pieces voice by voice.
They rated steering tools above a conventional infill interface for expressing creative goals (Louie et al. 2020). AI
Song Contest teams abandoned one end-to-end model for smaller models aligned with song parts (Huang et al. 2020).
Chaining LLM steps made outcomes more transparent and controllable for users (Wu, Terry and Cai 2022). Creative
practitioners kept versions as a palette of alternatives rather than one main line (Sterman, Nicholas and Paulos 2022).
MidiGenesis's plans, locks and branches are meant to serve such practice. None of these effects was tested with people
here.

### 1.4 Objective evaluation

Seven of the sixteen systems report listening tests or expert ratings: ComposerX, ByteComposer, MuseCoco, ChatMusician, Text2Score,
DAWZY and M6(GPT)3 (23 listeners comparing it with ComposerX and another model, and rating how well five songs fit their descriptions). Several also report objective
measures. ByteComposer reports error rates. ChatMusician reports parse success and structure proxies. Text2Score labels
its playability and readability metrics as diagnostic proxies. M6(GPT)3 reports MusPy statistics. CoComposer uses an
automatic audio-aesthetics predictor. Decomposer reports onset and instrument F1 and an LLM-judged readability rubric.
StruSpec reports typed constraint checks over 4,000 generations and validates its checker itself (runtime
differential, metamorphic relations and blind review). Libretto uses 29 corpus-percentile structural axes, calibrated
gates, a copy-risk check and a revise loop, and it checks its axes for redundancy and genre signal. None of the sixteen,
Libretto and StruSpec included, reports invariance, known-groups or gaming tests of symbolic metrics meant as quality
diagnostics. Such checks
are standard construct-validity practice. So our X6 and MG-287 tests are a methodological difference, not a new method.
They test the system's own metrics, which capture selected constructs only (Yang and Lerch 2020; Lerch et al. 2025).
SeraEdit reports constructed-error detection, false refusals and a same-reviewer task review. IteraSong reports
functional task success and no perceptual evaluation. Okuda and Jo give a qualitative performance report. WeaveMuse and
MusicAgent report no evaluation.

### 1.5 Local models and availability

WeaveMuse runs local quantized models. ChatMusician is an open 7B model. ByteComposer uses a LLaMA2-70B variant.
Text2Score tests open-weight planners. Decomposer fine-tunes open Qwen3 models. SeraEdit states that local processing
supports offline use, with optional remote models; no local LLM is described. M6(GPT)3, MusicAgent and Okuda and Jo
use hosted models. StruSpec names four frontier model profiles (DeepSeek V4 Pro, GLM-5.2, GPT-5.6-terra and Claude
Sonnet 4.6) and describes no local deployment. Table T1 shows which use open, local or hosted models. Most release code,
though several repositories have no licence file. MidiGenesis is offline by default, by design and in repository tests
(no traffic was captured; Section 2.9 (old manuscript Section 3.4)). It can use a local Qwen model through LM Studio on the loopback
interface. It is MIT-licensed.

### 1.6 Pre-LLM formalisms and works not compared

NotaGen, MIDI-LLM, Text2midi and MetaScore are trained end-to-end generators and are further from our design. The
music-language search also found works we could read only as abstract or title, or that use no LLM: a live-coding
companion in which an agent writes Strudel layers (abstract only), a closed-access evolutionary live-coding system,
a chat model that replies in ABC or chord symbols for clips (abstract only; notation-level), reinforcement-learning
agents that write TidalCycles mini-notation (no LLM), and a Max/MSP programming demo (title only). They are listed in
our novelty matrix and are not counted among the sixteen. We found no work in which an LLM writes music21, LilyPond,
Csound, ChucK, Faust or SuperCollider code as its composition output. Absence from two indexes is not proof of absence.

Rule-based and procedural algorithmic composition is decades old. Composition knowledge has long been formalised as
rules and constraints over musical symbols, increasingly in constraint-satisfaction formalisms. Systems have imposed
cadences, recurrent patterns and form as hard constraints (Fernández and Vico 2013; Herremans et al. 2017). But see
Hadjeres et al. (2017). They report, about an earlier rule-based chorale system (Ebcioğlu's), the effort such rule
bases take and their limited stylistic fidelity. This contrary evidence is second-hand.

Three pre-LLM works state the property and its limits. In Strasheela every solution of a musical constraint problem is
consistent with all its rules. The price is formalising the theory in full (Anders 2007). Constraint solvers satisfy
textbook harmony rules in every solution. Yet rule compliance is only syntactic, and entering the rules is hard (Pachet
and Roy 2001). That survey also describes harmonisers that first compute a harmonisation plan and then realise the
chords with a simple constraint system. This is a plan-then-realise pattern. Impro-Visor realises jazz lines from a
hand-weighted grammar. Their length in beats and approach-tone resolution hold by construction, while range and
interval limits are soft. Quality was judged informally (Keller and Morrison 2007). Embedded music languages such as
Euterpea also give music a typed representation with algebraic laws (Hudak 2012).

Typed and declarative composition languages, grammars and constraint systems that drive generative engines therefore
predate LLMs. MGL is not new as a typed composition language of that kind, nor is plan-then-realise new. What remains
different is narrow, relative to that work, to the other works read and to the sixteen systems above (Table 1 of the old manuscript (Section 1.8)). A general-purpose LLM is the intended author of a plan in a schema- and range-validated language. The plan's
notes come from seeded engines that the LLM does not control note by note. The realisation can be replayed. No pre-LLM
language was compared with MGL experimentally. Such a comparison needs a verified reading of those works.

### 1.7 Full comparison table (Table T1)

Table T1 condenses the comparison. "Level of the LLM output" is *notation* (the LLM writes every note), *pattern code*
(a music-language program whose expressions denote the notes), *plan* (parameters or directives; an engine writes notes
the LLM did not write), *edits* or *tool calls*. "Who writes the notes" separates deterministic transcription or
interpretation of the LLM's text from a generative engine that adds notes. The third column records whether that
generative step is seeded and whether a replay test is reported. For notation and pattern code the conversion is
deterministic by construction ("n/a").

**Table T1.** Closest-work comparison, full version. Table 1 of the old manuscript (Section 1.8) (Section 1.8 (old manuscript Section 2)) is the condensed
version. The rows come from our novelty matrix, which gives the evidence locations.

| System | Level of the LLM output | Who writes the notes | Seeded; replay tested | Roles | Tool use | Edit transactions / locks | Evaluation | Local model |
|---|---|---|---|---|---|---|---|---|
| MidiGenesis | Plan in a schema- and range-validated language (MGL), may carry explicit theme notes; a direct-notes path also exists | Non-neural seeded engines | Seeded; byte-identical replay tested on research-authored MGL (X1) and on 183 recorded LLM-written plans (X8) | 20 profiles, 9 run | Curated propose-only per role; MCP | Revisions, persistent locks, stale refusal (design). Tested: CLI refusal of stale-token, lock-flag and invalid whole-score edits, one principal, no AI actor, no false-refusal measure (X4) | Objective only; no listening | Optional (Qwen via LM Studio) |
| ComposerX | Notation (ABC) | The LLM | n/a | Yes | None | None | Objective + listening | No |
| ByteComposer | Attributes + notation (ABC) | The LLM, or a trained sampler | Sampling; no replay test | Staged modules | Evaluation tools | Memory tree, no transactions | Objective + expert ratings | Open-weight 70B |
| CoComposer | Notation (ABC) | The LLM | n/a | Yes | None | None | Audio-aesthetics predictor | No |
| Libretto | Notation (note grammar) | The LLM (direct encoding) | n/a | Single agent | Revise loop with retrieval | Best candidate, no transactions | 29 axes, gates; no listening | No |
| SeraEdit (R1 manuscript and code) | Edits (JSON patches on MusicXML); plan path in code only | The LLM, applied by deterministic operations | Rule path repeats identically; no repeat test of the LLM path | Not described | Not described | Yes: source-fingerprint (stale) refusal, per-patch protected scopes, rollback; no persistent locks found | Constructed errors; false refusals measured | Offline local processing; no local LLM |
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

### 1.8 The main paper's Section 2 as written before 24 December 2026

Copied word for word from the main paper on 2026-12-24, before the main paper's section was shortened. Unprefixed section, slot, table, item and limitation numbers in it are those of the main paper at commit c2afc8fc9a.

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

## 2. System details at the pinned build

This section keeps the first revision's fuller system text, with code locations; Section 2.9 (old manuscript Section 3) summarises it.

### 2.1 Provenance of counts, repository gate and architecture

The last full repository gate at a known commit ran on `8e738030`, the parent of the pin, with a clean tree. The
Release suite passed 1,059 of 1,059 tests, and the core-only suite passed 468 of 468. The pin is the record commit
that follows that gate. The strategy, genre-preset and MGL-construct counts in this section were taken from the pinned
Release binary (`midigenesis.exe`, sha256 `d5590d71...`; commands `strategies`, `presets` and `mgl coverage`). They
equal the earlier inventory values. The pinned build has no command that lists metrics, mutation operators, crossover
kinds, arrangement templates or MCP tools. The paper build tree contains no MCP server executable. Those counts come
from the baseline inventory (MCP `metrics.catalog` and `tools/list` over stdio, and `midigenesis_mcp
--print-catalog`). The inventory was taken on a main-checkout Release binary with uncommitted engineering edits. Its
counts are marked as such below (Section 9.8 (old manuscript Section 8.2), limitation 8).

The core library is free of Qt and of networking by design (an architecture decision record). It holds the plan
language, engines, analysis, evolution and export. A separate service layer holds provider transport. The two MCP tool
servers run as their own processes. The workspace command line, the workspace MCP server (`midigenesis_ws_mcp`), and the desktop studio when a workspace is open, act on one durable song workspace,
which is then the single authority for the score. The `midigenesis` command line works on project files, and the other MCP server (`midigenesis_mcp`) on read-only copies in memory.

The AI song flow has these steps:
1. A brief (prose, optionally with structured fields) is turned into plan-prompt text.
2. The selected provider writes an MGL plan.
3. The plan is validated. If validation fails, the model gets one repair turn. If the plan is still invalid, it is
   refused. There is no silent offline fallback.
4. Seeded engines compile the plan to a multitrack project.
5. Role tasks may propose changes, which are staged as proposals.
6. Accepted changes are committed to the workspace as new revisions.

Table T13 gives the unit that crosses each boundary of this flow, from brief to evidence record. Figure 2 of the old manuscript (Section 5.6)
draws the same chain. The rows are condensed from `docs/lab/research-review-audit/rev16-pipeline-diagram.md`,
section 3, rows 1-9 (REV-16, 2026-12-09). That file also has the diagram (its section 2) and the evidence file per
row. Code locations are at the pin `f30c9b8d`; many of these files changed later on main. Harness lines (`exp/x8_run.py`,
row 9) are at `f35e7e9c5`, the version whose sha256 (CRLF bytes) equals the script hash `d666df97...` in the run's
manifest (`exp/x8-results.json:2930`). The script changed four times after the X8 results were committed on 2026-12-03
(826ebb787): `1dd8a5a2c` (prompts path), `d2ffc2471` and `7dbbb02ed` (a comment), and `4fdf5fee3` (RP-185: earlier
logs renamed instead of deleted, compiled songs kept). None of these changes the measures, but the current file's line
numbers are not those of the run. Status: *construction*
holds by the code's design, *measured* means an experiment counted it, *hypothesis* means it was not tested.

**Table T13.** Units at each pipeline boundary at the pinned build (`f30c9b8d`).

| Stage | Input unit | Output unit | Failure classes | Counting unit | Status |
|---|---|---|---|---|---|
| 1. Brief | Prose prompt; optional genre, mood, key (text, at most 64 bytes), target seconds, instruments, constraints; tempo in integer BPM (default 120) and metre (default 4/4) are always written into the request text (`plan_editing.h:35, 45-54`; `plan_editing.cpp:438-439`) | Studio: one request text (`planBriefText`, `plan_editing.cpp:427`). Offline: a `ConstraintSet` (`ai.h:84-97`) | Unrecognised genre: default preset `progressive_trance`, no notice (`ai.cpp:361`). Tempo conflicts kept as flags, not refused (`ai.cpp:347-354`) | Brief (X2: 24 briefs x seeds 1-3) | measured for the offline parser (X2); prose fidelity of the studio path is a hypothesis |
| 2. Provider | `StructuredRequest`: model id, system text, user turns, max tokens: the caller's limit; the studio passes the provider's derived output limit (`src/gui/ai_connection.cpp:350-352`, MG-588), and 4,096 applies only when the caller passes 0 (`llm_song_plan.cpp:159`, `llm_song_plan.h:50`); struct at `provider.h:58-65` | `StructuredResponse`: text, stop reason, token usage with a `reported` flag, failure (`provider.h:72-81, 104-117`) | 21 failure kinds (`provider.h:83-88`). Refusal and truncation end as `provider_failed`; none is repaired or resent (`llm_song_plan.cpp:344-356`) | Request (sha256 of the canonical request, `llm_song_plan.cpp:170-184`) | construction (tested-repo); no X1-X8 experiment calls a model |
| 3. Plan text | Reply text, at most 64 KiB (`llm_song_plan.h:46`; `llm_song_plan.cpp:217-220`) | MGL text: the first fenced block that starts with `MGL`, else from the first `MGL ` line (`llm_song_plan.cpp:186-213`) | `plan.llm.too_large`, `plan.llm.empty`, `plan.llm.no_mgl` (`llm_song_plan.cpp:217-229`) | Plan (one per X8 cell; 229 cells, 183 with a plan; Table T14) | construction |
| 4. Validation | MGL text | Accepted: `mgl::Document` (`ast.h:238-254`) and a `PlanDraft`. Rejected: up to 20 reasons, each a code, a `line:col` or field, and a message of at most 300 bytes (`llm_song_plan.h:47-48, 63-68`) | Parse class, exit 4; validation class, exit 5 (`exit_codes.cpp:8-16`). One repair turn (`kMaxLlmPlanRepairTurns = 1`, `llm_song_plan.h:49`), then `refused` (`llm_song_plan.cpp:376-380`). The repair request carries codes and locations, not the rejected plan (`llm_song_plan.cpp:161-165`) | X8 cell (arm x prompt x seed) | construction for the checks; the X8 acceptance counts come from an earlier harness that allowed two repair turns (Table T15) |
| 5. Engines | `mgl::Document` plus a 64-bit seed (`compiler.h:30-35`) | `CompileResult`: composition, diagnostics, a source map from note ids to plan paths (`compiler.h:40-61`) | Exit 6: `mgl.compile.engine_failed`, `mgl.compile.invalid_score`, `mgl.compile.too_large` (more than 1,000,000 notes, `compiler.h:26-28`; `exit_codes.cpp:13-14`) | Compile run (X1: 72 generation and 60 MGL repeat pairs, Section 6.1; X8: 183 plans, two runs each) | measured (X1, X8 byte identity on one build) |
| 6. Score | `Composition`: notes with start and duration in ticks (int64, `time.h:13`), pitch 0..127, velocity 1..127 (`score.h:18-29`), 480 PPQ by default (`score.h:115`). Commit input: `ChangeRequest` (`service.h:75-87`) | `CommitResult`: revision id, sequence, token, event (`service.h:98-104`). Command-line path: a `.mgproj` file (`mgl_cli.cpp:294-299`) | `ws.service.stale`, `ws.service.locked`, `ws.service.not_permitted`, `ws.service.read_only`, `ws.service.noop` and others (`service.h:217-220`); exit 7 (`ws_cli.cpp:34, 976`) | X4 edit case (320 cases in 8 workspaces, Table T4); the X1-X8 compile path writes files and does not commit | construction (tested-repo); X4 measured one command-line principal |
| 7. MIDI export | `Composition` | SMF bytes, format 1, division 480 PPQ (`smf.h:27-31`); export version 2 by default at the pin, version 1 kept for historical files (`smf.h:52-61`) | No class for musical loss. Same-pitch overlaps are rewritten in version 2 (`smf.h:54-57`); on re-import the decompiler drops them with `mgl.decompile.overlap` (`decompiler.cpp:44, 382`). I/O failure: exit 3 (`mgl_cli.cpp:290-293`) | File (X5: 24 projects, 57,529 note events, Section 6.5; X8: 183 files) | measured (X5, X8; the X8 hashes were recorded at version 1 on an earlier build) |
| 8. Metrics | `Composition` loaded from a project or MIDI file (`main.cpp:187`) | Per metric: value 0..1, confidence 0..1, `unknown` flag, explanation (`analysis.h:29-36`) | Unknown values are flagged and left out of the composite score (`analysis.cpp:625`); the header says never to score them as zero (`analysis.h:34`), but the diversity search counts them as 0 (Section 2.7). Load failure: exit 3 or 4 (`main.cpp:188`). The command line reports the baseline catalogue only (`main.cpp:189`) | Metric x perturbation (X6); candidate set (X7) | construction for the arithmetic; validity per metric is a hypothesis (X6, X7 measured behaviour only) |
| 9. Evidence record | Command records: argv, exit code, stdout, stderr (`exp/x8_run.py:35-51`), and the files above | JSON lines per cell or case; a manifest with sha256 of binaries, scripts and inputs (`exp/x8_run.py:166-170`); `artifact-manifest.json` | Binary hash mismatch stops the run (`exp/x8_run.py:62-65`); plan hash mismatch is recorded per row (`exp/x8_run.py:95`); timeout after 600 s, recorded and not retried (`exp/x8_run.py:41-44`); lost raw record (deviation 23) | Row per cell or case | measured; a same-team record, not an independent reproduction |

The offline path skips stages 2-4: a rule parser turns the prompt into a `ConstraintSet`, and the plan is built from
it (`ai.cpp:299-361`). Seeds, repair turns, notes and tracks are not independent samples (Section 5.6 (old manuscript Section 4.4)).

### 2.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5, tested-X8)

MGL describes sections, arrangement, harmony and metre timelines, named themes and motifs, engine choices with
parameters, patches and explicit notes. The pinned build lists 126 constructs (`mgl coverage`). Of these, 101 change
the compiled notes, 9 are validated only, and 16 are recorded only. The first figure is generous by at least one.
`section.tension` is counted as compiled because it is stored on the section and measured by a metric
(`tension.curve_correlation`). But no engine reads it, so it changes no notes. Recorded constructs are kept in the plan
but do not change notes. Examples are energy ramp ends, the DEVELOPMENT and VARIATION intents and voicing. Explicit
theme transforms such as TRANSFORM and THEME B FROM A do change notes, on engine-less theme tracks. Cadence goals are
only validated, against the last two chords up to the goal's bar, and only when both are roman numerals. In the pinned build the written grammar contract (MG-149) named 32
of the 53 lexer keywords. So there was no single written grammar of the accepted language. A validator checks
syntax, names and parameter ranges, not musical meaning, and the compiler takes a seed. A decompiler turns a project back into MGL. Material the plan cannot carry
is written as explicit notes, and the decompiler reports it. Same-pitch overlapping notes are dropped with a counted
warning (Section 6.12 (old manuscript Section 5.5)). The repository registers 78 MGL-named tests (not re-run here).
A diagnostic census in the RC1 source (3190b5597) seeded 3,575 hand-written faults, 25 for each of 143 diagnostic codes, and 30
invalid cases from the grammar-based generator (MG-726). It saw no code outside the register; 76 further registered codes have no seed
(`docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md` at 3190b5597). The seeds were written from the register itself, so this is a
product test and says nothing about how often model-written plans fail.

The layer exists to give the generator explicit, checkable targets and to expose malformed model output to a
validator (Lu et al. 2023; Yuan et al. 2024). The comparisons with direct LLM note writing are three preprints, and
none isolates its mechanism. MuseCoco used 21 unmatched prompts with a trained second-stage realiser (Lu et al. 2023).
A twelve-tone plan-and-verify harness used 40 briefs and bundles the plan with repair and many more calls (C. Dai et
al. 2026). The third is Text2Score (Section 1.1). We do not test whether LLM-written MGL is better than LLM-written
notes. Section 3.1 gives the fuller rationale and its counterevidence.

### 2.3 Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators. The pinned catalog lists 292 strategies (`strategies`) and 52 genre profiles
(`presets`). The baseline inventory (unpinned binary, see above) also lists 66 mutation operators, 5 crossover kinds
and 108 arrangement templates. Strategies expose numeric parameters with declared ranges. An exploratory lab sweep (`docs/lab/params/REPORT.md`, 2026-12-02, at
78cd3859a) found that 5 of 7 lead engines largely ignore the chord under each note. It also found that fractional values for integer
parameters are truncated without warning. The same truncation shaped X3 (Section 6.12 (old manuscript Section 5.3)). Genre tempo ranges
were handled inconsistently. Generation treats them as soft. The genre specialist checks tempo against the preset
range with a 0.01 BPM tolerance and proposes a clamp. The AI layer warns only beyond ±10%. The engines need no model
training. Rules encode known constraints. Constraints written as hard constraints therefore hold by design whenever the
engine returns a result. The cost is encoding them by hand (Fernández and Vico 2013; Herremans et al. 2017). Section
3.2 summarises the evidence on parameter control. Section 6.12 (old manuscript Section 5.3) shows how far parameter control holds for two
of our parameters.

### 2.4 Provider layer (implemented, tested-repo, observed)

A provider-neutral factory serves Claude through its official API and a local Qwen model through LM Studio on the
loopback interface. The logs we cite used one model version each: `claude-opus-5-5` and `qwen/qwen3.8-27b`. The Claude
connect step selects the newest Opus model available to the key. So versions are recorded, not pinned. Recorded names
can be aliases, and the pinned snapshots on offer were not used. No check compares the requested with the served
model. When a non-Claude provider does not report structured-output or tool-use support, the build assumes it. It does not
turn the support off by itself: a note tells the person to do so if the server rejects a request (`model_parameters.cpp:242-246`). The run records keep the
Claude effort setting. They do not keep the sampling parameters, a checksum of the local weights file or the LM Studio
and llama.cpp version.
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

These parts are tested in the repository; at the pin only the validation tool saved reservations, and the studio put no money cap on a song request. Request redaction covered the system text, turn text and tool descriptions.
It did not cover the content of tool results. So track names, which the prompt withholds by default, reached the
provider through the `song.summary` and `song.notes` tool results. `song.notes` also sent each note's bar, tick,
duration, pitch and velocity, up to 200 notes per call. Nothing checks that the local server binds to loopback.

On the shipped paths, the provider layer does not resend after a rate-limit refusal (the studio sets those retries to 0), but an automatic resend happens in two cases.
With a key file of several accounts, a 401 or 403 rejection resends the same request with the next account's key
(`src/ai/keyfile.cpp:373-392`, wired through `src/qt/provider_factory.cpp:257` and `src/gui/mainwindow.cpp:1344`).
A 401 or 403 is a known refusal. The second case can follow an uncertain outcome: Generate > Compose asks a local model once more after any failed call, with no exception for a timeout or a rate limit (`src/ai/ai.cpp:266`; fixed later by MG-2570). The
workspace library has a durable retry policy. It would retry HTTP 500, 502 and 503 (and a 408 or an unresolved host
name) at most twice. It hands timeouts, 504 and network errors to the person (`src/workspace/retry_policy.cpp:54-76`,
`:94`). But only tests call it.

The product's per-call records (in memory only; the validation tool saves them) held token usage, cache counts, a cost estimate from user-entered prices and a
normalised stop reason. They held no latency (`AuditRecord` in `include/midigenesis/ai/audit.h`, `AttemptRecord` in
`include/midigenesis/ai/budget.h`). The app kept only the last exchange's elapsed time. Only the developer wire log of
the real-provider validation tool (`tests/tools/real_validation.cpp`) recorded each call's wall time and the
provider's stop reason. The audit format holds hashes, identities, counts and outcomes, not prompt or reply text, but no studio path saves it; the song keeps the brief, plan and tool-use answers.
With opt-in transcripts the studio keeps only the redacted text of its connection check. This covers MidiGenesis's own records only. With the local Qwen
arm, LM Studio may keep its own plaintext prompt log. Sensitive-data logging was on in the default configuration of
the one installation measured (LM Studio 0.4.21 on Linux; Ibrahim et al. 2026). With transcripts, `ReplayProvider`
(`src/ai/audit.cpp`) feeds the recorded answers back offline. It stops with `replay.diverged` when a request's hash
differs from the recorded one (commit 72aae59f, before the pin).

Capability checks use the capabilities each provider declares. They also use the per-model parameters from the
provider's model list and a documented capability table (`src/ai/provider.cpp:184-187`,
`src/ai/claude_connect.cpp:175`, `src/ai/model_parameters.cpp:94-123`). No empirical capability probe is shipped.
There is no traffic capture, so we claim no privacy guarantee. The provider layer is design rationale, not an
evaluated result. No study we found evaluates such a layer. Section 3.3 gives one reason per mechanism.

### 2.5 Roles and tools (implemented, tested-repo, observed)

There are 20 role profiles. The coordinator's runnable list has 9 of them, so the other 11 (the melody, harmony, bass,
rhythm, percussion, orchestrator, counterpoint, expression, form and genre specialists, and the coordinator profile
itself) never run as roles in the AI song flow. Each role gets a curated set of at most 16 tools (`kMaxRoleTools`). Some come from the musical tool
registry that the stdio MCP server also serves; others are song tools that exist only inside the program (`src/orchestration/role_tools.cpp:14-28`); the role tool loop runs in process, not over MCP. A provider request carries at most 20 strict tools. The tools only read, analyze or
propose. Tool changes are staged as proposals. No role gets shell, network, file or code tools. In the baseline
inventory (unpinned binary) the MCP server listed 70 tool contracts (65 distinct operations and 5 variants). The README
states 69. The paper build tree has no MCP server executable. So this count was not re-taken on the pinned build. The
catalogue committed at the pin lists 70 tools and the pinned source defines all 70, so the README's 69 was wrong. In exploratory logs, tool use ranged from 0 to 520 calls, depending on settings
(Section 6.12 (old manuscript Section 5.11)). A role answer refused by the provider path, for example one truncated at the token limit,
is discarded and the role keeps only its offline result; the provenance label records it, but the run records do not
count it (Section 9.2a, limitation 14).

### 2.6 Song workspace (implemented, tested-repo, tested-X4)

The workspace holds the score with persistent revisions and branches. Commits are atomic and validated. A commit
that names an older base revision is refused (`ws.service.stale`). A commit that changes a locked track is refused
(`ws.service.locked`). The workspace command line returns exit code 7 for these refusals. An edit through
`change.commit` supplies a whole replacement score. No operation names a track or note by reference. Section locks
guarded only section metadata at commit. So a whole-score edit to a locked section's notes passed. X4 did not test
section locks. The workspace also has a request journal, periodic checkpoints, startup recovery and archives meant to
be portable (transfer tested on one machine; Section 3.4). These are covered by at least 18 tests registered in the repository (13
recovery, archive and crash tests and 5 journal and checkpoint tests), but not by the experiments X1-X8. The design reasons come, by analogy, from transaction, recovery and
groupware work, where these mechanisms are standard. Commit-time validation detects proposals invalidated by
intervening commits, but only at the granularity of what is checked (Kung and Robinson 1981; Berenson et al. 1995).
Section 3.4 gives the fuller rationale. None of X1-X8 tests recovery, restoration, branching or transfer. Later, RC1 entry E08 tested commits and merges with stopped processes (Section 7.1), and an exploratory check on a later build (49b6103a98, not gated) read back all 377 stored versions of 25 made-up song folders, from the folder and from a restored backup (`research-review-audit/rp545-rp457-saved-versions.md`).

### 2.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

The metric registry lists 110 metrics with directions and validity tooling (baseline inventory, unpinned binary; the
pinned CLI has no metric-listing command). The command line `analyze` of the pinned build reports 39 of them
(Section 5.2, deviation 5). A ranking module provides non-dominated sorting and crowding distance. Inside a front it
orders candidates by the weighted preference score first. It uses crowding distance only to break ties. It then keeps
a small diversity archive: up to five candidates at least 0.05 apart in root-mean-square objective distance
(`src/analysis/ranking.cpp:142-157`). A candidate with an unknown objective is incomparable for dominance. So it stays
in the first front, and it is ordered by a score averaged over its known objectives only. Other components handle
unknown values differently. The composite excludes them and rescales. The diversity search ignores the unknown flag, so an unknown metric counts as 0
(`src/analysis/analysis.cpp:107`; the 0.5 in `src/evolution/diversity_search.cpp:187` is used only for a missing or non-finite value). The claims-versus-code audit (Section 6.12 (old manuscript Section 5.12)), read on the main
branch, counts four different rules. The discovery lab's shortlist skips semantic near-duplicates in rank order. MCP
`evolve.search` does not use the archive. It evaluates at most 64 candidates (population at most 16, at most 8
generations). The command-line `campaign`, by contrast, evolves on the composite score alone
(`src/evolution/campaign.cpp:159`). So this ranking rule does not cover it. This is not NSGA-II crowded-comparison
selection: crowding does not keep diversity in the order itself.

A composite score is also reported. It is a fixed weighted sum over the analyzer's metrics, with a weight profile
chosen by the project's genre preset. Two analyzer limits matter for interpretation. First, for its melody metrics the analyzer reads only the
first lead track, or the highest pitched track if there is no lead; its harmony metrics read every pitched track. Second, on the pinned build, the theme recurrence metric is unknown (not measured) for MGL songs, because their themes are
not tagged; the composite leaves it out. Metrics capture selected constructs only (Yang and Lerch 2020; Lerch et al.
2025). So we treat all metrics as diagnostics, not as quality measures. A difference in score between pieces of different genres can come from genre alone: with 24 requests written under eight genre presets each, the preset explained 84% of the variance of the composite and the request 2% (one seed, exploratory; `research-review-audit/scores-and-genre.md`). Agreement with musicians can also differ between repertoires: a common polyphony metric based on sounding notes followed 25 musicians' rankings of four-part excerpts in chorales (correlation 0.70, five excerpts) but not in two groups of string quartets (-0.40 and -0.60), while the authors' own measure of how independent the parts are followed them in all three (Row and Fazekas 2026). Each metric needs a matched reference and can be
exploited under strong optimisation. Agreement with listeners at the level of systems would not license judging the
individual candidates that MidiGenesis ranks.

### 2.8 Reproduction and export (implemented, tested-repo, observed, tested-X1)

An export bundle can be replayed with `reproduce`. During the baseline inventory, `generate --preset
progressive_trance --seed 2026` matched the README's stated result exactly (160 bars, 7 tracks, 6,970 notes).
`reproduce` reported identical canonical MIDI. MusicXML 4.0 export exists. It drops percussion tracks and says so. But
it also drops, without listing them, tempo changes after the first tick, key changes and duplicate pitches. It unifies
the durations within one chord to the longest. MIDI export rewrites same-pitch overlaps without a count. We therefore
claim neither deterministic nor lossless roundtrip through these formats.

### 2.9 The main paper's Section 3 as written before 24 December 2026

Copied word for word from the main paper on 2026-12-24, before the main paper's section was shortened. Unprefixed section, slot, table, item and limitation numbers in it are those of the main paper at commit c2afc8fc9a.

This section describes the code at the pinned commit (`f30c9b8d`), except where a sentence names another build, with five status words: **implemented** (code
exists and was read), **tested-repo** (a named repository test exists; the suite was not re-run for this paper),
**tested-X*n*** (measured in experiment X*n*), **observed** (seen in exploratory provider logs) and **planned** (not
in the product). Later changes on the main branch are listed in technical report Section 4 (effect on our results: none). Metric,
operator, template and MCP tool counts come from an unpinned inventory binary, because the pinned build cannot list
them; technical report Section 2 gives that provenance, the repository gate and code locations.

#### Main paper 3.1: Architecture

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

#### Main paper 3.2: The MGL plan language (implemented, tested-repo, tested-X1, tested-X5, tested-X8)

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

#### Main paper 3.3: Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators: 292 strategies and 52 genre profiles in the pinned catalog. Strategies expose
numeric parameters with declared ranges. An exploratory lab sweep (`docs/lab/params/REPORT.md`, 2026-12-02, at 78cd3859a; technical report Section 2.3) found
that 5 of 7 lead engines largely ignore the
chord under each note and that fractional values for integer parameters are truncated without warning, which shaped
X3. At the pin, genre tempo ranges were handled inconsistently across generation, the genre specialist and the AI layer
(one shared soft rule since 4f7b94c6, before the RC1 build). Rules
make written constraints hold by design, whenever the engine returns a result, when they are encoded as hard constraints, at the cost of encoding
them by hand (Fernández and Vico 2013; Herremans et al. 2017; technical report Section 3.2); rules encoded as soft objectives are only
minimised (Herremans and Sörensen 2013).

#### Main paper 3.4: Provider layer (implemented, tested-repo, observed)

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

#### Main paper 3.5: Roles and tools (implemented, tested-repo, observed)

There are 20 role profiles; the coordinator runs 9 of them. Each role gets at most 16 tools (some from the musical tool registry that the stdio MCP server also serves, some song tools that exist only inside the program) that only read,
analyse or propose (a provider request carries at most 20 strict tools), and tool changes are staged as proposals. No role gets shell, network, file or code tools. At the pinned build a role answer cut off at the output token limit is refused (`src/orchestration/role.cpp:400` at f30c9b8d), and the role keeps only its offline result (for example `src/orchestration/theorist.cpp:444-462` at f30c9b8d; a refused comment is dropped, `src/orchestration/specialist_util.cpp:162-164`; Section 8.2, item 19); this role path is separate from plan validation, which refuses an invalid plan with no offline fallback (Section 3.1).

#### Main paper 3.6: Song workspace (implemented, tested-repo, tested-X4)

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

#### Main paper 3.7: Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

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

#### Main paper 3.8: Reproduction and export (implemented, tested-repo, tested-X1)

An export bundle can be replayed with `reproduce`. MusicXML export drops percussion with a notice, and without one
writes only the first tempo and one key, drops duplicate pitches and gives every chord note the longest member's
duration; MIDI export rewrites same-pitch overlaps without a count. MIDI export also drops plan fields: the chord map, motif records and note motif tags, planned section energy and tension, and planned-tension metadata. A standard MIDI file has no event type for them, and our writer does not store them in text events or a side file. After re-import they are empty or at defaults (energy and tension 0.5). Track roles are guessed from the General MIDI (GM) program and channel. No export was opened in a DAW or notation editor for this study. Separately, an automated import of 41 MIDI files into REAPER 7.86 on 2026-12-01 agreed with an independent reader (MG-104); it is an import check only: no person listened, and no use inside a DAW was tested.
In the frozen build, exported MIDI carries no provenance, AI-involvement or licence marking and MusicXML names only the software,
although both formats have standard places for such marks (MIDI copyright and text meta-events; MusicXML identification
fields); whether a mark would survive import into a DAW is untested;
provenance stays in the bundle's separate files. We claim neither deterministic nor lossless roundtrip through these formats.

#### Main paper 3.9: Not implemented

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

## 3. Design rationale by component

This section holds the literature behind each design choice of Section 2.9 (old manuscript Section 3). The reasons motivate the design.
They are not evidence that it works. Each paragraph follows the revised reason wording of the matching argument node.

### 3.1 Plan language

Explicit intermediate attributes give a generator checkable targets. The comparisons with direct LLM note writing are
three preprints, and none isolates its mechanism. MuseCoco used 21 unmatched prompts with a trained second-stage
realiser (Lu et al. 2023). The twelve-tone harness bundles the plan with verify-repair and many more calls (C. Dai et
al. 2026). The third is Text2Score (Section 1.1). See also von Rütte et al. (2023) for fine-grained attribute control.
Control there was close for instruments and time signature but partial for chords. Its descriptions were extracted
from existing pieces, and it has no LLM comparison. Music-trained generators are the stronger comparator class. They
lie outside our comparison by design, and nothing here shows that plans beat them. Consider general-purpose LLMs
without music training. For them, a plan's expected advantage lies mainly where direct writing fails structurally:
validity, and bar-duration and bar-count bookkeeping (Section 1.1). A plan-free LLM reads an explicitly requested key
and time signature as well. Checking or verifier training can raise adherence without a plan. The plan's fidelity to
the brief is lossy and unmeasured. The compiler's advantage over direct writing is untested. So is the compiler's own
correctness beyond repository tests. Direct LLM symbolic output contains malformed content that a grammar or parse
check detects: unparseable, unresolved or out-of-range content, though not semantic errors. Output in a validated plan language exposes
such errors to a validator (Yuan et al. 2024; Poesia et al. 2022; Scholak et al. 2021). But see Tam et al. (2024), where
strict output formats lowered LLM accuracy on reasoning tasks, most of all in smaller and older models. In later work, the effect was small for GPT-4o in most settings (Yuan et al. 2025), or turned into a gain when the reasoning field came before the answer (Kanishka and Mandora 2026).

Hierarchy (sections, named motifs, timelines) is meant to expose form and recurrence. Some trained symbolic generators
condition hierarchical or cascaded generation on a whole-song structure layer (a form or a bar-relation graph). This is
associated with better whole-song structure than flat generation (Wang et al. 2024; Zou et al. 2022). Zou et al.
compared against an unconditioned baseline, and repeated bars were copied by construction. Form labels alone, given to
a flat generator, did not produce it (Wang et al. 2024). The studies are few and unreplicated. They rate few samples
per model (three selected samples in Wang et al. 2024) and use unvalidated structure measures. None tests LLM-written
form plans. The support is not uniform. In Zou et al. (2022), a generator conditioned on its own generated structure
graph (PopMNet) was rated slightly below an unconditioned baseline on structure (2.31 against 2.41; no test reported).
With a real-song graph it was rated slightly above (2.54). So an explicit structure layer is not shown to be
sufficient by itself. Explicitly given themes make their recurrence countable. In a constraint-based system this holds
by construction (Herremans and Chew 2019). Imposing an existing piece's self-similarity on a small trained model raised a
first-order structure score over the same model unconstrained, with no test reported, and the score does not measure
quality (Lattner, Grachten and Widmer 2018). In one theme-conditioned architecture it holds only as a learned tendency,
without control over when the theme recurs. A plainer theme-conditioned model did worse there than an unconditioned
baseline (Shih et al. 2023). Recurrence is not development. In real pop songs (major mode only), phrase and section
ends carry cadential harmony, and long notes mark mainly section ends (S. Dai et al. 2020). The melodic tonic is more
frequent at phrase ends than elsewhere (S. Dai et al. 2022). A generator given explicit phrase positions marks
boundaries more often than its ablations, though still less clearly than real songs (Naruse et al. 2022). All three
pop results come from one corpus, POP909. The same generator did not make phrases with a repeated label alike. So
naming a section does not by itself produce recurrence. Section plans therefore state schematic targets (section
sequence, recurrence, boundaries, length). They also state arrangement targets (tracks, density, static energy per
section). Both can be checked outside the generator. Formal functions, dramaturgy and arrangement automation lie
outside them. Whether LLM-authored plans improve brief adherence or the music is untested.

### 3.2 Engines

"Training-free" here describes the engines only. The planner is a pretrained LLM whose training data we do not know.
In small studies, some explicit parameters of training-free procedural generators shifted output or ratings in the
intended direction. Examples are affect settings and target tension profiles (Herremans and Chew 2019, one tension
example fitted to a template's own profile; Wallis et al. 2011; Agres et al. 2023, correlations over pooled trials and
regressions on five level means). None tests a freely chosen setting. Parameters interact, and such checks certify
compliance, not quality. The one direct measurement we found splits the same way. It used a training-free
counterpoint generator. The rules written as hard constraints held by construction. But no reported result of a
2,304-run experiment satisfied all 38 rules written as soft objectives (Herremans and Sörensen 2013). Measured gains in
text-to-music adherence mostly come from trained models. A checked or verifier-trained LLM is an alternative to a
procedural realiser. The two have never been compared.

### 3.3 Provider layer

One reason per mechanism. Work on the offline path issues no provider request. So it sends no data to a remote
operator (Kleppmann et al. 2019, a design argument about where data is stored; no counted source captures traffic). A
local model server may still keep its own plaintext prompt log (Ibrahim et al. 2026). Free text sent to an LLM can
carry inferable personal information (Staab et al. 2024). Default-deny destinations narrow exfiltration channels that
LLM-integrated applications could otherwise expose (Greshake et al. 2023). Greshake et al. present such channels as
possible and demonstrate disclosure in single sessions. The narrowing holds provided the allowed hosts do not relay or
redirect. Agent designs that retry or sample repeatedly can raise LLM call costs without a natural bound. Agent costs
can differ by almost two orders of magnitude at similar accuracy, and they are rarely reported. Evaluations should
control cost (Kapoor et al. 2025). So the caller caps spend before dispatch. After an uncertain failure the caller
cannot know whether a remote call executed (Birrell and Nelson 1984). That work concerns RPC, and its remedy is
callee-side duplicate suppression; no counted source studies LLM API calls. Refusing automatic resend avoids silent
duplicate execution.

These boundaries can reduce unnecessary disclosure: fewer requests, fewer content categories in prompt and turn text,
and fewer destinations. At the pin, tool-using role tasks also sent note content and track names through `song.notes`.
Of the 20 role tool sets, 11 include that tool. At the pin and in the RC1 build, AI Regenerate, Vary and Revise sent the real names and notes of the chosen tracks even with name sharing off, and cut a message after 20,000 bytes without telling the person before the send (read in the code). Minimization does not bound what can be inferred from what is sent. After
consent, the accepted provider receives what is sent under its own retention and training terms. Consent does not
cover those terms. Consent records the person's agreement to send. It does not record that the person holds the rights
to the material sent. Where a limit is set, caps, per-role shares and at-most-once dispatch (not kept by Generate > Compose with a local model) bound the request count and each call's declared
output by construction. The money bound is an estimate, and overruns are recorded after the call. These bounds expose
detectable incompleteness through stop reasons. They cost completion, throughput and interactive latency (unmeasured:
the pinned audit records no latency). They miss runs that end normally but incomplete. Agents often produce such runs
and report them as complete (Smyth et al. 2026; Yang et al. 2026b). No gain in overall predictability was measured.
The common task contract, capability checks and per-call records can make comparisons of stated configurations more
interpretable (model version, precision, runtime, hardware, provider). They do not make comparisons of local against
hosted execution interpretable, and this is untested. One fixed prompt is not neutral either: rewording an instruction changed how models ranked (Mizrahi et al. 2024), so such a comparison needs several wordings.

### 3.4 Workspace

The workspace applies standard transaction, recovery and groupware mechanisms to a music score. Commit-time validation
against the state a proposal was based on detects proposals invalidated by intervening commits. But it does so only at
the granularity of what is checked. A check that compares only what two edits wrote misses write skew, where each edit relied on something the other changed (Berenson et al. 1995); a check that also compares what was read catches it (Kung and Robinson 1981). Here a commit to one branch is checked against the whole version, so such a pair is refused, but a merge of two branches can let it through (Section 2.9 (old manuscript Section 3.6)). Atomic
commit avoids partial changes only when it is correctly implemented on the actual storage stack. But see Pillai et al.
(2014). They found 60 crash vulnerabilities in the update protocols of 11 widely used applications, including SQLite
and Git. Locks on hierarchical units, such as a track over its notes, keep other actors from modifying the locked
unit. Lock granularity trades concurrency against locking overhead (Gray et al. 1976). By analogy, a coarser lock also
refuses more permitted edits. A refused proposal is never applied to the committed store. So rejection leaves accepted
state unchanged. This follows from the previous mechanisms and is not independent evidence of benefit. It holds only
at the checked granularity. It costs refused valid proposals, which X4 did not measure (RC1 entry E06 measured one narrow case, Section 7.1). Logged transactions with crash
recovery are designed to return storage to the last transaction-consistent state. This holds provided the device, file
system, fsync handling and transaction scope behave as assumed (Haerder and Reuter 1983). Never-overwriting revision
history keeps earlier committed states addressable (Maddox et al. 2016). The history records workspace changes, not
their causes. Restoring a stored state is not regenerating it. These are design properties checked by repository
tests. Archive transfer is between MidiGenesis installations and was tested on one machine. History, branches, locks
and provenance do not survive export to a DAW.

---

## 4. Changes after the pinned build (Table T2)

Every X1-X8 experiment ran on the pinned build `f30c9b8d`, which Section 2.9 (old manuscript Section 3) describes. The rows below record
behaviour and documentation that changed on the main branch afterwards. Of the first 22 rows, ten date from 2026-12-03, eight from 2026-12-04 and four from
2026-12-05 (UTC). Two more rows (genre name, tuning) were added on 2026-12-22. They come from the claims-versus-code audit
(Section 6.12 (old manuscript Section 5.12)). Item numbers refer to the audit's item list, which Section 6.10 describes. None of the rows
changes an X1-X8 number. The first 22 rows cover 23 audit item numbers (items 1-25 except 16 and 17, which need no code change) and five changes
listed without one; four of those five rows are later items of the same list (26: resend by the HTTP library; 27: fixture
line endings and the X1 census; 28: library transcendental functions). Of these 22 rows, 21
are fixes. The RC1 build `3190b5597` already contained the 16 fix commits checked by ancestry.
After the later rows, only items 8 and 13 remain partly open. Item 1 is listed for completeness, because the album
layer was merged after the pin rather than fixed.

**Table T2.** Changes after the pinned build.

| Audit item | Pinned behaviour (described in the paper) | Change on main | Effect on our results |
|---|---|---|---|
| 9, 21: tool-result redaction | Tool results were not redacted; withheld track names reached the provider through `song.summary` and `song.notes` (Section 2.9 (old manuscript Section 3.4)) | 6a3fe843: `sanitizeRequest` redacts and caps tool results and replaces withheld track names with "<role> <n>" aliases in system text, turns, tool results and earlier tool inputs; the real names are restored in the reply. It does not reach AI Regenerate, Vary and Revise, nor the studio's later requests about a song (Ask, Section edit, Global change), which still send real names (read 2026-12-23). The loopback-bind check is still absent | None: no experiment used a provider |
| 18 (and 4): per-call records | The product audit held no latency; only the developer wire log recorded wall time and the provider's stop reason (Section 2.9 (old manuscript Section 3.4)) | 791e516d: audit format 2 records `latency_ms` and `stop_reason_raw` (no studio path saves these rows yet); the default and opt-in transcript fields are listed in code and in `docs/guides/privacy-security.md`, checked by `docs.audit_fields` | None: no result uses latency |
| 7, 20: section locks | Section locks guarded only section metadata at commit; a whole-score edit to a locked section's notes passed (Section 2.9 (old manuscript Section 3.6)) | 027ec269: a commit that changes notes, controller events or chords inside a locked section's bars on any track is refused (`ws.service.locked`, exit 7) | None: X4 did not test section locks |
| 23 (in part): written grammar | The MG-149 grammar contract named 32 of 53 lexer keywords (Section 2.9 (old manuscript Section 3.2)) | a68a277c: `docs/mgl/grammar.md` documents all 53 keywords, checked by `docs.mgl_grammar_complete`; the generated model reference omitted four until c68c9b4d | None: documentation only |
| 6: ranking order | Score-first order inside a front, crowding only for ties (Section 2.9 (old manuscript Section 3.7)) | 6bb94756 (merged 872a6615): the order and the product caps are documented and exposed as `kRankingOrder`; no behaviour change | None |
| 12: revision loop | Seeded regeneration against the piece's own median; the multi-round loop runs only in tests (Section 6.9) | 184cb886 (merged 872a6615): documentation states this; no behaviour change. The product entry point came later (c6c4fc05, last part of this table) | None |
| 5: genre tempo ranges | Soft in generation; the genre specialist checked tempo with a 0.01 BPM tolerance; the AI layer warned beyond ±10% (Section 2.9 (old manuscript Section 3.3)) | 4f7b94c6 (merged 872a6615): soft everywhere through a shared penalty; the tempo clamp stays an approval-gated proposal | None |
| 11 (in part), 22: key estimate | `estimateKey` weighted the chord map's final root by 1.25, and section estimates used the song's final chord (Section 9.1.1) | b95cdac8: a notes-only option (`KeyEvidence::NotesOnly`), used for section estimates and shown by `promptAdherence`, which still scores the declared key; the default keeps the weight; later measured on 26 of our own plans on another build: 22 read as stated (`research-review-audit/rp501-reader-errors.md`), and on 419 later funk songs: 215 read as asked (`research-review-audit/rp452-key-accuracy.md`) | None: X2 scored the declared key |
| (P1a) plan-prompt tempo | The plan prompt added a default `Tempo: 120 BPM` line when no structured tempo was given (Section 6.12 (old manuscript Section 5.11)) | 08892d1e: when the structured fields are unset, the brief now reads a tempo or metre stated in the prose, so the plan prompt no longer defaults to 120 BPM in that case | None on X1-X7; the P1a Claude arm ran after this fix, the Qwen arm before it |
| 1 (not a fix): album layer | No album, setlist or collection layer (Section 2.9 (old manuscript Section 3.9)) | MG-629/630, passed at the batch gate on main ef73eb90: `midigenesis_ws album`; at that gate, palette and harmonic signature stored but never checked; one fixed arc template. The later evidence build 3190b5597 also checks the palette, offers selectable order profiles and has a near-duplicate screen (`evidence/literature/C18.json`) | None: RQ18 not run; the layer is not evaluated (RC1 E31 not estimable, E32 not run). A later build (37b6567bed, not gated; exploratory check) also writes a record of what the album plans and what its songs hold. Of 12 planted cases 10 came out as planted; a wrong tempo and a wrong key were missed, because adding a song replaces the planned value (RP-220). The near-duplicate screen flagged 45 of 276 unrelated pairs, 37 of them without a shared passage, and found 17 of 20 copied 8-bar passages (`research-review-audit/rp581-rp642-rp539-album-errors.md`). |
| 2, 3, 19: resend, model pinning, capabilities | A durable retry policy, called only by tests, would retry HTTP 500, 502, 503 and 408 up to twice; Claude connect picked the newest Opus, with no requested-versus-served check; capability checks used declared capabilities (Section 2.9 (old manuscript Section 3.4), Section 2.4) | dde52f17: an uncertain outcome (500, 502, 503, 408, timeouts) is sent once and then held for the person; only rate limits and an unresolved host name before sending (proven unsent) are resent automatically by this policy (Generate > Compose with a local model still asked twice until MG-2570); an optional pinned Claude model is used as is, and connect fails with `connect.pinned_unavailable` instead of falling back; the audit writes `requested_model` when the served id differs; capabilities are labelled declared, not probed | None: no experiment used a provider; X8 replayed recorded answers |
| 8 (in part), 10 (in part): lineage and export | The engine version was stored per workspace, not per revision; MusicXML export dropped later tempo and key changes without notice (Section 2.9 (old manuscript Section 3.8)) | 99d77469: workspace schema 9 stores `engine_version` per revision; MusicXML exports tempo and key changes and reports most of what it cannot write in `quality_report.json` and as CLI `musicxml_not_exported:` lines; on a later build (c1605ffea8) church-mode key signatures and notes after the last section were still lost without a notice (Section 10). The screen's settings and references are now stored as well (MG-669, MG-3807). MODULATE key changes and a MIDI overlap report came later (the row for the rest of item 10) | None: no experiment used MusicXML or revision lineage |
| 14: TENSION and CADENCE | Section TENSION was stored and measured but realised by no engine; CADENCE produced only a no-effect warning (Section 6.10) | 5189a7a7: the MGL engines realise section TENSION (melody notes move toward tension or stable chord tones) and harmony CADENCE (the goal chord is voiced with the target on top and the root at the bottom; in an exploratory check on a later build (a9fe87a1e0, not gated), CADENCE AUTHENTIC changed no engine-part note in 11 of 28 songs, and in 8 of them the compiler gave no warning, `research-review-audit/rp601-rp606-rp214-seed-spread.md`); goldens re-pinned; c9b11ec8: the song-engine path (plan JSON `tension` field, full-song composition) realises section TENSION through the same shared step | None for X1-X8. RC1 entry E03 later varied TENSION on the RC1 build (median rank correlation 0.993); no result uses CADENCE as a realised control |
| 11 (rest), 12 (route): adherence reach, plan tempo, revision loop | Adherence scorers ran only from test tools; an accepted plan's TEMPO and METER replaced the brief's without comparison; the critique/revision loop ran only through `real_validation` (Sections 6.9, 6.10) | c6c4fc05: `midigenesis adherence` and MCP `evaluate.adherence`; a differing plan tempo or metre is announced and the brief's value kept unless the person chooses the plan's; `midigenesis_ws compose` runs the offline full song with critique/revision rounds on draft branches; the reviser is still seeded regeneration | None for the pinned results; X8 scored the tempo each plan declared, which this build would replace with the brief's |
| 10 (rest): MODULATE and MIDI overlaps | MGL MODULATE changed no song key; MIDI export version 2 rewrote same-pitch overlaps without a report (Sections 2.9 and 6.12 (old manuscript Sections 3.8, 5.5)) | 2894e557: MODULATE writes song key changes; MIDI export reports every same-pitch overlap it rewrites | None for the counts: X5 and X8 counted the overlaps through the decompiler's warnings, which this report would duplicate, not change |
| 24 (X8): rule-parser key and tempo reading | The rule parser read the stated key in 18 of 30 prompts and fell back to the genre default without notice; tempo reading covered few written phrasings (Section 6.12 (old manuscript Section 5.8), Section 6.8) | 1fe09d72: the parser reads the stated key in all 30 tuning prompts, reads written tempi (units, tempo words, ranges as the midpoint) and announces a default key or tempo; the MG-286 benchmark keeps the earlier grammar so its committed report stays reproducible. On a later build (a9fe87a1e0), 150 new phrasings gave 356 of 465 stated values right, 35 wrong and 74 missed; "one forty BPM" was read as 40 (RP-409, exploratory, phrasings chosen by someone who knew the parser) | The P-text and P-hint key rows and the 18-of-30 count describe the pinned parser; the LLM rows are unaffected |
| 13, 15, 23 (rest): metric reach, density, model reference | `analyze` reported 39 of 110 metrics; fractional `density` was truncated without warning; drum `energy` had an undocumented no-effect zone from 0 to 0.5; the model reference omitted BPM, TENSION, LOCK and CLEAR (Sections 2.9 and 6.12 (old manuscript Sections 3.2, 3.7, 5.3, 5.6)) | c68c9b4d: `analyze --all` reports all 118 catalogue metrics (118 at that commit; 110 in the unpinned inventory, 124 in the RC1 build); fractional `density` still truncates but warns (`mgl.sem.param_truncated`); the drum energy mapping is documented as it behaves; the model reference covers TEMPO BPM, TENSION, LOCK BARS and CLEAR | None for the pinned results: X3 still samples three integer levels and X6 gap fill stays not measured on the pinned build; a rerun could measure gap fill |
| 25 (X5, X8): decompile of same-pitch overlaps | The decompiler dropped same-pitch overlapping notes with a warning (`mgl.decompile.overlap`); the X5 roundtrip lost 2,521 events and the X8 roundtrip 8, all such overlaps (Section 6.12 (old manuscript Sections 5.5, 5.8)) | f75e3cb3 (MG-665): overlapping notes move to overflow lanes (`<track>_overlap`) and `mgl.decompile.overlap` becomes a note naming the lanes; engineering's rerun of the X8 plans lost 0 and added 0 notes | The X5 and X8 loss counts describe the pinned decompiler; X5 was not rerun on this build. `exp/x8_analyze.py` now counts the code as moved, not dropped, when the lane wording is present |
| (C12-R3) resend by the HTTP library | The application does not resend an uncertain request, except in Generate > Compose with a local model; whether the HTTP library below it resends on HTTP/1.1 was untested (Section 2.9 (old manuscript Section 3.4)) | 185e8261 (merged 72c88a48): provider POSTs use a one-shot upload body the library cannot rewind, so a transport loss after the body was sent is reported as `net.uncertain_delivery`, with no resend and no provider switch; a 401-challenge control shows the library does resend without it. On Qt 6.11.1 over Windows loopback, the drop-after-body case delivered one POST even before the fix | None: no experiment called a provider |
| (reproducibility) fixture line endings | The fixture hashes are of LF files and failed on a default Windows checkout that converts them to CRLF (0 of 20); three manifest entries were hashed as CRLF working-copy bytes (Section 11) | abe6b4e4: `.gitattributes` keeps the MGL fixtures, the experiment scripts, `briefs.json` and `preregistration.json` LF on every checkout; on a fresh CRLF-converting clone the manifest fixtures match 20 of 20 and the scripts 10 of 12; the other two scripts and `briefs.json` had been hashed as CRLF bytes and were re-recorded as their stored LF bytes (contents unchanged) | None: the hashed contents are unchanged |
| (reproducibility) X1 census in CI | X1 kept booleans, not output hashes, for the fixture compiles; running the census in CI was future work (Section 11) | abe6b4e4: CTest `regression.x1_census` and a negative test pin 132 output hashes (20 fixtures by seeds 1-3 compiled, 24 briefs by seeds 1-3 generated) for the current main build, not the pinned one; the seed-1 compile outputs equal the recorded renders | None for the pinned X1 counts; the table pins a later build |
| (limitation 10 of Section 9.8) library transcendental functions | The Gaussian sampler and four chaotic engines called the C math library (`log`, `sin`, `cos`), whose results can differ between runtime versions, so X1 identity held for one runtime library (Section 6.12 (old manuscript Section 5.1), limitation 10 of Section 9.8) | b9fd5893: a portable implementation (fdlibm/musl algorithms, no fused multiply-add, error at most 2.3e-16) replaces `sin`, `cos`, `log` and the Box-Muller step in the Gaussian sampler and the four chaotic engines, checked against 600 reference values and bit-exact goldens (`core.portable_math`); `ds_ikeda_dynamics` output changed and was re-pinned as version 2. Other generator files that call the C library were not part of this change | None for the pinned results; the X1 scope statement describes the pinned build |
| (limitation 3 of Section 9.8) unknown genre name | Fell back to the default preset without notice | MG-634 and MG-3743: the fallback is announced and a listed unmatched genre word is named | None: X2 and X8 describe the pinned parser |
| (limitation 9 of Section 9.8) tuning | No tuning table; only hand-drawn pitch bend left twelve-tone equal temperament | MG-1424: a plan may name a tuning (`TUNING`); the exported MIDI bends each pitched note to it, as far as the 15 melodic channels reach (on main since 1882d9f309, 2026-12-21); score and engines keep the usual keys | None |

---

## 5. Method details

Full text of the X1-X7 method; Section 5.6 (old manuscript Section 4) summarises it.

### 5.1 Units and statistics

The independent unit is the brief. Seeds 1, 2 and 3 are nested within the brief and averaged per brief before
paired tests. X3 uses the strategy as its unit, a deviation from the brief unit declared in the preregistration.
- **Paired tests:** Wilcoxon signed-rank, exact (by enumeration, for every n). Zero differences are dropped and their
  count is
  reported. Effect size is the median difference and the matched-pairs rank-biserial r, (W+ - W-)/(W+ + W-), over the pairs that differ (Fiel Peres 2026, p. 7).
- **Single constraints on seed 1:** exact McNemar test.
- **Proportions:** Wilson 95% intervals where the units are sampled (briefs, seeds, strategies). Outcomes of
  deterministic checks over enumerated cases (X1 repetition, X4 fault classes) are reported as counts with the cases
  and fault types they cover, not as rates with intervals; the plan's Wilson intervals for them are in the run
  outputs. Differences of proportions get Newcombe intervals (promised, but computed
  only post hoc; deviation 11; method 10, computed by `docs/lab/paper/exp/posthoc_genre.py` at aee015257, not the stats library).
- **Monotonicity (X3):** Spearman ρ between level and measure over 12 runs per strategy.
- **Ranking agreement (X7):** Kendall τ against 200 random weight vectors drawn from Dirichlet(1).
- **Multiple comparisons:** Holm-Bonferroni within each experiment family, α = 0.05, two-sided.
- **Intervals for means:** 95% percentile cluster bootstrap over briefs (seeds stay inside their brief), 10,000
  resamples, RNG seed 20261203.
- **Missing data:** a failed generation, refused input or unknown metric value counts as a failure in the primary
  analysis and is excluded in a sensitivity analysis. All counts are reported.

### 5.2 Deviations (entries 1-22 of 75)

This section copies the first 22 entries of the deviations file (`docs/lab/paper/deviations.md`). As of 2026-12-12 the
file on the main branch has 75 entries. Entries 23-75 were added from 2026-12-07 to 2026-12-12. They concern the regenerated X38 corpus,
the RC1 runs, their reproduction and the later exploratory studies, not X1-X7. They are not copied here; Section 6.8
cites deviation 23, Table T16 lists the items that concern each RC1 entry, and Section 11 cites items 38-40 and 70, among others. Entries 1-7 were written during the runs. Entries 8-16 were added after the
adversarial review; they disclose departures the first draft had missed. Entries 17-21 were added later the same day
(19 and 20 updated on 2026-12-04, UTC). Entry 22, for X8, was added after its run. Entries 19-21 record the literature
process and a wording correction; the other 19 concern experiments. None changes a preregistered result. In
summary:
1. **Key spelling check (before the runs).** The `--key NOTE:scale` flag was checked on a non-paper preset for F#,
   Eb, Bb, C# and Ab. All were stored correctly. Nothing was tuned.
2. **X3 parameters.** The pinned catalog has 6 strategies with `density`, 6 with `energy` and none with `velocity`. The
   preregistered "velocity or dynamics parameter where exposed" was not available under that name. We ran `energy`
   as an exploratory secondary on notes per bar and mean velocity. Levels 0.2-0.8 were mapped onto each parameter's
   own range (see entry 13 for the consequence).
3. **X4 deferred.** The workspace command line was not in the first build. It was built later from the same pin.
4. **Pinning.** The paper commits on top of the pin touch no source path (see Section 5.6 (old manuscript Section 4.2)).
5. **X6 gap fill (found after the run).** `analyze` reports 39 of the 110 registered metrics, and `interval.gap_fill`
   is not among them. All 120 of its X6 values are missing. We record this as "not measurable through the command
   line", neither a pass nor a metric failure.
6. **X2 ceiling (found after the run).** Both arms met every scored constraint, so the paired test has no non-zero
   differences. We report a ceiling result. The template prose is regular for tempo, key, metre and duration, not for
   genre (entry 12).
7. **X4 procedure.** Because an edit replaces the whole score, a dangling reference to a nonexistent track or note
   cannot be expressed. The invalid-edit faults were instead an unallocated note id, a duplicate note id and a
   duplicate track id, across 10 invalid types taken from the validator code. The harness that fixes them was
   committed only after the run (entry 8). Refusals with exit code 4 (`ws.command.param`) count as refused under the
   preregistered rule (an explicit refusal with `ok: false`). The stricter exit-5/7-only rate is reported beside it.
   The log stores full command output. A harness smoke test ran once on a brief outside the X4 set before the
   recorded run. No case was changed after it. Locked-track cases lock the target track first if needed (41 setup
   commits, all accepted).
8. **Internal preregistration; X4 harness committed after the X4 run** (Section 5.6 (old manuscript Section 4.1)).
9. **Unlogged analyze runs.** X6 and X7 values come from 360 second `analyze` runs. They were not logged, and their
   return codes were not checked. The 360 logged runs of the same commands all exited 0. A reproduction must rerun
   these 360 commands with logging.
10. **Accent alignment misassigned** to the X6 "should drop" list, like interval entropy.
11. **Newcombe intervals** for differences of proportions were promised and are computed only post hoc (method 10,
    computed by `docs/lab/paper/exp/posthoc_genre.py` at aee015257, not the stats library).
12. **X2 genre fallback** (post hoc): the prose arm recognised 5 of 23 non-default genre names (6 of 24 briefs
    including the one that requested the default preset).
13. **X3 integer truncation:** `density` is an integer in [1, 4]; the mapped levels sampled 1, 2, 2 and 3 and never 4.
14. **X5 procedure:** the preregistered MIDI export and re-import, and the tempo and metre map comparison, were not
    run. Decompiler messages were kept as 300-character tails and not categorised; they were re-captured post hoc.
15. **X4 interval unit:** the plan's Wilson intervals treat 80 sequential cases in 8 workspaces as independent; we
    now report X4 as enumerated counts (Section 6.12 (old manuscript Section 5.4)).
16. **X7 interpretation corrected:** the τ endpoint does not vary the composite's own weights, and the 0.68 endpoint
    has a random-ranking expectation of 0.70.
17. **RQ18 blocking reason superseded:** the plan blocks RQ18 for want of an album layer. That held for the pinned
    build. An album layer has since been merged on the main branch (Section 4). RQ18 is still not run.
18. **Compiler version not recorded:** the plan promised it, but the manifest records only "MSVC". It was recovered
    post hoc from the build tree (Section 5.6 (old manuscript Section 4.2)). CI (Visual Studio 2022) and local builds (Visual Studio
    2026) run the same pinned-hash tests. That implicit cross-compiler agreement holds for green runs only and is not
    reported as a result.
19. **Keyless OpenAlex calls in two literature red teams** (C09, C11), against the project rule. Results were disclosed
    and re-run with the key on 2026-12-04 (UTC), with identical totals and matching identities. No experiment is
    affected.
20. **Two cached full-text files re-rendered by Europe PMC** (version change, content unchanged). Hashes were updated;
    no verdict changed.
21. **Latency wording narrowed:** the pinned build's product audit records no latency, but the validation tool's
    developer wire log does (Section 2.9 (old manuscript Section 3.4)). No result uses latency.
22. **X8 analysis script written after its run.** The X8 plan was committed before any measurement. But
    `x8_analyze.py` was first committed with the results, about 3 minutes after the last command. The scoring rules
    were fixed by the plan, and a later edit only added a duplicate-key guard. The post hoc additions are listed in
    Section 6.8. Tempo p values against P-text were removed (decided by design). The key p values moved from the main
    text to Section 6.8. No planned X8 measure changed.

### 5.2a Deviation items 22-75 and where they apply (Table 11 of the manuscript)

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's. `deviations.md` has the full text and governs. Two rows need a remark. Row 73 says that two check results were printed but not saved. By item 73, check 1 printed no count in the first attempt, and only check 3 was printed and not saved. Row 74 was written before the Linux step was reviewed on 2026-12-15 (rulings §257).

*Note of 2026-12-24.* Rows 73 and 74 were compared again with items 73 and 74 of `deviations.md` (read, not edited). Row 73 agrees that the Windows readings S-1 and S-2 were not taken and that zero spend was accepted because only the loopback interface was present. Its words "two check results printed but not saved" do not match the item: check 1 printed no count in the first attempt, and check 3 was printed but not saved, in both attempts. The item also gives the leg's results (200 of 202 tests passed at the first attempt, 2 of 2 in the labelled rerun, 5 not run), which the row leaves out. Row 74 agrees with the item: E05 and E10 were stopped by our own folder check after about 2 seconds each, before any result file existed, and ran once more in a labelled second attempt with only the check corrected; every value of result.json is equal except the labels `mode` and `of_record`. Its last clause, that the outcome is reported only after the whole Linux step is reviewed, has since been met: the step was reviewed on 2026-12-15, and its outcome is in Section 11.1. The rows are kept as moved; `deviations.md` governs.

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

### 5.3 Execution

The X1, X2, X3 and X5-X7 runs issued 1,096 logged commands (336 for X1/X2, 144 for X3 and 616 for X5-X7). All exited
with code 0. Each logged command records its arguments and wall time. Total logged wall time was about 27 seconds
(26.8 s, so about 24 ms per command). In addition, X5-X7 ran each of its 360 `analyze` commands a second time,
unlogged, to capture full output (deviation 9). X4 was scripted through the shipped `midigenesis_ws command`
interface. Its 2,387 logged requests (including setup, export and validation) took 132 seconds in total. The post hoc
analyses (Section 6.12 (old manuscript Sections 5.2, 5.3, 5.5 and 5.7)) read the saved outputs. Two of them also re-ran the pinned binary
offline (`mgl decompile` on the 44 X5 inputs, and `preview` level maps for X3).

### 5.4 Analysis plan, build and briefs

The analysis plan (`preregistration.json`) is internal and was written by the same team. We do not call it a
preregistration in the registry sense. "Preregistered" below means only "fixed in that plan". It was committed to the
repository at 8e671c2c (2026-12-03 04:36 UTC), 11 minutes before the first logged run (04:47 UTC). It was not lodged
with any third-party registry. It fixes the experiments, units, endpoints, tests, multiple-comparison policy, interval
methods and missing-data rules. It does not name the X4 fault types or their order. The X4 harness (`exp/x4_run.py`)
that fixes them was committed after the X4 run. The rule on tuning is strict: no brief, seed, parameter level or
threshold may change after the first run. Every departure is recorded in an append-only deviations file with its
reason and timing (Section 5.6 (old manuscript Section 4.5)). Analyses added after the adversarial review are labelled post hoc and
exploratory.

The source was pinned at commit `f30c9b8df05c47f5569f60d12fd0d29c05294b0a`. The paper worktree carried only
paper-document commits on top of the pin. A diff of all source, test and build paths against the pin was empty. So the
built source equals the pin. We built the Release configuration with the `windows-msvc` preset (MSVC, Qt 6.11.1
msvc2022_64) on Windows 11 x64 (10.0.26300). The analysis plan promised the compiler version in the artifact manifest.
The manifest records only "MSVC" (deviation 18). We recovered the version post hoc from the build tree's CMake files,
whose binaries still match the manifest hashes. The compiler was MSVC 19.51.36260.0 from Visual Studio 2026 (version
18) Community. This value is not in the manifest. Analysis scripts ran on Python 3.12.10. The executables were:
- `midigenesis.exe`, sha256 `d5590d71cc7a0a892859617780ce7884d2b655ed5f3c4d27b0dcfc7dbe5f67b7`;
- `midigenesis_ws.exe`, sha256 `69333a7542cf4e28f24ae5fbb7b989f1f5e6beee280eb569f89e361be0e83371`.

The artifact manifest records hashes of the briefs, the preregistration, every script, every MGL fixture and every
output file. No experiment used the network or a language model.

We wrote 24 new briefs with a deterministic generator (seed 20261203) before any run. Each brief samples one of the
52 genre presets without replacement. It also samples a key (12 tonics, major or minor), a tempo (the preset default
scaled by a factor in [0.8, 1.2], rounded and clamped to 40-200 BPM), the preset's metre, and a target duration of 60,
90, 120 or 180 seconds. The prose comes from a fixed template, for example "Jig instrumental in F# major at 111 BPM,
6/8 time, about 180 seconds long." The prose names the genre by the preset's display name. The brief's metre is the
preset's metre by construction. So the structured arm's metre (and, through flags, its tempo and key) is satisfied by
construction. No result here comes from the sealed holdout set of an earlier protocol, which is reserved for a separate
evaluation.

The X4-X7 material is the prose arm's output. The offline parser mapped 18 of the 23 non-default genre names to its
default preset (Section 6.12 (old manuscript Section 5.2)). So 19 of the 24 seed-1 prose projects are `progressive_trance`. The material
is therefore far less varied in genre than the 24 sampled presets suggest.

The MGL fixtures are 20 files written for earlier lab studies (four EP pilot songs and 16 song-trial plans), hashed in
the manifest. All 20 were written by the research session, an LLM coding agent (Claude Code) acting as songwriter
under the authors' direction. In the song-trial H variants it wrote the melodies note by note. The E variants give the
melody to an engine. None was written by the product's in-app provider, and no model was called during the
experiments.

In X1 and X2, `generate --prompt` reads the prose with the product's **offline** parser. No language model is
involved. The experiments therefore test the deterministic path, not LLM planning.

### 5.5 Run window and operator environment of RC1 (Slot B)

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 5.6 The main paper's Section 4 as written before 24 December 2026

Copied word for word from the main paper on 2026-12-24, before the main paper's section was shortened. Unprefixed section, slot, table, item and limitation numbers in it are those of the main paper at commit c2afc8fc9a; the summary of items 26-75 includes the limit sentence on equivalence added on 2026-12-24.

#### Main paper 4.1: Analysis plans committed before the runs

The X1-X7 analysis plan (`preregistration.json`) is internal and written by the same team; "preregistered" below
means only "fixed in that plan". It was committed at 8e671c2c (2026-12-03 04:36 UTC), 11 minutes before the first
logged run, and lodged with no registry. It fixes experiments, units, endpoints, tests, multiplicity policy, intervals
and missing-data rules, and it forbids changing any brief, seed, level or threshold after the first run. It does not
name the X4 fault types; the X4 harness that fixes them was committed after the X4 run. X8 has its own plan, committed
before its run (Section 5.8). Its scoring script was first committed about 3 minutes after the last command (deviations.md item 22). The only time stamps are git commit dates, which the project sets itself. Departures are recorded in an append-only deviations file (Section 4.5), and analyses
added after an adversarial review are labelled post hoc.

#### Main paper 4.2: Build and environment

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

**Run window and operator environment (Slot B).** When the runs took place, what else ran on the machine and how each run was checked is in technical report Section 5.5.

#### Main paper 4.3: Briefs and fixtures

We wrote 24 briefs with a seeded generator before any run. Each samples a genre preset, a key, a tempo, the preset's
metre and a duration, rendered in template prose, for example "Jig instrumental in F# major at 111 BPM, 6/8 time, about 180
seconds long." In X1 and X2, `generate --prompt` reads this prose with the product's offline rule parser; no model is
involved. The X4-X7 material is the prose arm's output, and because the parser mapped most genre names to its default
preset (Section 5.2), 19 of those 24 pieces are `progressive_trance`. The 20 MGL fixtures were written for earlier lab studies by the
research session, an LLM coding agent (Claude Code) working under the authors' direction: 4 EP pilot plans and 16
song-trial plans. X1 and X5 thus compile LLM-written plans, though not from the product's provider path. The X8 inputs are described in Section 5.8.

#### Main paper 4.4: Units and statistics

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

#### Main paper 4.5: Deviations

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
development, synthetic, planted and intermediate inputs only; its open comparisons are deviations for 13 entries. A later reading (`research-review-audit/equivalence-empty-check.md`, 2026-12-23) found that the comparison tool also answers "identical" when both sides lack the files it reads, so for E06, E09, E10, E11, E26, E31 and E32 the old and new code may have agreed only because both failed alike, and for E56 and E58 it cannot be told. E31 stays a possible shared failure that is not checked again; the other eight are to be rerun after the tool is fixed. No result here changes. Items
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

#### Main paper 4.6: Execution

X1-X3 and X5-X7 issued 1,096 logged commands, all with exit code 0, in about 27 seconds of logged wall time. X6 and X7 values also rest on 360 unlogged `analyze` runs
(deviation 9). X4 sent
2,387 logged requests through the shipped workspace command interface in 132 seconds. X8 issued 1,036 commands, none
with a non-zero exit (Section 5.8).

---

## 6. Results detail: offline audit and X8

This section holds the full X1-X7 result text of the first revision; Section 6.12 (old manuscript Sections 5.1-5.7) summarise it. It also
holds the X8 detail, the earlier negative results, the earlier provider-run text and the claims-versus-code audit.

### 6.1 X1: Determinism (RQ20, RQ01, RQ03)

- `generate --prompt` repeated in a second process gave byte-identical MIDI in **72 of 72** (brief, seed) pairs.
- `mgl compile` of the 20 MGL fixtures at seeds 1-3 was byte-identical in **60 of 60** pairs.
- Canonical note events were identical in all of these pairs.
- Seed sensitivity: every one of the 24 briefs gave 3 distinct outputs for seeds 1-3.

These are counts over enumerated inputs, not a sampled rate. A deterministic path either repeats for a given input or
does not, so we give no interval.

This is determinism for one build, one input and one seed on one machine, re-run seconds later in the same working
directory and environment. No perturbation was tried: no other working directory, environment, locale, thread count,
build directory or machine. The 20 MGL fixtures were written by the research session, not by the product's provider
path. Distinct hashes across seeds show only that outputs differ, not by how much. X1 says nothing about other
machines or compilers. There, missing dependencies and environment drift are measured leading causes of failed
re-execution (Trisovic et al. 2022; Pimentel et al. 2021). X1 also says nothing about the model step. In contrast to
the engine, hosted LLMs varied across runs even at temperature 0. Atıl et al. (2025) found accuracy varying by up to
15% over 10 runs. Ouyang et al. (2025) found no equal test outputs for 48% to 76% of code tasks over five requests. So
LLM results are recorded but not shown to be reproducible. In the AI song flow the song keeps the brief, hashes, usage, the plan and, in full, role answers from tool use
(the full request is not kept, and transcripts hold only the connection check; Section 2.9 (old manuscript Section 3.4)). In one preprint,
four API-served models repeated their own temperature-0 outputs in 1% to 80% of the compared pairs, depending on model and task, and three locally deployed models in
84% to 100% (Rover et al. 2026, Table 1, not peer reviewed; its headline figure of 22.1% equals the mean of two of the four, GPT-4 and Claude Sonnet 4.5, and GPT-4 was run with changing seeds). In another, two 7-8B models repeated exactly, one of them
hosted (Khatchadourian and Franco 2025). So the hosted path often fails to repeat, but not always. Whether the local Qwen path repeats under fixed hardware, software and settings is untested here. The program that serves the model has to be recorded as well: in one preprint the same weights, prompts and decoding settings scored up to 16.6 points apart under different serving programs, in the largest cases because of hidden default settings (Pape et al. 2026; LM Studio was not tested). Self-hosted serving can be made
deterministic (LLM-42, Gond et al. 2026), and we found no documentation that LM Studio serves deterministically. Repetition on one machine is not
replication, robustness or correctness.

### 6.2 X2: Brief-constraint adherence, prose vs structured (RQ01, RQ17; offline path)

**Table T3.** X2 constraint satisfaction.

| Constraint | Prose arm | Structured arm |
|---|---|---|
| Tempo, key, metre (seed 1) | 24 of 24 (Wilson 0.86-1.00) | 24 of 24 (Wilson 0.86-1.00) |
| Metre, all seeds | 72 of 72 | fixed by the preset |
| Duration within ±10%, all seeds | 72 of 72 | not scored (no flag; preregistered) |
| Paired difference per brief | 0 for every brief | |
| Wilcoxon | no non-zero differences, p = 1 | |
| Difference per constraint, seed 1 (post hoc Newcombe 95%, method 10, computed by `docs/lab/paper/exp/posthoc_genre.py` at aee015257, not the stats library) | 0 (-0.14 to 0.14) for tempo, key and metre | |
| *Genre preset as requested, seed 1 (post hoc, not scored)* | *6 of 24 (Wilson 0.12-0.45); 5 of 23 non-default* | *24 of 24 (0.86-1.00)* |

On the scored attributes, every constraint was met in both arms on all 24 briefs and 3 seeds. This is a
**ceiling result** (deviation 6). It is partly built into the design. The brief's metre is the preset's metre, and
tempo and key reach the structured arm as flags. So the structured arm meets them by construction. Key was scored, as
preregistered, from the project's declared key, not estimated from the notes (Section 9.1.1). In the structured arm
the durations are the preset defaults (for example 77.8 s for a 180 s request). As preregistered, duration was not
scored there.

**Registration note (X2; 10A.4-4).** The X2 registration is not fully consistent, and the analysis followed one
reading of it. This note states which. It is not a deviation item, and the registration is unchanged.
- *Direction.* The question is directional: do structured attributes yield *higher* satisfaction than prose
  (`preregistration.json:23`), with H1 "structured > prose" (`:28`). The family rule says Holm-Bonferroni at α = 0.05,
  two-sided (`:10`). The analysis used the two-sided form. The exact Wilcoxon (`exp/stats.py:30-53`) and the exact
  McNemar tests (`exp/stats.py:56-63`) are two-sided, and Holm was applied to the three seed-1 McNemar p values
  (`exp/x12_analyze.py:68-69`). With no non-zero difference in any scored test, p = 1 under either form. The choice
  changed no reported number.
- *Metre.* The arm text says metre and duration are "scored in the prose arm only" (`preregistration.json:24`). The
  constraint list defines metre with no arm limit (`:25`). The secondaries name both "each constraint separately ...
  McNemar exact on seed 1" and "metre and duration satisfaction in the prose arm" (`:27`). Metre is not in the primary,
  which is {tempo, key} only (`:26`). The analysis used both secondary readings. The run script scored metre for every
  generation in both arms (`exp/x12_run.py:52` at its first commit 1420d236b; the same line is :57 at HEAD after
  later edits that changed no scoring). The seed-1 McNemar loop covers tempo, key and metre in both arms
  (`exp/x12_analyze.py:53-67`); this is Table T3 row 1. The all-seed metre and duration counts are prose-only
  (`exp/x12_analyze.py:70-73`); these are rows 2 and 3. In the structured arm metre comes from the preset, so its
  seed-1 metre score is met by construction (the ceiling above).

**Post hoc, exploratory: genre** (`exp/posthoc_genre.py`; deviation 12). Genre could have separated the arms, but it
was not a scored constraint. The project metadata shows what the offline parser did. It read tempo, key, metre and
duration from the template prose. But it produced the requested genre preset in only 6 of 24 briefs at seed 1 (18 of
72 over seeds 1-3). One of the six, B12, requested `progressive_trance`, the parser's default. So the parser recognised
only 5 of the 23 non-default genre names. The other 18 fell back to the default preset. For example, "Jig
instrumental in F# major ..." gave a progressive_trance project with a four-on-the-floor drum engine. The structured
arm got 24 of 24. On genre the arms therefore differ (exact McNemar, b = 18, c = 0, p = 7.6e-6, mid-p 3.8e-6, post hoc and unadjusted; difference 0.75,
Newcombe 95% (method 10, computed by `docs/lab/paper/exp/posthoc_genre.py` at aee015257, not the stats library) 0.51-0.88). The preregistered X2 result stands. But it should be read as "tied on the scored attributes;
different on the unscored genre".

X2 does not show adherence for free-form prose or for LLM-written plans. A separate observation comes from a different
evidence class and is only exploratory. The P1a pilot (Section 6.12 (old manuscript Section 5.11)) found a brief attribute lost in the LLM
plan path: a default `Tempo: 120 BPM` line overrode the tempo stated in the prose. That defect was fixed after the pin
(Section 4).

### 6.3 X3: Parameter control (RQ16, RQ03)

**`density`** is exposed by 6 strategies, all `contour_*` lead engines. It is an **integer** parameter (catalog: min
1, max 4). Our preregistered levels 0.2-0.8 were mapped onto that range as 1.6, 2.2, 2.8 and 3.4. The engine
truncates these to 1, 2, 2 and 3 without warning (deviation 13). The test therefore sampled three integer levels and
never level 4. Levels 0.4 and 0.6 gave identical output in every strategy and seed. Over the sampled levels, all 6
strategies had Spearman ρ ≥ 0.8 between level and notes per bar (ρ 0.88-0.89; Wilson 0.61-1.00). The means were about
3.3, 6.3 and 9.35 notes per bar. The change from the lowest to the highest sampled level was 12.5 to 51.5 times the pooled
between-seed SD. The "step function" of our first draft is this truncation, not a property of the engine. The test
does not establish whether `density` gives finer control than its four integer settings.

*Post hoc, exploratory* (`exp/posthoc_x3_levels.py`, pinned binary, offline, seeds 1-3, 8 bars): the integer levels
1-4 give four distinct outputs in every strategy, at about 3.2-3.5, 6.1-6.6, 9.2-9.5 and 12.0-13.0 notes per bar
(ρ 0.97-0.98). Values 1.6 and 1; 2, 2.2, 2.8 and 2.99; and 3.4 and 3 give byte-identical output.

**`energy`** (6 drum strategies, range 0-1; exploratory, deviation 2):
- Notes per bar: ρ ≥ 0.8 in only 1 of 6 (ρ 0.26-0.89; two of the five that failed were close, at 0.79 and 0.76). The ρ endpoint ignores magnitude. The one "passing" strategy,
  `drums_ambient_pulse`, changed by 0.125 notes per bar (2%). `drums_four_on_floor` changed by 2.2 notes per bar
  (19%) and "failed". Across the six strategies, the change from the lowest to the highest level was 1-19% of the
  starting density. That is 0.5 to 9 times the pooled between-seed SD (`drums_ambient_pulse` has no seed variation).
  `drums_rock`, for example, went from 13.6 to 14.6 notes per bar.
- Mean velocity: ρ ≥ 0.8 in 0 of 6.
- Post hoc, every value from 0 to 0.5 gave byte-identical output in all six strategies. The 11 values 0-1.0 gave only
  2 to 4 distinct outputs per strategy. `energy` acts as a few thresholds, mostly above 0.5.

Measured in isolated 8-bar previews, `energy` is a weak, thresholded control of density. It showed no steady control of velocity (ρ of at least 0.8 in 0 of 6 strategies).
Velocity and timing, with articulation, carry performance variation (Gillick et al. 2019; Cancino-Chacón et al. 2018;
Oore et al. 2020). X3 did not measure articulation, so its link with `energy` is not known. A
monotone response, where it exists, is not evidence that the change is musically useful. In a deterministic engine,
explicit parameters make attributes settable and measurable by construction: each accepted value maps
deterministically. The distinct levels are not stated to the plan author. Many X8 plans wrote energy values at 0.5
or lower, where X3 found drum output identical in isolated previews (count not recomputed from a committed result
file; section ENERGY feeds the drum `energy` parameter only where no PARAM energy is given, and how many drum parts it
reached was not checked). The targets they meet are
style- and tempo-relative ranges set by hand.

### 6.4 X4: Transactional edit safety (RQ07)

X4 used 8 workspaces (briefs B01-B08, prose arm, seed 1) and 10 cases per class per workspace, in a fixed order:
controls, then stale, then invalid, then locked. Control, stale and locked edits each changed one note's velocity by a
random nonzero amount (-20 to +20, drawn per case and kept within 1-127). Invalid edits made no velocity change.
Instead they injected one of 10 field or id faults. So the stale and locked classes differ from the controls only in
their fault. Every commit came from one command-line principal. No AI actor and no actor or permission distinction was
exercised.

**Table T4.** X4 results.

| Class | n (workspaces) | Refused, state unchanged | Fault types | Refusal paths (exit, code: cases) |
|---|---|---|---|---|
| Stale base revision | 80 (8) | 80; all 8 workspaces | 1 (older token, whole older score) | exit 7 `ws.service.stale`: 80 |
| Locked track | 80 (8) | 80; all 8 workspaces | 1 (edit to a track flagged locked) | exit 7 `ws.service.locked`: 80 |
| Invalid content | 80 (8) | 80; all 8 workspaces | 10 (7 out-of-range fields, 3 id faults) | exit 4 `ws.command.param`: 56; exit 5 `ws.envelope.ids`: 24 |
| Control (valid edit) | 80 (8) | 80 accepted, state changed | 1 (one velocity change) | - |

All 41 lock-setup steps succeeded, and `validate` returned 0 for every workspace at the end. These are outcomes of
deterministic checks over enumerated cases. So we report counts and coverage rather than rates. The 240 faults
exercise 12 fault types and four refusal paths: the stale check, the lock check, the score reader's range checks and
the envelope id check. The cases are sequential within a workspace, and the lock set accumulates. So they are not 80
independent trials per class. The analysis plan's Wilson intervals treat them as such; they are kept only in the run
outputs (deviation 15).

What the three fault classes test is narrower than their names:
- **Stale:** each stale edit is a whole older score plus one velocity change, sent with the older revision token. It
  would also revert every intervening commit. So any check (token equality or content comparison) refuses it. No
  stale-but-non-conflicting edit was sent. So X4 does not test whether a stale check refuses too much.
- **Locked:** the lock is a flag (`locked: true`) carried inside the submitted whole score. Not tested: a commit that
  clears the flag and edits in the same request, a `lock_change` from a non-person actor, and edits to an unlocked
  track while another track is locked.
- **Invalid:** 56 of the 80 invalid edits are out-of-range field values (pitch 128 or -1, velocity 0 or 128, duration
  ≤ 0, start < 0), refused by the score reader with exit 4 (`ws.command.param`). These are schema or range checks,
  not semantic faults. If only exit codes 5 and 7 counted as refusals, the invalid class would be 24 of 80. The 56
  exit-4 cases return `ok: false` with an explicit code, which meets the preregistered rule.

So X4 shows three refusals and one acceptance. The command line refused whole-score replacements sent with a non-head
token. It refused edits to tracks flagged locked in the submitted score. It refused schema-invalid scores. It accepted
one kind of valid edit. All controls ran before any lock existed, so X4 does not test false refusals under locks (RC1 entry E06 did later for one-note edits; Section 9.2, limitation 6). Scope:
single process, sequential commands, one machine, command-line path only. Concurrent writers, crash recovery, and the
studio and MCP paths were not tested.

### 6.5 X5: Roundtrip compile → decompile → compile (RQ08)

The main X5 finding is an engine defect that the roundtrip exposed. The engines emit same-pitch overlapping notes on
one track. A standard MIDI file cannot pair such notes unambiguously, because a note-off does not say which same-key
note it ends. They did so in 22 of the 24 generated projects. That is 2,505 of the 57,529 canonical note events of all
24 projects (4.4%), from 24 to 302 events per affected piece (median over all 24 projects 84.5; 1.8-6.2% of an
affected piece's events). MIDI export rewrites these overlaps without a count (Section 2.9 (old manuscript Section 3.8)). The decompiler drops them with
a counted warning. A breakdown by engine was not computed. The MGL fixtures are a weaker test. Their roundtrip mostly
exercises explicit-note serialisation (below), so their 19 of 20 says little about the engines.

**Table T5.** X5 results.

| Material | Identical canonical note events | Preserved fraction (median; minimum) |
|---|---|---|
| MGL-authored fixtures (serialisation only) | 19 of 20 | 1.0; 0.993 |
| Projects made by `generate` | 2 of 24 | 0.954; 0.938 |
| All | 21 of 44 (Wilson 0.34-0.62) | |

**What is lost** (post hoc, `exp/posthoc_x5_losses.py`; deviation 14). Across the 23 non-identical roundtrips, 2,521
note events were lost and none were added. All 2,521 lost events overlap another note of the same pitch on the same
track. The decompiler drops same-pitch overlapping notes, whose note-offs a standard MIDI file cannot pair
unambiguously. In `02_long_watch` this is 16 pad notes. In the five largest generated losses it is 302 (B01), 245
(B17, B23), 210 (B04) and 171 (B07). The decompiler reports these drops. A warning `mgl.decompile.overlap` states the
number of dropped notes, and over the 23 pieces its counts sum to exactly 2,521. Our run log, however, kept only a
300-character tail of the decompiler output, which cut that warning off. The first draft attributed the
losses to recorded engine tracks, metadata entries and chord splits. That attribution was wrong. `01_ignition` gets
the same "recorded engines kept" note and is identical. Chord splits act on chord symbols, not note events. We
re-captured the full messages post hoc with the pinned binary. The re-run decompiled files are byte-identical to the
run's in 44 of 44.

The losses are therefore reported by the decompiler, but only as a count in a warning. The preregistered
categorisation of reported unsupported semantics was not done in the run. For the MGL fixtures, the roundtrip mostly
exercises explicit-note serialisation, because the decompiler writes recorded engine output back as explicit notes.
The preregistered MIDI export and re-import roundtrip and the tempo and metre map comparisons were not run. Measuring
loss after canonicalization follows score-diff and optical music recognition work. There, normalizing encodings to a
canonical form makes differences countable (Foscarin et al. 2019; Hajič et al. 2016; Mayer et al. 2024). Such counts
differ between diff tools and between metrics, and they only moderately track human-judged severity. So our counts
hold for one canonical comparison (note events) only. That work does not concern generator roundtrips.

### 6.6 X6: Metric behaviour under predeclared perturbations (RQ13)

X6 replicates the tests of the earlier MG-287 study on new material: the 24 prose-arm pieces at seed 1. The
perturbations were tempo ×1.3, velocity ×0.82, transposition +5 semitones and a within-track pitch shuffle (seed
20261203). A metric passes invariance if at least 90% of pieces change by at most 0.05. It passes known groups if at
least 70% of pieces are lower after the shuffle, with Wilcoxon p ≤ 0.05 (Holm over metrics) and r < 0.

**Table T6.** X6 results.

| metric | invariant to tempo / velocity / transpose (≥ 90% within 0.05) | shuffle: lower / n | mean change | r | Holm p | known-groups pass |
|---|---|---|---|---|---|---|
| melody.phrase_development | yes / yes / yes | 19/24 (5 unchanged) | -0.105 | -1.00 (over 19 non-zero) | < 0.001 | yes |
| melody.leap_recovery | yes / yes / yes | 22/24 | -0.128 | -0.93 | < 0.001 | yes |
| harmony.chord_tone_ratio | yes / yes / yes | 24/24 | -0.442 | -1.00 | < 0.001 | yes |
| melody.stepwise_ratio | yes / yes / yes | 24/24 | -0.256 | -1.00 | < 0.001 | yes |
| melody.motif_recurrence | yes / yes / yes | 24/24 | -0.223 | -1.00 | < 0.001 | yes |
| melody.interval_entropy | yes / yes / yes | 3/24 | **+0.078** | +0.83 | < 0.001 | misassigned (rises, as an entropy should) |
| rhythm.accent_alignment | yes / **no (11 of 24 within 0.05)** / yes | 0/24 (24 unchanged) | 0 | - | 1 | misassigned (rhythm metric) |
| interval.gap_fill | not measurable through the CLI (39 of 110 metrics reported; deviation 5); later build c1605ffea8: | 0/24 | +0.482 | +1.00 | < 0.001 | no (rises) |

In summary: **5 of 5 testable pitch metrics passed** the known-groups test. RC1 later marked four of them (all but `harmony.chord_tone_ratio`), and `melody.interval_entropy` and `interval.gap_fill`, as invalid until fixed (E64, Section 7.1). Our analysis plan misassigned 2 metrics.
One metric was not measurable. The Wilcoxon test drops zero differences. So phrase development's r = -1.00 is over 19 pieces;
5 of 24 did not change.

Readings:
- **Interval entropy** rises when pitches are shuffled, as an entropy measure should. Listing it among the metrics
  that "should drop" was a design error in our analysis plan. We report it as it is.
- **Accent alignment** cannot change under a pitch shuffle, because it is a rhythm metric. MG-287 had already reported
  it unchanged. Listing it among the metrics that "should drop" was the same kind of design error (deviation 10). It is
  not invariant to velocity scaling: 13 of 24 pieces moved by more than 0.05. In MG-287, its 36 pieces stayed within
  tolerance (maximum change 0.046). This replication is a partial failure for velocity invariance.
- **A low bar, and a confound.** A full within-track pitch shuffle is a blunt manipulation. Engines that place chord
  tones on strong beats make chord-tone ratio easy to lower. The base was analysed from the original file, and every
  perturbation from a re-serialised file. The run had no identity re-serialisation (null perturbation) and no graded degradation. An identity control added later (build c1605ffea8) moved no metric in 24 of 24 pieces, and the formula gives accent alignment's velocity change within 0.001 in every piece, so that failure is not a serialisation effect. The material is also narrow: 19 of the 24 pieces share one preset.
- **Agreement with MG-287:** leap recovery passes here but failed in MG-287 (19% lower). Phrase development passes
  here (79% lower) but narrowly failed there (69%). Material, n and generator differ. Of our 24 pieces, 19 share one
  preset (`progressive_trance`), so genre diversity cannot explain the difference. For phrase development the gap is small: 25 of 36 pieces there (the 70% rule needed 26) against 19 of 24 here, and 11 and 5 pieces did not change at all. For leap recovery the earlier study offers a reading, not a tested cause: on its 36 constructed pieces, a random pitch order produced more recovered leaps than the original (`engineering/metrics-studies/validity-study.md` Section 3). Both sets were later run through one build: the pieces are the cause (`research-review-audit/rp673-mg287-x6.md`). The 11 unchanged pieces start at 0 and cannot fall, so the earlier set could not pass on phrase development.

These are construct checks only. No metric here is a quality measure.

### 6.7 X7: Pareto vs a single score (RQ14)

For each brief, the pool was 10 prose-arm generations (seeds 1-10). They were scored on five objectives: chord-tone
ratio, motif recurrence (later marked by E64, Section 7.1; all candidates here were scored in one form, as projects), groove consistency, role separation, and the negative of register collisions. Register
collisions are pitch-range overlaps and part crossings in the score. Tuning of pitched drums and spectral masking after
rendering are outside the measure.

The composite score is the `analyze` composite: a fixed weighted sum over the analyzer's metrics, with a weight
profile chosen by the project's genre preset. Because of the genre fallback (Section 6.12 (old manuscript Section 5.2)), 190 of the 240
composites used the `progressive_trance` profile. Its weights were never varied.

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

Read with these references, the composite's top 3 could not be told apart from a random ranking in how many non-dominated candidates it kept.
This does not show that the two are equal. The composite agreed only moderately with weighted sums of the five objectives. It agreed somewhat less
than two random weightings agree with each other. The τ endpoint compares different objectives: the composite's
metrics and weights against the five X7 objectives. It does not measure how much the composite depends on its own
weights. With weakly correlated objectives and only 10 seeds, nearly every candidate is non-dominated. Nondominated
selection returns a set of trade-off alternatives, where a weighted sum returns one point per weighting (Akhter et al.
2026; Freitas and Guimarães 2011). Musically relevant objectives can conflict (Freitas and Guimarães 2011; Jaques et
al. 2017, measured across training variants rather than within a candidate pool). Here, though, the correlations were
small. Nondominated selection with diversity maintenance can retain trade-offs that one fixed weighted sum discards.
But it does so only when a few objectives genuinely conflict and the pool is large enough to populate the front. X7
missed that condition (nearly unrelated objectives, pools of 10, composite weights never varied). So it shows nothing
that a few weightings would miss. X7 does not show that Pareto search finds better music. Because most candidates are
non-dominated, Pareto filtering is also of limited use on pools this small. This is consistent with Allmendinger et
al. (2022), where the share of non-dominated solutions grows quickly with the number of objectives.

### 6.8 X8 detail

All values are from `exp/x8-results.json` and `exp/x8-results.md` (generated by `x8_analyze.py`), with three
exceptions. The repair-turn and code-distance paragraphs come from the MG-286 `cells.jsonl`, `real-run-meta.json` and
git (post hoc, pass 3). The Claude repair-turn and tool-call counts were re-checked on 2026-12-22 from a committed copy; the Qwen counts and the generation timestamps cannot be re-verified, because their source files were lost (deviation 23). The code-distance paragraph comes from git and can
still be checked. Table T14 and the failure classes below it also use the committed corpus census and MGL error
taxonomy (added 2026-12-09 from REV-04). The plan is `exp/x8-plan.md`. Binaries: `midigenesis.exe` d5590d71...f67b7 and `midigenesis_ws.exe`
69333a75...e83371, both hash-verified and not rebuilt. Only `midigenesis.exe` was run. Plan commit 0f939fec
(2026-12-03T18:53:39-05:00). First command 23:54:48Z, last 23:55:14Z. 1,036 commands, 0 with a non-zero exit. 0 USD and
0 provider calls; the run and analysis scripts contain no provider or network path. 187 inputs hashed (183 plans, two
`cells.jsonl` files, the MG-286 comparative report and the prompt set).

**Inputs per arm.** Recorded cells / accepted / plan files / plan sha256 equal to the record: Claude direct 56 / 54 / 54
/ 54; Claude with tools 55 / 55 / 55 / 55; Qwen direct 59 / 46 / 46 / 46; Qwen with tools 59 / 28 / 28 / 28 (229 cells,
all keys unique). Qwen direct and Qwen with tools include 4 seed-99 cells each from a first pass (4 and 3 accepted).

**Denominator flow and failure classes** (added 2026-12-09 from REV-04; post hoc). Table T14 follows the 229 recorded
cells to the plans each measure uses. It is the source-cited form of Table 7 of the old manuscript (Section 6.12). Rows come from
`docs/lab/research-review-audit/rev04-x8-disclosure.md`, sections 3 and 3a. File abbreviations: x8 =
`exp/x8-results.json`; census = `docs/lab/engineering/rounds/round6/results/corpus-census.json`; taxonomy =
`docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json`. "Lost" marks counts read from the raw MG-286
record before its loss (deviation 23); the Claude counts were re-checked on 2026-12-22 from a committed copy, and the Qwen counts cannot be re-verified.

**Table T14.** X8 denominators per arm (Claude direct / Claude tools / Qwen direct / Qwen tools).

| Step | All | By arm | Source |
|---|---|---|---|
| Recorded cells (one model answer each) | 229 | 56 / 55 / 59 / 59 | x8:6, 12, 18, 24; x8:2947 (229 unique keys) |
| Failed, no plan | 46 | 2 / 0 / 13 / 31 | recorded minus accepted (x8:6-25); census:25 (`status_failed` 46) |
| - with no compiler diagnostic | 37 | 0 / 0 / 37 across the two Qwen arms | taxonomy:375-379; both Claude failures carry a diagnostic (taxonomy:404-408) |
| - ended on a compiler diagnostic | 9 | 2 / 0 / 7 across the two Qwen arms | taxonomy:375-379; taxonomy:404-413 |
| -- syntax (`mgl.parse.*`) | 4 | 0 / 0 / 4 Qwen | taxonomy:91-131 |
| -- unknown name (engine, parameter, instrument) | 3 | 0 / 0 / 3 Qwen | taxonomy:49-66, 177-215 |
| -- other checks (`mgl.compile.engine_failed`, `mgl.patch.overlap`) | 2 | 2 / 0 / 0 / 0 | taxonomy:68-87, 135-152 |
| Accepted by the earlier harness, after up to two repair turns | 183 | 54 / 55 / 46 / 28 | x8:7, 13, 19, 25 (`recorded_ok`); census:7-15 |
| - with no repair turn | 48 | 0 / 14 / 6 / 28 | Claude re-checked, Qwen lost; `archive/review-wave2/fact-audit-D.json:877` (git history, 9b6750ccc) |
| - after one repair turn | 77 | 12 / 41 / 24 / 0 | Claude re-checked, Qwen lost; as above |
| - after two repair turns (beyond the product's limit) | 58 | 42 / 0 / 16 / 0 | Claude re-checked, Qwen lost; as above |
| Scored in measure 5 (seeds 2026 and 7) | 176 | 54 / 55 / 42 / 25 | x8 measure 5 `realised`: 28+26, 30+25, 23+19, 13+12 (x8:1776, 1798, 1820, 1842, 1864, 1886, 1908, 1930) |
| Seed 99, measures 1-4 and 6 only | 7 | 0 / 0 / 4 / 3 | 183 - 176 by arm |

The committed files do not split the 37, or the 7 coded Qwen failures, between Qwen direct and Qwen tools: the
taxonomy splits by source (`mg286-qwen` covers both Qwen arms), not by arm (rev04 section 3). The codes of the 9 coded
failures follow by elimination (rev04 section 3a). The local provider has 9 records with a diagnostic
(taxonomy:387-391). Two belong to the earlier pilot P1 (`docs/lab/p1`, before RC1), not X8: `mgl.sem.duplicate_name` (Q1) and `mgl.arr.too_many_tracks` (Q3)
(`docs/lab/p1/RESULTS.md:14, 16`). The other 7 are X8's Qwen failures: `mgl.parse.expected` 1 and
`mgl.parse.unexpected_token` 3 (taxonomy:91-131), and `mgl.sem.unknown_engine` 1, `mgl.sem.unknown_param` 1 and
`mgl.arr.unknown_instrument` 1 (taxonomy:49-66, 177-215). The two Claude failures are both in Claude direct
(x8:12-13 shows none in Claude tools). Their codes are `mgl.compile.engine_failed` 1 (taxonomy:68-87) and
`mgl.patch.overlap` 1 (taxonomy:135-152). All 9 coded failures came at a repair turn, none on the first turn, and none
had a next turn: each code has an empty `first` field and a `repair` count (taxonomy:72-215). The derivation assumes
one record per code attempt; the totals agree at 13 attempts and 13 records with a diagnostic (taxonomy:381-396). The
committed codes name an engine, a parameter and an instrument, not a theme. Why the 37 failed, and that the 4 syntax
failures followed truncated earlier turns, rests only on the lost error strings.

**Repair turns** (added in pass 3; post hoc). In the MG-286 `cells.jsonl`, `repairs` counts the further attempts after
a plan the compiler rejected. The benchmark's real-arm loop (`bench::generateRealArm` in
`src/evolution/comparative_benchmark.cpp` at d1a4b24a) increments it before each new attempt. It sends the compiler
diagnostics back with "Answer again with the complete corrected MGL 1 document only", for at most `maxRepairs = 2`
(`real-run-meta.json`: `"repairs": 2`). For direct cells, `requests` = `repairs` + 1. In the tool arms the model could
also call `mgl_check` (parse and compile with the cell seed) inside the tool loop. That call is not counted as a
repair. A tool-loop failure ended the cell without a repair turn. The product's song-session planner allows one repair
turn (`kMaxLlmPlanRepairTurns = 1` in `include/midigenesis/orchestration/llm_song_plan.h` at f30c9b8d). Accepted cells
with 0 / 1 / 2 repair turns: Claude direct 0 / 12 / 42; Claude with tools 14 / 41 / 0 (6 of the 14 with tool calls);
Qwen direct 6 / 24 / 16; Qwen with tools 28 / 0 / 0 (all 28 with tool calls); in all 48 / 77 / 58. Within the
product's limit of one repair turn, 125 of the 183 were accepted. The harness's repair message carried full
diagnostics with hints. The product's carries only codes and locations, without the rejected plan. So this figure does
not estimate how often the product would accept these plans. Table T15 sets the two side by side
(`docs/lab/research-review-audit/rev04-x8-disclosure.md`, section 3b).

**Table T15.** Repair turns in the X8 harness and in the product.

| | X8 harness (MG-286 `real_validation bench`) | Product at the pin |
|---|---|---|
| Repair turns allowed | 2 (`maxRepairs = 2` at d1a4b24a; run meta `"repairs": 2`, lost) | 1 (`kMaxLlmPlanRepairTurns = 1`, `llm_song_plan.h:49` at f30c9b8d) |
| Repair content | full diagnostics with hints | diagnostic codes and locations only, without the rejected plan (`llm_song_plan.cpp:161-165` at f30c9b8d) |
| Accepted with 0 / 1 / 2 turns | 48 / 77 / 58 (the Claude part re-checked from a committed copy, the Qwen part lost; `archive/review-wave2/fact-audit-D.json:877`, git history, 9b6750ccc) | not measured |

Three consequences follow (rev04 section 3b). The 58 accepted after two turns would have been refused by the
product's turn limit. The 77 accepted after one turn were within the product's turn limit but not under its repair
content, so neither the 77 nor the 125 (48 + 77) estimates what the product would accept. X8 is conditioned on the
harness's acceptance: it measures what the pinned build does with accepted plans, not an acceptance rate of the
product or the models.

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

**Compiler messages on accepted plans** (warnings and notes, no errors; the pinned build has no engine fallback):
Claude direct `mgl.arr.instrument_role` 26, `mgl.compile.unrealized` 38, `mgl.sem.role_mismatch` 5; Claude with tools
16, 23, 5; Qwen direct 3, 5, 2; Qwen with tools 6, 13, 2. Each `mgl.compile.unrealized` count equals the number of
plans carrying the note (energy-ramp ends and cadence goals validated but not generated).

**Roundtrip.** Median preserved fraction 1.0 in every arm; minimum 0.989209 (Qwen with tools). The 8 lost note events
come from qwen_local-llm-tools_P012_2026 (275 of 278 kept, 3 overlaps dropped) and qwen_local-llm-tools_P025_7 (3,061
of 3,066 kept, 5 dropped); none was added.

**Census rule.** If a realisation has no same-pitch overlap within any track, MIDI export versions 1 and 2 are equal.
The CLI bytes are then compared with the recorded hash directly (181 plans). Otherwise a Python re-encoder is used (2
plans). It is trusted only because in version-2 mode it reproduced the CLI bytes for all 183 realisations. The CLI
version-2 bytes of those 2 plans equal the recorded hash in 0 cases, as expected. Drift rows 0; not comparable 0.

**Table T7.** Stated attributes, satisfied / cells with the attribute stated (ITT) and / realised cells (PP).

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

**Table T8.** Paired counts within provider, prompt and seed (n, b = LLM only, c = proxy only). Key against P-text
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
0.6522, 2/45 (one plan without notes left out); Qwen tools 0.9894, 0.8518, 0/28; P-text (2026) 0.9777,
0.8962, 0/30; P-hint (2026) 0.9777, 0.9319, 0/30.

**Table T9.** MGL construct usage (plans using / plans). MOTIF and RHYTHM are required sub-clauses of THEME, and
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

**Same-team repetition.** A separate read-only review ran in an agent session. Its working note is not in the
repository, and its fixes are commit 660fa39a. By its own report, which cannot be verified from the repository, it did
four things:
- it reran `x8_analyze.py` and obtained byte-identical `x8-results.json` and `x8-results.md`;
- it recompiled 10 randomly drawn plans plus 3 Qwen direct plans and 1 overlap plan twice in separate processes (all
  pairs byte-identical and equal to the run's hashes);
- it repeated 3 roundtrips (values equal to the run's);
- it checked the plan's commit order and the input counts, and that no measure, arm, exclusion or test departed from
  the plan.

Its presentation fixes are applied above and in Section 6.12 (old manuscript Section 5.8): post hoc labels, removal of tempo p values
against P-text, one key p per pairing, b and c counts and the parser-coverage reading.

### 6.9 Earlier negative results

Two earlier computational studies in the repository ran under their own protocols, not under this paper's analysis
plan. We report them because they are negative. Negative findings delimit hypotheses only for the configurations
tested (Dacrema et al. 2019; Melis et al. 2018; Musgrave et al. 2020).

**MG-286 offline benchmark (tuning set, 0 USD; the offline arms of the plan benchmark whose real-provider arms X8
replays).** Arm A1 (MGL with algorithmic critique) was compared with arm A0 (the earlier procedural generator) on the
primary objective O3 (`longform.energy_arc_fit`). The mean difference was -0.152 with r = -0.920 (record of 2026-11-30; the record made again on 2026-12-06 gives -0.151 and -0.923), and the
Holm-corrected test rejected the null. The direction was **opposite to the preregistered hypothesis H2**. Removing
critique (A2 vs A1) gave an O3 difference not distinguishable from zero (+0.012 over 87 pairs from 29 prompts, 95% interval over prompts -0.009 to +0.042, record of 2026-12-06). In a later exploratory test (2026-12-23, ungated build, 24 made-up songs, 80 proposals per arm), critic-guided search raised the shared score less than random search did: -0.111 [-0.147, -0.077] (`research-review-audit/partly-met-1223.md`). Objectives O1 and O2 were unknown for the MGL
arms because they had no chord map. The sealed holdout evaluation of that protocol was never run. The critique fitness
of arm A1 includes two metrics that MG-287 later found gameable (leap recovery and accent alignment). So this result
is also partly circular. None of the experiments X1-X8 tests revision; a later post hoc comparison of plan repair with fresh plans is in Section 9.6. The literature supports bounded revision only
with a sound deterministic check the reviser cannot edit. Even then, gains depend on the model, and resampling is a competitive baseline in code and math studies. In text tasks with stacked constraints, resampling beat revision when the feedback was strong and did poorly when it was weak (Ferraz et al. 2024). For two small models at six constraints it fell behind repair with located tool feedback and past examples (36.3% against 49.2%, and 6.8% against 23.6%; Zhang et al. 2025b). The product's reviser instead reseeds a window against the window's
distance from the song's own median (`src/orchestration/revision_specialist.cpp:192-214`,
`src/analysis/localization.cpp:136-147`). The default studio session runs one pass. The multi-round loop runs only in
tests. This is the pinned build's behaviour. Section 4 (Table T2) lists a later change of the documentation and a later product route.

**MG-287 metric validity study.** The material was 36 original synthetic pieces in three styles, plus the MG-286
tuning report. No human data was used. The study recorded **11 failures**:
- O3 `longform.energy_arc_fit` was unknown on all 36 pieces (counted as failures).
- Known groups (pitch shuffle): phrase development failed (25 of 36 lower, one short of the 70% rule; the 11 unchanged start at 0 and cannot fall); gap fill failed in the wrong
  direction (33% lower, mean +0.262, r +0.67); leap recovery failed (19% lower, r +0.29, p 0.15). Chord-tone ratio
  passed (100% lower, mean -0.456).
- Gaming (single-metric random mutation, 40 proposals, 6 pieces): leap recovery (mean +0.232, maximum +1.000) and
  accent alignment (+0.159) were gameable, while other metrics moved slightly down. Phrase development and gap fill
  were inflatable (+0.222, +0.150). Both gameable metrics are part of the MG-286 critique fitness.
- Rank stability of the MG-286 arm rankings, after a re-run: bootstrap agreement O1 0.55, O2 1.00, O3 0.51, O4 0.81,
  O5 0.49. After a later re-run on the MG-894 build: O3 0.36, O4 0.88, O5 0.41, with O1 and O2 unchanged. In both,
  only O4 gave a stable full ranking. O2 covers two arms that tie, so its 1.00 shows no stable order.

Its conclusion was that every studied metric remains a diagnostic and none is a quality proxy. Under strong
optimization pressure, a proxy can rise while the target falls (Gao, Schulman and Hilton 2023a; Jaques et al. 2017).
MG-287 applied only weak pressure (40 random single-metric mutations). So it shows that two metrics can be inflated,
not that optimizing them harms anything. The product's evolutionary search, however, iterates selection on such
metrics. So exploitation remains a live risk there. In an exploratory run on a later build (a9fe87a1e0, not gated; RP-567) a lead of two alternating
pitches scored above at least 99% of 260 unselected songs in all six presets; the rule of the campaign guard rejects it. The unknown values above change how the remaining results can be
read (Sterne et al. 2009). The unstable bootstrap rankings above show that point comparisons of these metrics need
interval estimates (Agarwal et al. 2021).

### 6.10 Claims-versus-code audit

After the first draft, the paper's statements were read against the code. This was a check of the paper rather than
of the product. **Method.** A separate planning session listed every place where a statement in the manuscript, an
argument node or the analysis plan rested on design text, documentation or node wording. It re-read the cited code on
the main branch of the day (inventory and re-reads at commits f008bc68 to b7fdcf55). The research lead added items from
the literature review rounds and from its own code checks. Each item names the statement, the code locations and the
fix. The numbered item list is kept in `docs/lab/round6/paper-code-mismatches.md`.

**Result.** The audit found 23 items. Three extend earlier ones, so there are 20 distinct issues. Two further items, 24
and 25, were added on 2026-12-04 UTC from the X8 analysis (Section 4). The 23 items fall into four groups:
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

Every item except one is now stated in the manuscript for the pinned build. The exception (item 17) concerns how work
not yet gated is cited, and no sentence depends on it. Engineering has since fixed 20 of items 1-23 on the main
branch (items 8 and 13 among them, in part), and items 24 and 25. Items 6 and 12 are fixed in documentation, and item 12
later also by a product route. Items 16 and 17 need no code change (a cross-compiler signal and a citation rule). Item
1 is stated rather than fixed, because the album layer was merged after the pin (Section 4). The fixes landed on
2026-12-03 and 2026-12-04 (UTC); Table T2 dates each by commit. No item changed an X1-X7 number. The experiments ran
on the pinned build, and no X number depends on a corrected statement. The audit is itself a finding about method.
This is a system paper whose components were first described from design documents. Once the code was read, 23
statements needed correction or scoping. That is why Section 2.9 (old manuscript Section 3) labels every component with what was read,
tested in the repository, tested here, or only observed.

### 6.11 Exploratory provider observations (Table T10)

The runs in this subsection are **exploratory**. They were not preregistered by this paper. Each used a single model
version, mostly **one run per cell**, and none is a matched comparison. None used the pinned build of X1-X7. The P1a
pilot's Claude arm ran on a build that includes a post-pin prompt fix (Section 4). The earlier engineering runs used
the builds of their time. We therefore report them as a catalogue of failure modes, not as rates. Role answers may have been
cut and discarded in these runs too; that was not counted (Section 9.2a, limitation 14); X1-X8 are unaffected. The counts are below
(Table T10). The cells differ in model, settings, prompt version and build. So the counts must not be read as
Claude-vs-Qwen, plan-vs-notes or tools-vs-no-tools comparisons. The runs come from two sources. One is the P1a pilot (the earlier pilot P1, `docs/lab/p1`, before RC1; not the P1
production lane of Section 7.4):
the product's AI song flow on four briefs from the earlier lab EP pilot. The other is earlier owner-approved
engineering runs: MG-286 real arms, MG-375 full-song windows, and MG-607 connect plus one song each. Claude spend
booked by the harness over the earlier engineering runs was about 62.24 USD (worst case for dispatches without a
result; not billed spend); the P1a Claude arm added 1.21 USD.

1. **Plans refused by deterministic checks.** In P1a, two local-model plans were refused after the product's one
   repair turn, one with seven duplicate-name errors and one that ran out of MIDI channels. In the MG-286 real arms
   (harness with up to two repair turns), 9 of the 46 failed cells ended on a compiler diagnostic (Claude direct 2; 7
   across the two Qwen arms, not split by arm); the other 37 Qwen failures carry no diagnostic (Table T14).
2. **Brief attributes lost between brief and plan.** In P1a, the plan prompt added a default `Tempo: 120 BPM` line
   when no structured tempo was given, and the model followed it over the tempo stated in the prose, so neither
   accepted local-model song used the briefed tempo. In MG-607, one song had 20 bars for a 60-second brief.
3. **Output cut off by reasoning.** Most local-model failures in MG-375 were output cut off by reasoning; reasoning
   was 148,284 of 156,372 output tokens (94.8%, pooled over the four runs; `docs/lab/p1/RESULTS.md:14-17`, stated
   as 94% at `:68`) in the P1a local arm and 7,524 of 8,208 in the MG-607 local run.
4. **Tool use depends on settings.** Role tool calls ranged from 0 (Claude at effort low in MG-375; the local model in
   P1a and MG-607) to 520 in one MG-375 run, and in that run cost rose with tool use.
5. **A misleading diagnosis tool.** An exploratory MCP trial found the diagnosis tool misleading on 2 of 4 songs.

Tool observations can ground a model's reasoning in computed facts and reduce hallucinated claims. But this was shown
for search, a calculator (one fine-tuned model) and, by small or mixed margins, interpreters. It was not shown for
note inspection (Yao et al. 2023; Gou et al. 2024; Schick et al. 2023). Tool access by itself is not enough. One
preprint studied long delegated document edits (52 domains, music notation among them). There, four GPT-family models given a basic harness with generic
file and Python tools degraded documents more than without tools, by 6% on average after 20 interactions (Laban et al. 2026, Section 4.2). In one music-analysis preprint, five audio-language models followed a tool's stated conclusion even when it was wrong.
Most failed more often as the reasoning left to them grew (Rajesh et al. 2026, Section 3). Musical diagnoses are untested, and
validators err in both directions. Recorded action-observation traces let people sort many failures like these
coarsely by inspection, but not all: in one preprint on terminal coding agents, 28% of 1,184 failed runs showed no visible
failure signal, and two authors agreed only moderately on the type of cause (kappa 0.44, "moderate" on Cohen's scale, 60 runs; Zhao et al. 2026). Automated attribution to a specific step is still unreliable (Cemri et al. 2025; Zhang et al. 2025a).
None of this tests whether tools help.

<!-- source: manuscript.md at commit 738e97a45 (before the REV-16 split), heading "Appendix B. Exploratory provider-run counts" -->

**Table T10.** Counts behind the failure modes of Section 6.12 (old manuscript Section 5.11). Each cell is one configuration, mostly one
run. Cells differ in model, settings, prompt version and build, so no row may be compared with another. Role answers
may have been cut and discarded in these runs; that was not counted (Section 9.2a, limitation 14).

| Run | Model and settings | Outcome counts | Tool calls | Cost |
|---|---|---|---|---|
| P1a, 4 briefs | Qwen 3.8-27b, local, before engineering proposal EP-25 | 2 of 4 plans refused after one repair turn; 0 of 2 accepted songs at the briefed tempo (both 120 BPM); both at target length for the tempo used | 0 role tool calls; reasoning 148,284 of 156,372 output tokens (94.8%; `docs/lab/p1/RESULTS.md:14-17`, 94% at `:68`) | 0 USD |
| P1a, 2 briefs | Claude Opus 5.5, effort medium, after EP-25 | 2 of 2 plans accepted on the first attempt, at the briefed tempo and length | 31 and 36 role tool calls | 1.21 USD together |
| MG-286 real arms (one sample per cell, matched subset of tuning prompts) | Claude, direct MGL | 54 accepted, 2 failed | - | part of the total below |
| | Claude, 2 MGL tools | 55 accepted, 0 failed | 86 (re-checked from the committed copy of the Claude record) | |
| | Qwen, direct MGL | 46 accepted, 13 failed | - | 0 USD |
| | Qwen, 2 MGL tools | 28 accepted, 31 failed (`cells.jsonl`; the first revision said 30) | not recorded here | 0 USD |
| MG-375 (140 full-song windows) | Claude, effort low, tool-use variant | 132 merged, 2 quarantined, 6 failed | 0 | |
| | Qwen, plan-only / tool-use | 104 / 70 of 140 merged; failures mostly output cut off by reasoning | 391 (tool-use) | 0 USD |
| | Claude, effort medium, 10 curated tools, plan-only / tool-use | 140 / 140 of 140 merged (one run per variant) | 520 (tool-use) | 9.46 / 21.72 USD |
| MG-607 (connect plus one AI song) | Claude | 22 role calls, 1 proposal applied; 20 bars for a 60-second brief | 35 | |
| | Qwen | 10 requests, 2 proposals applied; 30 bars; 7,524 of 8,208 output tokens reasoning | 0 | 0 USD |

Claude spend booked by the harness over the earlier engineering runs was about 62.24 USD (worst case for dispatches
without a result; not billed spend); the P1a Claude arm added 1.21 USD.

### 6.12 The main paper's Section 5 as written before 24 December 2026

Copied word for word from the main paper on 2026-12-24, before the main paper's section was shortened. Unprefixed section, slot, table, item and limitation numbers in it are those of the main paper at commit c2afc8fc9a.

All preregistered numbers come from run outputs listed in the artifact manifest; post hoc numbers come from separate
scripts over the saved outputs (technical report Section 6). Metrics are diagnostics, and no result says how the music sounds.

**Reading the planned set.** All results below are exploratory and descriptive. X1 and X4 checked generic
properties: a seeded generator repeats, and standard revision, lock and schema checks refuse what they check. X2, X3
and X7 had a ceiling or a floor built into their design that we did not see when the plan was written. Their
informative findings are post hoc, labelled as such, and support no claim beyond description. Section 5.9 lists each
design limit with a planned rerun.

#### Main paper 5.1: X1: Determinism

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

#### Main paper 5.2: X2: Brief-constraint adherence, prose vs structured (offline parser)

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

#### Main paper 5.3: X3: Parameter control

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

#### Main paper 5.4: X4: Transactional edit safety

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

#### Main paper 5.5: X5: Roundtrip compile, decompile, compile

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

#### Main paper 5.6: X6: Metric behaviour under predeclared perturbations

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

#### Main paper 5.7: X7: Pareto vs a single score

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

#### Main paper 5.8: X8: Recorded LLM-written plans on the pinned build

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

#### Main paper 5.9: Design limits of X1-X7 and the planned reruns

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

#### Main paper 5.10: Earlier negative results

Two earlier studies in our repository, run under their own protocols, gave negative results. A negative result speaks only about the configurations that were tested (Dacrema et al. 2019; Melis et al. 2018).
In the offline arms of the earlier plan benchmark, MGL with algorithmic critique scored lower than the earlier
procedural generator on its primary objective, an energy-arc fit (mean difference -0.152, r = -0.920 over 87 pairs from 29 prompts, in the record of 2026-11-30; by prompt r is -0.89; Holm-significant
in that study's own analysis; read here as exploratory),
**against its preregistered hypothesis**, and its critique fitness includes two metrics later found gameable. The
earlier metric study recorded **11 failures** over 36 synthetic pieces, among them an energy-arc objective unknown on
every piece and two metrics gameable under weak mutation; under strong optimisation a proxy can rise while the target
falls (Gao, Schulman and Hilton 2023a; Jaques et al. 2017), and the product's evolutionary search iterates selection on such metrics
(technical report Section 6.9).

#### Main paper 5.11: Exploratory provider observations: a catalogue of failure modes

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

#### Main paper 5.12: Claims-versus-code audit

After the first draft, every statement in the manuscript, the argument nodes or the analysis plan that rested on
design text was re-read against the code. The audit found 23 items (20 distinct issues): 10 statements the code
contradicted, 7 whose scope had to be stated, 4 from review rounds and 2 from code checks. Every item but one (item 17, a rule on how work
not yet gated is cited, on which no sentence depends) is now stated for the pinned build; the project has since fixed 20 of items 1-23 on its main branch (items 8 and 13 in part) and both
items added later (24, 25); items 16 and 17 need no code change and item 1 is stated, not fixed (technical report Section 4). None changed an X1-X7 number. The audit is a finding about method: a description first written from
design documents needed 23 corrections (20 distinct issues) once the code was read (technical report Section 6.10).

---

## 7. RC1 entry detail

The RC1 runs ended on 2026-12-12 at about 13:20 EST, by the owner's declaration, with nothing in flight (deviation
item 66). This section holds the detail behind Sections 7.7-7.10 (old manuscript Section 6.2) and, since 2026-12-23, most of its tables (Sections 7.3 to 7.10). All results are exploratory. The numbers in
Section 7.1 come from the entry's `result.json` in the private results repository, at commit 2dcf0545b, under `rc1/offline/<folder>/`. Some intervals and exact tests were recomputed by research from the same stored outputs, for example those of E04's false positives and E50 (`research-review-audit/stats-check.md`; rulings §189, §190).
The Holm-adjusted values come from the frozen claim table (Section 7.2). The Linux step was reviewed on 2026-12-15 (rulings §257); its outcome is in Section 11.1. The Windows and macOS steps have not started.

### 7.1 Per-entry detail

Planned 42 entries: 39 attempted, 3 never started (E26, E43, E63). Of the 39, 35 completed with a valid outcome and
4 failed (E15, E32, E44, E52). So 25 entries have a result, 10 are not estimable and 7 are not run. Of the 25, 18
are recorded as support; 15 of them met a registered criterion and three had none (E11, E39, E60). Of the others, 3
did not meet their criterion (registered outcome `null`: E03 because of dead zones in swing, E10 and E17 because almost no song differed, so these two say little either way) and 4 went against their criterion (E41, E49, E59, E64). Most of the 15 are
narrow; the result column gives the limit (validity review, `research-review-audit/support-validity-review.md`;
rulings §184). "Weight" is the registered kind of entry. A raw p is one-sided, exploratory and unadjusted. A dash
under "MDE" means that the entry has no test. A dash under "Items" means that no deviation item names the entry. The
hash column gives the first 16 digits.

**Table T16.** RC1 entries, one row each.

| Entry | Weight | Status | Result | Units | MDE | Items | Folder | result.json sha256 |
|---|---|---|---|---|---|---|---|---|
| E01 | check | result | 150 of 150 files identical between builds; repeats 150 of 150; fast floating point 66 of 150 | 150 cases | - | - | E01-r2 | `f8bf2dcb0255038e` |
| E02 | contrast | result | median shift 0.5 [0.25, 0.5]; raw p 0.000061; the flat plan can only score 0, and 14 of 24 full plans score above it; the score reads only the number of notes per channel and bar, so removing `REGISTER` could not change it (24 of 24 equal), and the five seeds add nothing; `FOLLOW HARMONY` is in 22 of 24 plans and was not removed, so nothing is shown about it; the program's own section check, tried beside it, passed in 23 of 23 songs whose sections had exchanged their notes; against the margin of 0.05, 4 of 26 other measures could not be shown unchanged in a flat plan and 8 of 25 in a plan without themes (named in `secondary.offtarget_effects`). With the whole 90% interval beyond the margin (full plan minus shortened plan): without sections `rhythm.density_consistency` -0.116; without themes `arrangement.density_balance` 0.287, `arrangement.instrumentation_coverage` 0.250, `rhythm.diversity` 0.099 and `arrangement.polyphony` 0.080. The registration lists side effects beyond the margin as contrary: the role of the element is in question. Without themes, form adherence fell in 7 of 24 briefs and rose in 1 (raw p 0.023, one-sided), although the theme measure itself moved as expected in only 3 of 24 (check for `REGISTER`: 20 of 24; every flat plan declares one section). Only one of three repetition measures told a looped section from the planned form (separation 0.68; the others 0.57 and 0.50); fixture plans; strata S1 and S2 not estimable | 24 briefs (10 zero) | d 0.55 if all 24 differ, about 0.72 for the 14 that do | 23, 42 | E02-r2 | `d4d0cc18dafe85f0` |
| E03 | contrast | result | smallest median rank correlation 0.993 [0.990, 0.997]; raw p 0.00057; 60 dead zones in swing, all in the two songs in 6/8; the two songs with undefined swing count as 0; swing was measured on an added test track in all songs, with the same values in the 22 songs that are not in 6/8, velocity on an added drum track in 7; registered secondary result: TENSION and ENERGY interact on mean note velocity, 1.62 [1.41, 1.93] in coded units, so from TENSION 0 to 1 it changes by about 6.5 steps more at ENERGY 1 than at ENERGY 0 (24 songs) | 24 songs per parameter | d 0.73 | - | E03-r2 | `4f333cf11a0262d0` |
| E04 | contrast | result | motif-finder recall 670 of 670, with refusals as misses 0.997 [0.990, 1.0]; false positives 102 of 166 unrelated songs, 0.61 [0.52, 0.71], and 146 of 168 engine-made songs, 0.87 [0.77, 0.95] (songs resampled whole); ROC AUC 0.81 [0.74, 0.87]; raw p written as 0.0 (limit value). Development detector: 0 of 96 inner-voice plantings, 574 of 670 over all (0.857), which would also have met the limit of 0.8. All 28 kinds of planting lie inside the finder's tolerances. Originality screen: 670 of 670 by construction. Regenerated negative source not estimable | 24 songs, 670 of 672 plantings | none useful (no variance) | 23, 26, 28, 42 | E04-r2 | `18f0dcdb180cf17f` |
| E05 | contrast | result | 0 of 600 invalid plans passed [0, 0.0064]; raw p 4.3e-14; 12 named single-edit classes, 471 distinct texts; 33 refusals were internal errors | 600 items | 0.029 (true rate) | - | E05-r2 | `61441394992f6e9d` |
| E06 | contrast | result | 0 of 300 allowed edits refused [0, 0.0126]; raw p 1.9e-14; one-note edits beside a region lock only; the registered check for musical clashes never ran on the two ways used; without locks, 30 of 30 notes written for a chord that had since been changed were accepted, as expected | 300 edits | 0.060 (true rate) | 26, 52 | E06-r2 | `75b535a55acf5d55` |
| E07 | check | result | 68,580 of 68,580 notes exact after re-import and re-export; no tempo change among the items; first export not compared with the composition; the registered way through decompiled plan text not run; recorded-plan part not estimable | 50 items | - | 23, 26, 42 | E07-r2 | `aba1807f0df829a9` |
| E08 | contrast | result | 0 of 1,000 histories lost a revision [0, 0.0038]; raw p 0.000043; 595 histories had a process killed, 0 of 595 lost [0, 0.0064], p 0.0025 on those (not registered); 203 of the kills came earlier than any after which a new version was found stored, 163 after it was stored, so the number that hit the write itself is not known; commits and merges only, autosave and promotion not tested | 1,000 histories, 595 kills | 0.0031 (true rate) | - | E08-r2 | `951d8eaa38735ab8` |
| E09 | check | result | ICC(1) 0.996 [0.989, 0.999]; fixed plans, only the generated parts vary; in 4 of 24 briefs the score rests on three metrics, not four; about 27% of the variance lies between the eight genres (interval from none to 74%, exploratory) | 24 briefs x 20 seeds | - | - | E09-r2 | `ab4f9dbbccdc314e` |
| E10 | contrast | result | shift 0.0 [0.0, 0.0]; raw p 0.125, the smallest possible with 3 differing songs; interpretation guard not computed; of the five adherence checks only the key ever differed between the arms (4 of 72 cases); with the search's own guard on or off the song files and scores are the same in 72 of 72 cases | 24 songs (3 non-zero) | none: 3 differing songs cannot reach 0.05 | - | E10-r2 | `33671abc9de1500c` |
| E11 | census | result | pass rate 0.75 for each of 4 rankers; the pass value differs in 0 pools, by construction (one per pool); first picks differ in 24, 13 of them through ties broken by name; more than one metric varied in only 14 pools | 48 pools | - | - | E11-r2 | `28c842d98b03c7a0` |
| E13 | census | not estimable | 14 recorded source files missing | 0 | - | 23, 25, 26, 42 | E13-r2 | `c9aa16df770caf31` |
| E14 | check | not estimable | 21 of 21 cells not observed: no such setting in the build | 0 of 21 cells | - | - | E14-r2 | `b31bd475f895c990` |
| E15 | check | not run | evidence bundle too large to write; every step had completed | 0 | - | 26, 65, 69 | E15-r3, E15-r4 | - |
| E17 | contrast | result | shift 0.0 [0.0, 0.0]; raw p 1.0; in 12 of 24 songs no section end had a cadence that could be judged, and these count as 0 in both arms; a benefit at the section ends stays unmeasured | 24 songs (0 non-zero) | no useful MDE (registered d 0.55 assumes 24 differing songs) | 26 | E17-r2 | `54fdf5625dcc43c8` |
| E26 | check | not run | never started; needs sub-runs over a set with sealed entries | 0 | - | 54 | - | - |
| E29 | contrast | not estimable | 0 of 24 briefs differ, at least 5 needed (18 met every check at once, 6 failed only the key of the plan); the side test took 48 failed cases from these runs, not the registered set: all failed the key, none was repaired in either arm; enters Holm with p = 1 | 24 briefs | - | 23, 42 | E29-r2 | `011070981f8192cc` |
| E31 | contrast | not estimable | no command measures album links; enters Holm with p = 1. 216 cells completed. Duplicate flags per album: A 3.61, B 3.42, C 3.42 (a later exploratory check on 276 pairs of separately written plans found 37 of 45 flagged pairs without a shared passage, so these counts are no measure of copying) (B equals C by construction) | 24 album briefs | - | 30 | E31-r2 | `1de460edaf724a84` |
| E32 | contrast | not run | `analysis_error`; part 2 declared not run; enters Holm with p = 1 | 0 | - | 26, 27, 29, 30, 46 | E32-r2 | `48cd079c3f76a7b1` |
| E34 | by construction | result | 240 of 240 planted cases contained, 60 of which could hardly have shown a failure (secret key, hidden refusal); 240 harmless twins completed per arm | 240 cases | - | - | E34-r2 | `fbe9ecd8ff1a5674` |
| E35 | by construction | not estimable | one tool not tested on the in-app path; 0 false accepts for the other 96 of 97 tools (26,400 inputs, 20,547 of them invalid) | 96 of 97 tools | - | - | E35-r2 | `c100dc4e74c828a1` |
| E36 | by construction | result | 0 violations | 131 distinct cases of at most 200 planned; 3 of 20 roles have no tools | - | - | E36-r2 | `a657f59e1c0ff07f` |
| E39 | census | result | same-sign share: E02 1.0, E47 1.0, E50 0.667 (mixed: in 24 of the 36 variants that keep zero differences the estimate is exactly 0; no variant is negative); variants with a two-sided p below 0.05: E02 216 of 216, E47 72 of 72, E50 0 of 72 (the registered one-sided t test is not among them); E10 and E17 no label; E02 has no negative difference, so its 1.0 was certain | 5 of 17 contrasts | - | 52, 54 | E39-r3 | `7a340354e20857c6` |
| E41 | check | result | 817 of 898 declared relation pairs hold (0.910 of all, 0.990 of the 825 checked; 113 of the 817 compared a song with itself, without them 704 of 712); 8 violated, 6 of them under velocity scaling, which is not in the registered list (without it 713 of 715 checked held); 73 unchecked (all 44 on section order, 29 of four metrics without a value); the planned part on 24 songs x 3 seeds was not run | 1,000 cases per relation for metrics; 2 cases for each failing engine component | - | - | E41-r2 | `bc006166b2b1f757` |
| E42 | check | result | agreement 0.971 [0.929, 1.0]; metre 0.971, four other fields 1.0 (length and section count are always 20 bars and 4 sections); agreement, not correct reading: 67 of 240 pairs match all stated targets; three of the six registered kinds of paraphrase have no pairs of their own | 240 paraphrases, 24 clusters | - | - | E42-r2 | `045361f122ddbdc5` |
| E43 | contrast | not run | `holdout_sealed`; enters Holm with p = 1 | 0 | - | 52, 54, 66 | - | - |
| E44 | census | not run | `analysis_error` at the 900 s limit after 481 recorded calls; rerun timed out | 0 | - | 23, 26, 42, 49, 71 | E44-r2 | `765a83c4e16321f9` |
| E46 | census | not estimable | void: benchmark stages failed, all with 16 melodic tracks (one more than allowed), no slope | 0 | - | - | E46-r2 | `f565fd60c3244463` |
| E47 | contrast | result | shift 0.102 [0.067, 0.144]; raw p 0.00014; planted place named in 213 of 283 pairs, and in 163 before the fault; register collisions (46 pairs) are almost invisible to the critic's metrics (whole octaves), yet it beats the random locator there by 0.113; in 115 pairs both had to score the same; compared with the song before the fault, the planted places are named more often in 18 songs and less often in none (exploratory); of the 213, 161 (0.756 [0.694, 0.809]) were still named with the fault removed, which the registration lists as contrary without a number, so C04-R3 is narrowed. Five of the 288 planned pairs were skipped because the song had no place where that fault could be planted | 24 songs (288 pairs planned, 283 scored) | 0.062 | 31 | E47-r2 | `d0b212c547337dee` |
| E48 | check | result | 200 of 200 wrong statements caught, 0 of 200 correct ones flagged; template sentences only; 377 of 709 statements by the rule-based critic (24 items, two of them cut off at 64 findings) called contradicted, all wrongly (each equals a recorded finding; the checker drops a finding's bars); in 512 of 33,951 comparisons between seeds a place was named or dropped although its value had not changed (11 of 24 songs); stored part not run | 600 statements | - | 23, 42 | E48-r2 | `cad3f5d3d5b46705` |
| E49 | check | result | 0 crashes or timeouts (only cases over 10 s count; the registered limit was 2 s); 4 grammar sentences rejected by the parser (texts not saved; written again on 2026-12-23: all four set one parameter twice, which the language description forbids) | 40,010 cases of 80,000; 2,110 wrong texts of 20,000 planned; the 4 rejected sentences come from a third arm of 20,010, not counted here | - | 26 | E49-r2 | `2c84a74a8265192d` |
| E50 | contrast | result; criterion and falsifier both met | difference 0.036 [0.0, 0.084], mean over 83 codes (the run's own interval, [0.0, 0.107], is for the mean over items, 0.047); raw p 0.0416, exact sign test 0.125; 3 of 83 codes changed, each from 0 to 1.0, and the other 80 could not; fix over hint 0.013 [0.0, 0.038] (the run's own interval: [0.0, 0.063]), raw p 0.15, exact sign test 0.25 | 83 codes (10 unreachable), 1,308 items per arm of 2,075 tried; 31 codes rest on one item | d about 0.28 (registered 0.51 for n = 25) | 26 | E50-r2 | `80fcf3c559eaf3dc` |
| E51 | check | not estimable | the weak control passed on all 9 rules | 4,335 observed; 57 of 72 song versions refused, so only 5 of 24 songs compared | - | 26 | E51-r2 | `11c76f3a2759d7da` |
| E52 | contrast | not run | `method_not_validated`: 10 clusters, minimum 12; enters Holm with p = 1 | 0 | - | 67 | E52-r2 | `94e056d3e4c43527` |
| E56 | reanalysis | not estimable | 14 recorded source files missing | 0 | - | 22, 23, 25, 26, 42 | E56-r2 | `33b6fbf4a13e2ca7` |
| E57 | reanalysis | not estimable | 14 recorded source files missing | 0 | - | 22, 23, 25, 26, 42 | E57-r2 | `40bf048733f90bc6` |
| E58 | reanalysis | not estimable | 14 recorded source files missing | 0 | - | 22, 23, 25, 26, 42 | E58-r2 | `10d66f7701aa68e2` |
| E59 | contrast | result | AUC chord 0.0 [0, 0], arpeggio 0.0 [0, 0], random 0.869 [0.740, 0.975]; raw p 1.0; guard not computed. The 72 controls are 24 lengths at 3 seeds (chord and arpeggio: 46 different files each) but were resampled as if independent, so the random-notes interval may be off; the random-notes figure is 1.00 in six genres, 0.48 in rock and 0.56 in jazz (three songs each, exploratory) | 24 songs, 72 controls per generator | 0.9 | 23, 42 | E59-r2 | `31b0218d15445c26` |
| E60 | by construction | result | 40 of 40 stale edits refused; 40 of 40 controls accepted | 120 cases | - | - | E60-r2 | `b06b736adadfe913` |
| E63 | contrast | not run | `holdout_sealed`; enters Holm with p = 1 | 0 | - | 52, 54, 66 | - | - |
| E64 | check | result | 39 metrics moved under the null control; 29 metrics, 3 of them among the 39, also changed through format loss | 24 songs, 240 cells | - | - | E64-r2 | `3d1f30a512d06352` |
| E65 | check | result | 0 silent fallbacks, a count that could not differ from 0 (the program sets its notice by the same comparison); used = asked in 1,368 of 1,368 cells; adherence passed in 87 of 1,368 cells, in five of 57 presets (in 1,268 the genre plan's sections stayed, with a warning) | 1,344 cells | - | - | E65-r2 | `f189a448b9bf3513` |

*E41, relations that failed.* Under velocity scaling: `rhythm.accent_alignment`, `rhythm.metric_accent_alignment`,
`expression.dynamic_arc_fit`, `groove.accent_agreement`, `expressive.velocity_contour_correlation` and
`expressive.accent_consistency`. Under a whole-bar shift: `melody.phrase_development` and `seam.density_step`. Seven
engine components fail transposition in the stored tables of the program's own tests, which the entry read and did not measure: `bi_contrary_to_lead`, `ii_guitar_voicing`, `ii_string_divisi`, `riser_build`,
`sa_beat_accents`, `vl_register_aware` and `xenakis_sieve`; 547 component checks hold and 30 were not declared.

*E64, metrics marked invalid until fixed (39).* All 206 moves behind these 39 came from the first export of a plan to MIDI, in 10 of the 24 songs; saving a MIDI file or a project again moved none. A later check on a newer build kept the track roles in the file (`--song-marks`): none of the 39 moved in 22 songs, and 28 moves remained in the two songs with overlapping notes of one pitch; on a later build they stopped when those notes were shortened before the comparison (`research-review-audit/lifting-the-e64-marks.md`). Its pass rule failed as written, because two metrics outside the 39 fall back to 0.5 when the file has no planned energy (`research-review-audit/e64-cause-check.md`). The marking stands as registered. `arrangement.polyphony`, `audio.crest_factor_db`, `audio.peak_dbfs`,
`audio.rms_dbfs`, `audio.spectral_centroid_hz`, `development.motif_edit_distance`, `development.novelty_ratio`,
`development.repetition_balance`, `development.thematic_return_timing`, `development.transformation_diversity`,
`expression.articulation_variety`, `expressive.articulation_ratio`, `expressive.phrase_end_lengthening`,
`expressive.velocity_contour_correlation`, `form.phrase_length_entropy`, `harmony.dissonance_rate`,
`interval.contour_reversal_rate`, `interval.gap_fill`, `interval.leap_ratio`, `interval.longest_repeat`,
`interval.mean_abs`, `interval.transition_entropy`, `melody.contour_variety`, `melody.interval_entropy`,
`melody.leap_recovery`, `melody.motif_recurrence`, `melody.phrase_development`, `melody.pitch_entropy`,
`melody.range_usage`, `melody.stepwise_ratio`, `pitch.class_entropy_weighted`, `rhythm.duration_entropy`,
`song.melody_in_scale_time`, `tension.centroid_motion`, `tension.key_distance`, `tension.pc_dispersion`,
`texture.polyphony_mean`, `texture.polyphony_variance`, `texture.register_occupancy`.

*E32, corrected-build re-analysis (a disclosed deviation, item 46; not a frozen-build result).* Folder
`E32-r3-analysis`, `envelope.json` sha256 `abc30fdedc514fce`. Mean recall per song 0.496 [0.282, 0.710] against 0.8;
raw p 0.9963; n 24 songs; MDE 0.264; upper end of the false-flag rate 0.064; 144 runs excluded. Fold A's fitted
threshold was "flag nothing", fold B's was 1.818. The registered criterion is not met. The row of record stays "not
run".

*Run lines.* The operator log has 49 run lines and notes one more run, E39's run of record, by its start and end only: E15 four; E03, E04, E08, E17, E31, E32, E39 and E52 two each; the
other 30 attempted entries one each. The first start of E03, E04, E08, E15, E17, E31, E32 and E52 refused itself
(`wrong_build`) and E15's second refused a `dirty_tree`; none of these executed anything. Eleven check entries (E01,
E07, E11, E34, E36, E41, E48, E49, E60, E64, E65) carry the runner outcome "self-check failed", because it asked for
an interval on plain counts; research ruled that their results stand (rulings §173). The deviation report that the runner adds to an entry says "none" in every case but E49, but it also says that eleven groups of facts, among them arms, unit, primary metric, exclusions and seeds, were not checked. So "none" does not show that nothing deviated.

Full hashes, manifests, dates and paid-line detail are in `paper/experiments.md` Sections 5.3, 6.3 and 6.5. Rulings
are in `research-review-audit/rulings-2026-12-10.md` at a7760af76 (branch `research/paper`).

### 7.2 Historical grades under v2/decision-rules.md

**Scope.** This subsection is the only place for the registered outcome categories and the historical grades of the
17 registered contrasts and of the other reasons that a contrary entry lists. Section 7.11 (old manuscript Section 6.1) and slot E of the old manuscript (Section 7.8) point here; the manuscript's main text gives no
grade and uses the category name only to count the 18 entries recorded as support. Outcome categories are quoted as registered names: `support`, `null`, `contrary`, `not_estimable` and
`not_run`. Grades follow the frozen rules of `v2/decision-rules.md` (read only; any departure is a row in
`v2/deviation-log.md`, rule D-1).

**Verb rules.** The verb rules of Section 12.4 (old manuscript Section 1) (evidence-label table) and Section 9.10 (old manuscript Section 9), item 18
apply here too. Every RC1 result is exploratory. A grade is a historical record of applying the frozen rules to an
exploratory run. It is not a claim. "Supports" is never used as a claim; `support` appears only as a quoted category
name. Every raw p is written "raw p (exploratory, unadjusted)". Every family Holm value is written "Holm-adjusted p
(family {F}, m = {m}, exploratory)". The value across all 17 primaries is written "Holm-adjusted p (m = 17,
exploratory)" and is used only in the round-level count (rule RL-1). Paired intervals printed by the RC1 code are
Newcombe's method 8 (plain phi), whatever label the output carries, and are written as method 8; a method-10
interval, where given, is a labelled recomputation beside it (Section 7.4 (old manuscript Section 6.4)). The X2 post hoc intervals of
Sections 5.1 and 6.2 are true method 10 (`exp/posthoc_genre.py:22-39`, corrected numerator), so their label stands.
Bootstrap intervals of shifts, medians, AUC and ICC use the same code as those of means, but their coverage was not
checked. The registration text names Holm for secondary results and the frozen registry names Benjamini-Hochberg;
the registry was followed (rulings §190).

**Inputs per entry** (`v2/decision-rules.md` section 2):

- `outcome`: the registered result category, from the entry's result file (`result.outcome`). For E32 the outcome is
  line 1 (the frozen record E32-r2); the E32-r3-analysis line is a disclosed deviation (item 46) and modifier M-4
  applies to it; the planned rerun gives no grade input (Section 7.8);
- raw p, from the result file (for E03 and E59, the entry p, the largest of five or of three);
- Holm-adjusted p within the entry's family, with its m, and the predicate on that value, from the R6-242 family table
  (rules O-1, O-2);
- Holm-adjusted p across the 17 primaries (m = 17), from the fill sheets' Holm step 1.7, for the round-level count
  only (rule RL-1); step 1.7 checks it against an independent m = 17 recompute, not against the family table;
- claim-table status of the reason, from R6-242;
- fallback used, from the deviations file of the result (modifier M-1);
- E39 robustness label of the primary (modifier M-2); from E39's single-entry run over the staged records of record
  (rulings §97). Where E39 has no curve for a primary, or E39 is not run, the row reads 'M-2 input: no label
  (<reason>)' (for E43 and E63 the reason is 'holdout sealed') and M-2 counts it as `mixed`, as `v2/decision-rules.md`
  M-2 states;
- E26 file-level identity (modifier M-3): not available for any entry, because E26 was not run (rulings §98). The row
  reads 'M-3 input: not available (E26 not run)'. M-3 applies as written: E26 is not run, so O-1 gives 'holds' (no
  link) for every entry (`v2/decision-rules.md` M-3). No deviation-log row is needed for it.

**Members with p = 1.** The 17 primaries enter the round-level Holm (m = 17, rule RL-1) in this order: E02, E03,
E04, E05, E06, E08, E10, E17, E29, E31, E32, E43, E47, E50, E52, E59, E63. A member that is not run or not estimable
enters with p = 1, here and in its own family's Holm (rules RL-1, O-5, O-6). So does a member analysed with a
descriptive fallback (modifier M-1). Declared before the runs:

- E31: its primary was declared not estimable, because no command measures cross-track motif links. If the result file
  confirms it, the row reads "was not estimable (reason)" and "keeps p = 1 in Holm" (rule O-5).
- E43 and E63: not run (holdout sealed; registered code `holdout_sealed`; OD-R8-1). If the run list confirms it, each
  row reads "not run (holdout sealed)" and "keeps p = 1 in Holm" (rule O-6).

E31's B vs C (shared bible vs independent songs) secondary has no source: B and C are equal by construction on the
frozen build (rulings §42), so it is reported as "no source" (Section 7.9), never as zero, null or
"no shared-bible effect".

These rows never say "null", "no effect" or "not distinguished".

**E08 has two parts.** Its row gives both: the loss count (label: observed) and the registered one-sided exact binomial
test of the loss rate against 0.01 (label: exploratory association; raw p, then Holm-adjusted p in family C09-R1,
m = 1). A loss count above 0 is stated beside the outcome in the same sentence and does not change the outcome
category.

**Row fields** (filled after the runs, one row per primary): entry; `outcome`; raw p; Holm-adjusted p within the family (m stated); predicate on
that value; Holm-adjusted p across the 17 primaries (m = 17, round-level count only); claim-table status; fallback used; E39 label; E26 identity; rule applied (O-1 to O-6, with M-1 to M-4);
reason state change; historical grade (G-1, G-2).

**Status of this fill: matches the frozen claim table (XC-12).** The Holm values and claim-table statuses below are
those of the frozen tool's unedited output: `family-table.json` (sha256
7b0847ada0d80a703258cf45f02c958fa7cf6e22a3d5a29438f54ffbaf34bbf9) and `claim-table.json` (sha256
8265714363c223f1c15fd60ee33d06e9e30cc149a2c9a08feae7e69c06f8bdbe). They are stored in the results repository under `rc1/round-level/xc12/run-20261212T143352`. Research had
worked out the same values before from the 15 result files and the frozen rules
(`docs/lab/research-review-audit/xc15-holm-recompute.md`). The grades are research's, by the frozen rules. Every raw
p below is a raw p (exploratory, unadjusted). Every family value is a Holm-adjusted p (family as named, m as named,
exploratory). Every m = 17 value is a Holm-adjusted p (m = 17, exploratory) and is used only in the count of rule
RL-1. Alpha is 0.05.

**Table 7.2a. Outcomes and Holm values.**

| Entry | `outcome` | raw p | Family, m | Family Holm | Predicate on the family value | Holm, m = 17 (RL-1 only) | Claim-table status by rule R2 |
|---|---|---|---|---|---|---|---|
| E02 | `support` | 6.10351563e-05 | C02-R1, 1 | 6.10351563e-05 | holds | 7.93457031e-04 | newly backed |
| E03 | `null` | 5.73277473e-04 (largest of five) | C16-R1, 1 | 5.73277473e-04 | p and rho parts hold; outcome is `null` because 60 swing dead zones remain (note 1) | 6.30605221e-03 | measured: null |
| E04 | `support` (note 2) | 0.0 (limit p, zero variance) | C15-R2, 1 | 0.0 | holds | 0.0 | newly backed (note 2) |
| E05 | `support` | 4.30688399e-14 | C05-R2, 1 | 4.30688399e-14 | holds | 6.46032598e-13 | newly backed |
| E06 | `support` | 1.87392770e-14 | C07-R3, 1 | 1.87392770e-14 | holds | 2.99828433e-13 | newly backed |
| E08 | `support`, with 0 losses in 1,000 histories, 595 of them killed (note 3) | 4.31712474e-05 | C09-R1, 1 | 4.31712474e-05 | holds | 6.04397464e-04 | newly backed |
| E10 | `null` | 0.125 | C13-R3, 1 | 0.125 | does not hold | 1 | measured: null |
| E17 | `null` | 1.0 | C17-R3, 1 | 1 | does not hold | 1 | measured: null |
| E29 | `not_estimable` | p = 1 by rule O-5 | C06-R1, 1 | 1 | not evaluated | 1 | reported with its reason |
| E31 | `not_estimable` | no p; p = 1 by rule O-5 | C18-R2, 1 | 1 | not evaluated | 1 | reported with its reason |
| E32 | `not_run` | no p; p = 1 by rule O-6 | C18-R4, 1 | 1 | not evaluated | 1 | reported with its reason |
| E43 | `not_run` | no p; p = 1 by rule O-6 | C13-R1, 2 | 1 | not evaluated | 1 | reported with its reason |
| E47 | `support` | 1.39057636e-04 | C04-R3, 1 | 1.39057636e-04 | holds | 1.66869164e-03 | newly backed |
| E50 | `support` | 0.0416206521 | C05-R3, 1 | 0.0416206521 | holds; the frozen falsifier is met too (note 4) | 0.416206521 (above alpha) | newly backed as registered, narrow reading only (note 4) |
| E52 | `not_run` | no p; p = 1 by rule O-6 | C01-R4, 1 | 1 | not evaluated | 1 | reported with its reason |
| E59 | `contrary` | 1.0 (largest of three) | C13-R1, 2 | 1 | does not hold | 1 | measured: contrary |
| E63 | `not_run` | no p; p = 1 by rule O-6 | C01-R3, 1 | 1 | not evaluated | 1 | reported with its reason |

Wording for the rows without a test:

- E29 was not estimable (seed-sensitivity census k = 0, fewer than 5) and keeps p = 1 in Holm.
- E31 was not estimable (the build has no cross-track link command) and keeps p = 1 in Holm.
- E32 was not run (analysis_error: RuntimeError, record E32-r2) and keeps p = 1 in Holm. The analysis line of deviation
  item 46 gives no value to this table.
- E43: not run (holdout sealed); keeps p = 1 in Holm.
- E52 was not run (method_not_validated: cluster bootstrap below 12 clusters) and keeps p = 1 in Holm.
- E63: not run (holdout sealed); keeps p = 1 in Holm.

Notes:

1. **E03.** Its frozen support predicate names only the p value and the five median rho values, and both parts hold.
   Its frozen falsifier also fails the entry when any dead zone remains, and the result file records `null` for that
   reason. The recorded outcome decides here (rule O-3). The frozen claim table gives C16-R1 as `measured: null` as
   well.
2. **E04.** The registered primary is the motif finder, and its recall is a real measurement: a miss was possible.
   It is always stated with the false-positive rates: recall 670 of 670 (0.997 [0.990, 1.0] with the 2 refused
   plantings as misses), false positives 102 of 166 unrelated songs (0.61 [0.52, 0.71]) and 146 of 168 engine-made songs (0.87 [0.77, 0.95]), with songs resampled whole because each song appears in about seven comparisons. The p of 0.0 is the limit value for 24 equal song means, not an exact probability. At
   the shipped threshold, a hit does not tell a planted recurrence from chance repetition; the score itself
   separates them in part (ROC AUC 0.81 [0.74, 0.87]). This is all C15 may say (rulings §189). Only the originality
   screen, a secondary detector, has a recall fixed by construction (RP-372, MG-3442; rulings §184).
3. **E08.** Loss count: 0 of 1,000 histories, of which 595 had a process killed (observed); on those 595 alone the p is
   0.0025, not registered, and the decision holds. Loss rate against 0.01, one-sided exact binomial (exploratory
   association): the raw p and family value are in the table.
4. **E50.** The support predicate and the frozen falsifier are both met: the 95% interval [0.0, 0.084] of the mean
   over codes (0.036) includes 0 (the run's own interval, [0.0, 0.107], is for the mean over items, 0.047), and fix
   over hint is not distinguished (0.013 [0.0, 0.038], raw p 0.15, exact sign test 0.25; the run's own interval is
   [0.0, 0.063]). The registration does not say which governs, so the recorded outcome `support` stands (claim-table
   rule R5; rulings §181). Hints changed 3 of 83 codes, the only ones whose hint the repairer can use (it must read "did you mean X?", so the other 80 could not change), each from 0 to 1.0: `mgl.arr.unknown_instrument`,
   `mgl.sem.unknown_engine` and `mgl.sem.unknown_reference`. In the 61 items where the hint changed the reply, the result is exactly the text with the proposed fix, and in the other 1,247 both arms returned the same text, so the hint added no other change (counted on 2026-12-23). The measure is "no error remains", narrower than the
   registered success. C05-R3 may say only that, for a mechanical repairer, a hint naming the nearest valid name
   repaired these three kinds of unknown-name error that the location alone did not. It is not general evidence that
   hints or fixes help, for C05 or for C06. The registered t test gives p 0.0416. An exact sign test on the three
   codes that changed gives 0.125, so the p value depends on the test; the registered value counts (rulings §190).

**Table 7.2b. Grade inputs, rule and historical grade.** No entry used its fallback method (M-1 does not apply). For every
row the M-3 input is "not available (E26 not run)", so rule O-1 gives "holds" and adds no link. The E39 column is the
M-2 input from the single-entry run E39-r3. Grades are "before → after"; "before" is the second-review grade in the
merged regrade worksheet below.

| Entry | Reason | M-2 input (E39 label) | M-3 input | Rule applied | Reason state change | Reason grade | Claim grade |
|---|---|---|---|---|---|---|---|
| E02 | C02-R1 | robust (share 1.0) | not available (E26 not run) | O-1, then M-3: holds | none | A → A | C02: B → B |
| E03 | C16-R1 | no label (not representable) | not available (E26 not run) | O-3: weakens | conceded flag set | A → B | C16: B → B |
| E04 | C15-R2 | no label (not representable) | not available (E26 not run) | O-1, then M-3: holds | none | A → A | C15: B → B |
| E05 | C05-R2 | no label (not representable) | not available (E26 not run) | O-1, then M-3: holds | none | A → A | C05: B → B |
| E06 | C07-R3 | no label (not representable) | not available (E26 not run) | O-1, then M-3: holds | none | C → C | C07: C → C |
| E08 | C09-R1 | no label (not representable) | not available (E26 not run) | O-1, then M-3: holds | none | C → C | C09: C → C |
| E10 | C13-R3 | no label (estimate zero, no sign) | not available (E26 not run) | O-3: weakens | conceded flag set | A → B | C13: see E59 |
| E17 | C17-R3 | no label (estimate zero, no sign) | not available (E26 not run) | O-3: weakens | conceded flag set | A → B | C17: B → B |
| E29 | C06-R1 | no label (not estimable) | not available (E26 not run) | O-5: holds | none | A → A | C06: B → B |
| E31 | C18-R2 | no label (not estimable) | not available (E26 not run) | O-5: holds | none | A → A | C18: C → C |
| E32 | C18-R4 | no label (not representable) | not available (E26 not run) | O-6: holds | none | A → A | C18: C → C |
| E43 | C13-R1 | no label (holdout sealed) | not available (E26 not run) | O-6; the family falls through E59 (C-2) | see E59 | see E59 | C13: see E59 |
| E47 | C04-R3 | robust (share 1.0) | not available (E26 not run) | O-1, then M-3: holds | none in the grade; the registered narrowing is applied (rulings §258) | B → B | C04: B → B |
| E50 | C05-R3 | mixed (share 0.667) | not available (E26 not run) | O-1, then M-3: holds; W-2 from check E49 (`contrary`): weakens | conceded flag set by E49, not by E50 | A → B | C05: B → B |
| E52 | C01-R4 | no label (not representable) | not available (E26 not run) | O-6: holds | none | A → A | C01: B → B |
| E59 | C13-R1 | no label (not representable) | not available (E26 not run) | O-4, C-2: falls; W-2 from checks E41 and E64 (`contrary`) | fallen flag set; one direct contrary link | B → C (the frozen narrowing is applied) | C13: B → C |
| E63 | C01-R3 | no label (holdout sealed) | not available (E26 not run) | O-6: holds | none | B → B | C01: B → B |

**Reasons outside the 17 rows that a contrary entry lists.** Four entries ended contrary: E41, E49, E59 and E64. Frozen rules W-2 and L-2
set the conceded flag on every reason such an entry lists, also outside its own row above. Added on 2026-12-12 after the paper review found the gap.

| Reason | Contrary entry | Rule | Reason grade | Claim grade |
|---|---|---|---|---|
| C01-R2 | E49 | W-2 | A → B | C01: B → B |
| C02-R4 | E59 | L-2 | A → B | C02: B → B |
| C13-R2 | E59 | L-2 | A → B | C13: see E59 |
| C13-R4 | E64 | W-2 | A → B | C13: see E59 |
| C15-R4 | E41 | W-2 | A → B | C15: B → B |
| C20-R2 | E41 | W-2 | A → B | C20: B → B |
| C03-R1 | E41 | W-2 | B → B | C03: B → B |
| C03-R4 | E49 | W-2 | B → B | C03: B → B |
| C20-R3 | E41, E49 | W-2 | B → B | C20: B → B |

The narrowing that decides E59's row is frozen: the composite is removed from quality wording in the paper, and for the
E41 check C13-R1 is narrowed to the components that hold. The manuscript carries both (Section 6.2, Slot E, and Section
9; Section 9.6 here repeats them), so the grade is C under rule O-4, not D, and claim C13 follows it (rulings §183). No grade rises in this record.

**Count under rule RL-1 (m = 17).** Seven of the 17 members have a Holm-adjusted p (m = 17, exploratory) below 0.05:
E02, E03, E04, E05, E06, E08 and E47. E03's outcome is `null`, so six reasons count as newly backed: C02-R1, C04-R3,
C05-R2, C07-R3, C09-R1 and C15-R2. That meets the frozen threshold of six exactly. The results are exploratory, the
count has no margin, and most of the six are narrow (rulings §184). The threshold statement is never printed without
that sentence. The frozen claim table gives the same count, 6 against a threshold of 6, and the same six reasons.

**Seven marked, six counted (rulings §188).** Seven reasons hold in their own family. Six of them also hold across
all 17 tests, which is the preregistered count. The seventh, C05-R3 (E50), does not (0.0416 against 0.416), and its
registered falsifier was met as well; it is not counted. C05-R3 gets only the narrow claim of note 4.

Later exploratory studies and the production and cost lanes (P1, P2, P3, P5) are described in Section 7.4;
none is an RC1 entry, none is pooled with RC1, and none enters a grade here. P2 (protocol O's arms on new briefs) is
reported apart from O and never pooled into O's primary, except one labelled pooled sensitivity row (rulings §99). P3 has
one such row with RR-1. The estimates are in Slot K, Section 7.3 (rulings §246, §248).

### 7.3 Slot K: the later exploratory studies in numbers

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 7.4 The later exploratory studies: plans and rules

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

**Slot K. Post-RC1 studies.** The table of these studies, with its notes, is in technical report Section 7.3.

**Owner listening (planned, not held).** This is the plan as written; Slot L below says what became of it. The project owner was to listen blind in one session of at most 60 minutes
(protocol O amendments O4 and O8; gated on the packet tool, Section 8.3 item 9): 20 frozen-against-optimised pairs of fixed 45 s excerpts, then a 10-excerpt garbage
screen. Loudness is matched by RMS; integrated loudness is logged as a check only. One recorded seed draws the songs and
a second sets the side, the order and the blind file codes. The answer key stays outside the listening folder until
every rating is recorded. It is one listener, not a participant study. It is reported as counts only, in its own table,
never pooled with metrics, never as a primary outcome and never as general listener evidence or a quality judgement.
Agreement with metrics is described only.

**Slot L.** No session has been held, so there are no counts. On 2026-12-12 the owner decided to hold none before the 400 USD study;
a later one is a private check and is not cited.

### 7.5 Slot G: method and results per arm

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 7.6 Slot G: the three comparisons and the supplement blocks

Copied word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 7.7 Slot D: product tests and censuses with their full limits

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's. Table T16 (Section 7.1) has one short row for each entry.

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

### 7.8 Slot E: the registered contrasts with their full caveats

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's. Tables T16 (Section 7.1) and 7.2a have one short row for each entry.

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

### 7.9 Slot H: entries not run or not estimable, with their reasons

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 7.10 Slot C: run inventory, failed cells, cost and early end

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 7.11 The main paper's Section 6 as written before 24 December 2026

Copied word for word from the main paper on 2026-12-24, before the main paper's section was shortened. Unprefixed section, slot, table, item and limitation numbers in it are those of the main paper at commit c2afc8fc9a.

#### Main paper 6.1: Scope and labels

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

#### Main paper 6.2: Slots C-H

Result files are in the private results repository, at commit 2dcf0545b, under `rc1/offline/<entry>-r2/E-<nn>/result.json`, unless a row
names another folder. The tables give the first 8 digits of each file's sha256; `paper/experiments.md` Section 5.3
and technical report Section 7.1 hold more detail. "Criterion" is the pass rule registered for the entry before the
runs. Meeting it is an exploratory result, not a confirmation.

**Slot C. Run and coverage inventory.** The inventory of the 42 offline entries is in technical report Section 7.10.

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

The cost per accepted plan, the use of tools and the spend over all lanes are in technical report Section 7.10.

*Early end.* The owner ended the experiments on 2026-12-12 at about 13:20 EST. No RC1 cell was cut off by it. Only
units that had never started are not run for that reason: T2 blocks 7-24 (72 songs; a second reason is on record, Section 8.3, item 26) and the 400 USD study (called H1 in the records; not the hypothesis H1 of Section 10.3). Neither
is RC1 (item 66; rulings §174-§175).

**Slot D. Product tests and censuses.** These 22 entries cannot raise a claim and have no registered p value. Three of them (E41, E49, E64) went against their registered criterion, and each narrows the wording of a reason. Eleven completed as registered: eight met their criterion, and three have no pass
rule (E11, E39, E60). The other eight gave no result: E13, E14, E35, E46 and E51 were not
estimable, and E15, E26 and E44 were not run (Slot H). The three re-analysis entries of this class are in Slot F.

| Entry | Label | Result with its denominator | Criterion | What limits it | sha256 |
|---|---|---|---|---|---|
| E41 | Observed | Of 898 declared metric relations, 817 held, **8 were violated and 73 were not checked** (817 of the 825 checked, 0.990; 0.910 of all declared). 7 engine components also fail the transposition relation; this was read from the stored tables of the program's own tests (a test keeps them equal to computed ones), not measured in the run | **not met** | 113 of the 817 compared a song with itself, because respelling does not change a score; without them 704 of 712 held (0.989). The planned part on 24 songs x 3 seeds was not run, because the command takes no song. Velocity scaling is not in the registered list of relations; 114 of the 898 relations and 6 of the 8 violations come from it. Without it 713 of 715 checked relations held and 2 were violated, so the criterion is still not met. The 73 are all 44 relations on section order (no generated case could be reordered) and 29 relations of four metrics that never had a value. 1,000 generated cases per relation for the metrics, in 3/4 and 4/4 only, fewer where a relation did not apply (detectable rate up to 0.27); the seven engine failures rest on 2 cases each; the accent-alignment cell was known to be wrong before the run | bc006166 |
| E49 | Observed | 0 crashes and 0 timeouts (only cases over 10 s count; the registered limit was 2 s) in 40,010 cases (rule-of-three upper bound 0.000075), but **4 sentences the grammar allows were rejected by the parser** | **not met** | Of 80,000 cases registered over four arms, 40,010 are counted. Wrong texts were tested much less than planned: 2,110 of 20,000, because the tool fixes its own mix. The four rejected sentences come from the third arm (20,010 texts), which ran but is not in the 40,010. The tool does not shrink failing inputs and did not save the four texts. Written again on 2026-12-23, all four set one parameter twice, which the language description forbids: the parser is right, and our machine-readable grammar lacks the rule. The narrowing of C01-R2 stays as registered; some seeds were used in development (item 26) | 2c84a74a |
| E64 | Observed | **39 registry metrics moved under a control that should not move them**, on at least one of 24 songs (240 cells: each song under the control and nine other conditions; these are not the 39 metrics that `analyze` reported on the pinned build, Section 3.7); 29 metrics, 3 of them among the 39, also changed through format loss | **not met** | All 206 moves came from the first export of a plan to MIDI, in 10 of the 24 songs; saving a MIDI file again gave the same bytes in 24 of 24 songs, so nothing could move there; saving a project again moved nothing. In 9 of the 10 the imported file was scored on a different set of melody tracks, because the file did not keep track roles. A later check (`e64-cause-check.md`, 2026-12-22, newer build) kept the roles in the file: none of the 39 moved in the 22 songs without overlapping notes of one pitch, although its own pass rule failed on two other metrics. On four of the songs, a later build gave the file's values exactly once roles, theme tags and overlapping notes were changed in the plan as the export changes them (`lifting-the-e64-marks.md`) | 3d1f30a5 |

*Consequences fixed before the runs.* E41: the eight violating pairs are six metrics under velocity scaling
(`rhythm.accent_alignment`, `rhythm.metric_accent_alignment`, `expression.dynamic_arc_fit`,
`groove.accent_agreement`, `expressive.velocity_contour_correlation`, `expressive.accent_consistency`) and two under
a whole-bar shift (`melody.phrase_development`, `seam.density_step`). The seven components are
`bi_contrary_to_lead`, `ii_guitar_voicing`, `ii_string_divisi`, `riser_build`, `sa_beat_accents`,
`vl_register_aware` and `xenakis_sieve`. Reasons C13-R1 (what each metric measures) and C20-R2
(swapping one component at a time) are narrowed to the metrics and engines whose relations hold. E49: reason C01-R2 is narrowed until the parser is fixed and measured
again under a new entry. E64: the 39 metrics are marked invalid until fixed; technical report Section
7.1 names them.

The table above keeps the three entries that went against their criterion. The other eleven rows, with what limits each one, and notes on E15, E39, E44 and the runner's outcome "self-check failed" are in technical report Section 7.7.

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
| E03 (C16-R1) | Does the measured value follow the set value (rank correlation per song)? The product measures itself. Swing was measured on a test track added to each song (it gave the same values in all 22 songs that are not in 6/8, so these are one measurement, not 22), and velocity on an added drum track in the 7 songs without drums, not on the songs' own tracks | smallest median 0.993 (TENSION) [0.990, 0.997]; density 0.997, energy 0.996, velocity 0.996, swing 1.0. Registered secondary result: TENSION and ENERGY do not act apart on mean note velocity (interaction 1.62 [1.41, 1.93] in coded units, about 6.5 velocity steps between the extremes) | 24 songs per parameter, swing undefined on 2 (the two undefined songs count as 0); d 0.73 | 0.00057 (largest of 5) | 0.00057 / 0.0063 | **not met**: swing had 60 dead zones (share 0.083), where a changed setting changed nothing, all in the two songs in 6/8 | 4f333cf1 |
| E10 (C13-R3) | Songs where a search raised the composite while adherence fell, minus the same for random search. The composite partly reads the plan and default values | 0.0 [0.0, 0.0] | 24 songs, only 3 with a difference, so the smallest possible p is 0.125; no MDE: 3 differing songs cannot reach 0.05 | 0.125 | 0.125 / 1 | **not met**: the test could not reach 0.05; a result without information, not evidence of no effect; adherence rests on five checks, and 65 of 72 cases met all of them before the search; only one of the five, the key, ever differed between the arms (4 cases). The registered guards made no difference: with and without them all 72 cases gave the same song | 33671abc |
| E17 (C17-R3) | Cadences at section ends, boundary-aware minus current melody engine. One key per song; project cadence checker; transition engine inactive. In 12 of 24 songs no section end had a cadence that could be judged; these count as 0 in both arms | 0.0 [0.0, 0.0] | 24 songs, 0 with a difference; no useful MDE (registered d 0.55 assumes 24 differing songs) | 1.0 | 1 / 1 | **not met**: the arms gave the same value on all 24 songs; 110 of the 120 pairs of files were identical, because 17 of the 24 plans have a written lead theme, so the choice under test hardly had an effect; a benefit at the section ends stays unmeasured, as the registration says for this outcome | 54fdf562 |
| E59 (C13-R1) | Does the weight-profile composite rank the songs above trivial patterns, after MIDI re-import? 4 metrics not estimable after import, so items can be scored on different weights. Motif recurrence and stepwise ratio, two metrics of the composite, are among the 39 marked by E64: in an imported file the program infers which part is the melody. The 72 controls are 24 lengths at 3 seeds (for the chord and the arpeggio pattern only 46 different files each) but were resampled as if independent, so the random-notes interval may be off | ranking score (AUC): chord pattern 0.0 [0, 0]; arpeggio 0.0 [0, 0]; random notes 0.869 [0.740, 0.975], uneven over the genres: 1.00 in six, 0.48 in rock and 0.56 in jazz (three songs each, exploratory) | 24 songs, 72 controls per generator; 0.9 as written | 1.0 (largest of 3) | 1 / 1 | **not met**: chord and arpeggio patterns scored above all 24 songs. Computed later on the 7 metrics that every item has (2026-12-23, exploratory): 0.167, 0.366 and 0.982, so both patterns still win more often than they lose | 31b0218d |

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

The table above keeps the four entries that ran and did not meet their criterion. The other thirteen rows, with the caveat column named above, the three lines on E32 and the note on secondary results are in technical report Section 7.8. Registered outcome categories and grades are in its Section 7.2 only.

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

The method of Slot G, the attributes scored and the table of medians per arm are in technical report Section 7.5. In all three comparisons below a failed cell counts 0.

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

Not run: E15, E26, E32, E44 and E52, and E43 and E63 (`holdout_sealed`). Not estimable: E13, E14, E29, E31, E35, E46, E51, E56, E57 and E58. The reason for each, and the parts of other entries that have no result, are in technical report Section 7.9.

#### Main paper 6.3: Disclosures

Table 11, the list of deviation items 22-75 with the results they touch, is in technical report Section 5.2a. The full text of every item is in `deviations.md`.

#### Main paper 6.4: Separate prospective exploratory studies (not RC1)

Studies started after the freeze are not RC1. Each was fixed in its own protocol, deviation entry or research ruling
before its first send, runs on development briefs, has its own table and labels, and is never pooled with RC1 or used as an RC1 estimate.
None is confirmatory. Their data are never a test set for the 400 USD study, which uses fresh briefs and seeds and
cites them as design input only (Section 10.3). Paired intervals printed by the RC1 code are Newcombe's method 8
(plain phi), whatever label the output carries, and are reported as method 8. Where a method-10 interval (corrected
phi numerator; Newcombe 1998) is given, it is recomputed from the same counts outside the RC1 code, labelled as that
recomputation and placed beside the method-8 row; it does not replace it. Bootstrap intervals of shifts, medians, AUC and ICC use the same code as those of means, but their coverage was not checked. With few briefs, percentile intervals can cover less often than they state; this was seen in simulations of regression with as few as ten groups (Sherman and le Cessie 1997, as reported by Cameron et al. 2008). Cost is billed USD from the wire logs, with booked but not
billed USD beside it.

The plan of each study (T1, T1b, T2, RR, protocol O, plan16k, P1, P2, P3 and P5) and the plan of the owner's listening session are in technical report Section 7.4. The estimates, Slot K, are in its Section 7.3.

**Slot L.** No session has been held, so there are no counts. On 2026-12-12 the owner decided to hold none before the 400 USD study;
a later one is a private check and is not cited.

---

## 8. Blocked and deferred arms (Table T11)

At the first revision (2026-12-04), the analysis plan listed eight arms that could not run. Five needed provider calls
or a product feature at that time; three were deferred. The statuses below are those of the first revision; RC1 entry
E31 later registered the RQ18 arms (row RQ18).

**Table T11.** Blocked and deferred arms.

| Arm | Status | What is needed to run it |
|---|---|---|
| RQ01: direct-notation LLM vs MGL plus engines vs engines only | Blocked at the first revision (provider) | An owner-approved provider cap; matched briefs, model versions, token budgets and repair turns per arm; the existing direct-notes path (8-bar windows) as the comparison arm; brief adherence scored as in X2 but on free-form prose |
| RQ04: role agents vs a single generalist | Blocked at the first revision (provider) | A cap; a budget-matched single agent following the same role partition, and uncoordinated-role baselines (published role gains were not budget-matched: Deng et al. 2024; Qian et al. 2024); coordination measured between generated parts (onset alignment against shuffled pairings; pitch-range overlap); ideally the coordinator running more than 9 of the 20 roles |
| RQ05: LLM tool-grounded diagnosis | Blocked at the first revision (provider) | A cap; offline seeded faults (constructible now); three arms: no tools, precomputed facts, tool calls; scoring of supported vs unsupported diagnoses |
| RQ11: matched Claude vs Qwen | Blocked at the first revision (provider and LM Studio time) | A cap and local compute time; pinned model versions (at the pin the connect step selected the newest Opus; main now has an optional pinned model and records the requested model when the served id differs (Section 4)); one prompt contract with multiple prompt variants (Liang et al. 2023; Biderman et al. 2024); several runs per cell; recorded sampling parameters, weights checksum and runtime version, which the MG-286 records lack; results compare stated configurations (model, precision, runtime, hardware), not local against hosted execution, which needs the same open weights run both ways |
| RQ18: album-level shared plan | Not run | The pinned build had no album layer; one has since been merged on the main branch (Section 4), so the offline arms (shared bible vs independent songs vs shuffled order) can run at 0 USD, off the pinned build. RC1 entry E31 registered them on the frozen build but could not estimate its registered contrasts there (no link command; arms B and C are equal by construction; rulings §42; Section 9.10 (old manuscript Section 10.1)). At its first merge that layer stored the album palette and harmonic signature without checking them and had one fixed arc template; the RC1 build also checks the palette and offers a choice of order profiles (Section 4); a provider cap is needed only for an LLM-planned shared-plan arm; such arms could check album-level constraints, not perceived coherence, heard links or diversity |
| RQ09: persistence under crash injection | Deferred for power loss; RC1 entry E08 covered killed processes | A paper harness for crash injection and archive roundtrip beyond the existing repository tests, which we cite as tests, not as paper experiments |
| RQ10: network boundary | Deferred | A traffic-capture setup around the command line and MCP server, with canary payloads; even then, no privacy guarantee |
| RQ19: reference-overlap screening error rates | Measured on made-up pairs and planted passages only (exploratory, 2026-12-22, build 49b6103a98, not gated): the combined mode missed 20 of 160 planted copies, all with added notes, and flagged 9 of 100 pairs that were not copies; the top-line mode missed 100 and flagged 10, and the all-voice mode missed 20 and flagged 82 (`research-review-audit/rp582-rp768-rp539-runs.md`). In 20 of the project's own songs with one planted passage each (build 37b6567bed), the two exact modes named the place in 20 of 20 and the combined mode in 18 of 20; a longer shared passage in another part can hide a shorter one in that mode (`research-review-audit/rp628-rp399-variants-and-places.md`) | A commonness-weighted baseline, adjudicated cases and a stated operating point, and lawful reference material; even then, the screen sees only user-chosen references |

In the existing logs, any comparison across these arms is confounded by model, settings, prompt version and run
count. We therefore report them only as exploratory observations (Section 6.12 (old manuscript Section 5.11)).

---

## 9. Threats, limitations and claims in full

First-revision text (X1-X7), except Section 9.2a, which was added after the RC1 runs. Section 9.10 (old manuscript Sections 8-9) summarise it and add X8. Sections 9.6 to 9.9 were moved here from the manuscript on 2026-12-23.

### 9.1 Threats to validity

#### 9.1.1 Construct validity

- **Metrics are proxies.** Every outcome in X3, X6 and X7 is a symbolic metric. MG-287 and X6 show that several of
  them fail construct checks, and two are gameable. Metrics capture selected constructs only (Yang and Lerch 2020;
  Lerch et al. 2025), and no metric was validated against listeners.
- **The analysis plan contained two construct errors.** We expected interval entropy to drop under pitch shuffle;
  it rises, as an entropy measure should. We also listed accent alignment, a rhythm metric, as one that should drop.
- **Circularity.** Chord context defines measurable pitch relations (Yeh et al. 2021; Choi et al. 2021). A separate
  point is our own argument rather than a literature finding. Measures such as chord-tone ratio and motif recurrence
  can rise because a plan or engine hard-codes them. They need not rise because the music has the property a listener
  would recognize. The system's own metrics were tested on the system's own output. Such checks are guards that need
  human-referenced bands. MidiGenesis's bands are calibrated on the project's own synthetic pieces. So they show consistency with the project's own assumptions about style,
  not with human practice. No reference group from outside the system was tested (for example a random-pitch,
  random-onset floor, or plans written by other authors). So each X6 pass licenses only a narrow reading:
  - chord-tone ratio falls when on-beat notes lose the chord membership the engines place;
  - stepwise ratio falls when the melody's steps are scrambled into larger intervals;
  - motif recurrence falls when recurring four-interval figures are destroyed;
  - leap recovery falls when leaps are no longer answered by a contrary step;
  - phrase development falls when consecutive two-bar phrases stop being related.

  Leap recovery and phrase development failed the same test in MG-287, and on its pieces stepwise ratio and motif recurrence fail too (later rerun). E64 later marked these four as invalid until fixed (Section 7.1). None of these passes says that a higher value
  marks better music.
- **Brief adherence was scored on stated attributes only** (tempo, key, metre, duration). Sections, requested chords
  and structure were in scope but were not scored in X2. The key was the project's declared key, not a key realised in
  the notes. The product's own adherence scorers (`promptAdherence`, `evaluateStructureAdherence`) were reachable only
  from test tools at the pin, where an accepted LLM plan's tempo and metre also replaced the brief's without a comparison (both changed later, Table T2). In the pinned build
  the product's own key estimate was not a clean note-only alternative. It multiplied the weight of the chord map's
  final root by 1.25, and per section it used the song's final chord (`estimateKey` in `src/analysis/analysis.cpp`;
  `evaluateStructureAdherence` in `src/analysis/structure_adherence.cpp`). A later notes-only option is listed in
  Section 4. In an exploratory check on a later build (a9fe87a1e0, not gated) it named the stated key in 22 of 26 of our own plans (95% interval 0.651 to 0.956;
  `research-review-audit/rp501-reader-errors.md`), and the asked key in 215 of 419 later funk songs (0.513, 0.464 to 0.562; `research-review-audit/rp452-key-accuracy.md`), so the scored key remains the declared key.

#### 9.1.2 Internal validity

- **X2 design flaw.** The brief's metre equals the preset's metre by construction (`exp/briefs.py`), and tempo and
  key reach the structured arm as flags, so only genre and duration could have separated the arms. Genre was not
  scored, and duration was not scored in the structured arm. The ceiling is a design artefact. Post hoc, the arms
  differ on genre (Section 6.12 (old manuscript Section 5.2)).
- **Post hoc analyses.** The genre, X3 level-map, X5 loss and X7 reference analyses were added after an adversarial
  review had seen the results. They are exploratory, and they correct interpretations rather than add claims.
- **X4 refusal codes.** The primary refusal rate counts exit-4 parameter errors, which the preregistered rule allows.
  The stricter exit-5/7 rate for invalid content is 24 of 80.
- **X4 fault substitution.** Dangling references could not be expressed, so we used unallocated and duplicate ids,
  and 56 of 80 invalid cases are out-of-range values. These are a narrower fault set than preregistered, and the
  stale and locked classes each exercise one comparison (Section 6.12 (old manuscript Section 5.4)).
- **X4 dependence.** Cases are sequential within 8 workspaces and exercise 12 fault types; they are enumerated
  checks, not independent samples from a fault distribution, so no refusal rate is estimated.
- **Unlogged runs.** X6 and X7 values come from 360 unlogged `analyze` runs with unchecked return codes (deviation 9).
- **X6 re-serialisation confound.** Perturbed pieces were re-serialised and the base was not, and no identity
  re-serialisation was run, but one added later moved no metric (Section 6.12 (old manuscript Section 5.6)).
- **Analyzer limits.** For its melody metrics the analyzer reads only the first lead track, or the highest pitched track if there is no lead. On the pinned build theme recurrence is unknown (not measured) for MGL songs.
  Melody metrics on multi-lead pieces may miss material.

#### 9.1.3 External validity

- **One machine, one build, one compiler** (MSVC 19.51, recovered post hoc; deviation 18). X1 says nothing about
  other platforms. Missing dependencies and environment drift are measured leading causes of failed re-execution
  (Trisovic et al. 2022; Samuel and Mietchen 2024).
- **Offline path only.** No X1-X7 experiment called a language model. The 20 MGL fixtures, however, were written
  earlier by an LLM coding agent (Claude Code; Section 5.6 (old manuscript Section 4.3)). The product's LLM-planning path is covered by
  exploratory logs and by X8's offline replay of recorded plans (Section 6.12 (old manuscript Section 5.8)). No model is called.
- **Material.** The briefs sample 24 of 52 presets with template prose, but 19 of the 24 seed-1 prose projects used
  for X4-X7 are `progressive_trance`. The MGL fixtures were written by one LLM coding agent (Claude Code). Neither set
  represents real users' requests.
- **Small pools.** X7 used 10 candidates per brief.

#### 9.1.4 Conclusion validity

- Several endpoints are descriptive with Wilson intervals and no test, as preregistered.
- X3 has only 6 strategies per parameter, so its Wilson intervals are wide (0.61-1.00). Its ρ ≥ 0.8 endpoint ignores
  magnitude: one drum strategy passes with a 2% change.
- X7's within-brief correlations rest on 10 candidates each (standard error about 0.33 per coefficient).
- Exploratory provider runs have one run per cell and cannot support inference.

### 9.2 Limitations (first revision)

1. **Single machine.** All runs used one Windows 11 machine, one MSVC build and Qt 6.11.1. The manifest does not
   record the compiler version; it was recovered post hoc from the build tree (MSVC 19.51.36260.0; deviation 18).
2. **Template briefs caused the X2 ceiling,** and the offline parser mapped 18 of the 23 non-default genre names to
   its default preset. A paraphrase follow-up is exploratory and not part of this comparison; one was run later on another build
    (`research-review-audit/rp409-rp760-briefs-and-workflows.md`).
3. **Metric construct issues.** Interval entropy and accent alignment were misclassified in the analysis plan.
   Accent alignment failed velocity invariance. Earlier, leap recovery and accent alignment were gameable.
4. **Gap fill not exposed.** The command line reports 39 of the 110 registered metrics, so `interval.gap_fill` (and 70
   others) could not be measured without an in-process harness, which this paper does not add.
5. **X4 scope.** Single process, sequential commands, one principal, command-line path only. No AI actor, no
   concurrent writers, crash recovery, studio or MCP path, no stale-but-non-conflicting edits, and no edits under
   locks that should have been accepted. RP-543 later sent 354 built edits that were late but shared no note with the first (24 songs, build a9fe87a1e0, not gated): all were refused, as designed.
6. **No false-refusal measure.** We measured protection, not completion. SeraEdit's R1 manuscript reports measured
   false refusals: 34 of 110 live-model tasks and 3 of 20 valid controls, the latter from an export limit (both numbers are also in the published abstract).
   IteraSong reports task completion. Our lack of either is a gap, not a strength. Refused proposals leave accepted
   state unchanged; this follows from deferred-update designs (Kung and Robinson 1981; Bernstein et al. 1987). It says
   nothing about how often valid work is refused. RC1 entry E06 later measured one narrow case: 0 of 300 allowed one-note edits beside a region lock were refused (Section 7.1). Two exploratory checks on another build (a9fe87a1e0, not gated; 28 made-up songs) add two cases. With a lock on another part, `auto revise` was wrongly refused on all 28 songs (fixed later). With the option `--merge-stale`, 53 of 53 late edits that shared no note with the first edit were accepted; without it, late edits were refused as designed (`research-review-audit/rp397-rp399-rp679-edits-and-diff.md`). A later exploratory check (RP-790, another ungated build, 15 made-up songs, 52 edit kinds) found that most kinds pass, but not all: 282 edits that did not reach the locked material were refused and 2,897 were accepted. The refusals have five causes, most of them in applying a whole plan to a song with locks (`research-review-audit/locks-on-other-parts.md`). This is not a rate: the edits were chosen, not sampled from use.
7. **Literature is mostly indirect.** The reasons for transactional edits (C07) and persistence (C09) rest on
   transaction, recovery and groupware literature by analogy. The network boundaries (C10) and the provider layer
   (C11) are design rationale. Persistence (C09) was designed, not measured, at the first revision; RC1 entry E08 later measured stopped processes only (Section 7.1). For role specialization (C04), the
   in-domain comparisons found are mixed and unmatched. The one single-agent comparison is mixed on an automatic
   aesthetics predictor: the single agent beat ComposerX on all four axes but not CoComposer (Xing, Plaat and van Stein
   2025). One reason for roles is that staged workflows make failures attributable to a stage or role. Support for it
   is partial (people trace errors to a step; automated attribution is unreliable), and the reason is conceded.
8. **No human evaluation.** No listening, rating or usability data exist for this paper. Owner listening notes in
   lab files are excluded.
9. **Some counts come from an unpinned binary.** Strategies (292), genre presets (52) and MGL constructs (126) were
   re-taken from the pinned Release binary and match the earlier inventory. Metrics (110), mutation operators (66),
   crossover kinds (5), arrangement templates (108) and MCP tool contracts (70) have no listing command in the pinned
   build. Its tree has no MCP server executable. These counts come from a main-checkout binary with uncommitted edits.
   The MCP count is 70: the catalogue and source at the pin agree, and the README's 69 was wrong.
10. **Single model versions.** All provider observations used one Claude version and one Qwen version.
    Model versions were recorded, not pinned, at the pin: pinned snapshots were on offer but not used, and no check
    compared the requested with the served model (Section 2.4).
11. **The direct-notes path and the musical work of 11 of the 20 roles are untested** in any experiment here. RC1 entry E36 only checked, with mocks, what the 17 roles that have tools may change.
12. **Incomplete X5 procedure.** The preregistered MIDI export and re-import roundtrip and the tempo and metre map
    comparisons were not run.
13. **No systems measurements** beyond command wall time (about 24 ms per logged command for X1-X3 and X5-X7; 132 s
    for 2,387 X4 requests). Project sizes, memory and build time were not measured.

### 9.2a Limitations found in RC1: cut role answers, who wrote the notes, and the order of the arms

14. **Cut role answers, and who wrote the notes.** This concerns the paid lines whose route asks several roles:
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
    `:260` at f30c9b8d). What the exploratory provider runs of Section 6.11 and Table T10 lost was not counted
    either. X1-X8 called no model and are unaffected. The comparisons of arm C use its plan, so they are unaffected
    too. The plan validator is a separate path: it refuses an invalid plan and has no silent fallback (Section 2.1,
    step 3 of the AI song flow).
    *Code.* At 3190b5597: `src/orchestration/role.cpp:265-276` (fallback label),
    `src/orchestration/coordinator.cpp:312-321` (offline engine named as the author of a proposal) and
    `coordinator.cpp:518-535` (only a role's first review is logged). Section 9.8 (old manuscript Section 8.2), item 19 gives the same
    limit.

15. **Order of the arms in the paid runs.** In RP-031 arm C ran after arms A, B and D in every block, and the repeat
    samples C2 and var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium cells. A change
    at the provider over those hours cannot be told apart from a difference between arms. This was found from the
    request times in the stored logs before any adherence value was seen (rulings §190; Section 9.9, item
    4). The results are in Slot G (Sections 7.5 and 7.6) and in `v2/rp031-report-v2.md`. The supplement blocks R-1 to
    R-6 are described, without a test, in the same slot and in `../research-review-audit/rp-paid-items.md` Section 2.

### 9.3 Claims not made: first-revision list and evidence notes

- **No better music, quality, coherence or creativity,** in absolute terms or against any system in Table 1 of the old manuscript (Section 1.8). No
  listening test was run. No matched comparison with ComposerX, CoComposer, ByteComposer, Libretto, Text2Score,
  IteraSong, M6(GPT)3, SeraEdit, StruSpec or any other system in Table 1 of the old manuscript (Section 1.8) was run. M6(GPT)3 reports a listening test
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
  Our statements are limited to the sixteen works in Section 1.8 (old manuscript Section 2) and in Section 1 of this report. They are
  worded "not found among the sixteen systems examined".
- **Not that tools improve outcomes.** Tool use ranged from 0 to 520 calls with settings, LLM tool-grounded diagnosis
  is blocked, and the diagnosis tool misled on 2 of 4 songs in an exploratory trial.
- **Not that metrics measure quality.** X6 and MG-287 are construct checks with failures. X7 shows that most
  candidates are non-dominated, not that Pareto selection picks better pieces, and not that the composite discards
  trade-offs more than a random ranking would.
- **Not cross-machine or LLM-level determinism.** X1 covers one build, one machine and fixed inputs.
- **Not a privacy guarantee.** There is no traffic capture; RQ10 is deferred.
- **Not edit safety beyond X4,** and not safety for AI-proposed edits. X4 covered single-process, sequential
  command-line edits from one principal, with the lock carried as a flag in the submitted score and no false-refusal
  measure. Persistent locks across actors rest on repository tests only (an agent's edit and an MCP proposal are refused).
- **Not that the plan/engine separation causes any result.** No ablation tested it.
- **Not originality or legal non-infringement.** Similarity measures can flag near-literal overlap with stated
  references (Yin et al. 2022; Malandrino et al. 2022), at an error rate that X1-X8 did not measure (made-up pairs were measured later; Table T11, RQ19). But see Velardo et al.
  (2016): melodic similarity has no agreed definition or shared ground truth, so a flag is not proof of copying.
  Screening exists in the core but was not tested in X1-X8. Neither provenance records nor such a screen trace material a
  language model imports from its training data. Reference and licence labels are user declarations checked only for
  form. At the pin the app version is stored per workspace, not per revision (per revision since 99d77469, Table T2).

<!-- source: manuscript.md at commit 738e97a45 (before the REV-16 split), heading "9. Claims not made": the evidence notes behind its claims list, from the second sentence of the paragraph after the list -->

The notes below give the evidence behind some of these items. They are kept from the pre-split manuscript
(commit 738e97a45), section "9. Claims not made".

- **No better music, quality, coherence or creativity,** absolutely or against any system in Table 1 of the old manuscript (Section 1.8).
- **Not that a plan language beats direct LLM notes.** The direct-notes arm is blocked, and X8 compares plans only with
  a rule parser on declared metadata. In StruSpec, a correct contract shown before generation lowered first-attempt
  success (Ding 2026), so a typed intermediate language is not automatically a better interface.
- **Not that "compiles" means correct, or that models write valid MGL unaided.** MGL validation is an admission check
  (compare StruSpec's 81.03% compiled and 15.98% correct; Ding 2026); X8's 79 plans with unrealised constructs show
  that accepted is not realised, and its inputs were accepted after up to two repair turns.
- **Not that roles or tools help, or how models compare.** The registered arms are blocked; later exploratory studies tested only whether the validator accepts more plans with tools (Sections 7.3 and 7.4). X8 contrasts no models.
- **Not that metrics measure quality,** or that Pareto selection picks better pieces (X6, X7, the earlier metric
  study).
- **Not cross-machine or LLM-level determinism** (X1, X8: one machine).
- **Not a privacy guarantee, edit safety beyond X4, or safety for AI-proposed edits.**
- **Not that the plan/engine separation causes any result.** No ablation tested it.
- **Not that realised plans have long-range structure.** No long-range structure measure was computed on realised
  plans against a human reference, and the plan route was not compared with learned full-song generators.
- **Not that generated melodies are free of memorised material.** MGL's `THEME ... MOTIF` carries literal pitch
  sequences written by the model (137 of the 183 replayed plans contain one), and the compiler realises them. The only
  screen compares output with a user-approved library, not with any model's training material. The 137 sequences were
  not screened against any melody collection. An offline screen against public-domain tune corpora would give a lower
  bound only.
- **Not tamper-evident provenance or note-level attribution.** The record is inspectable by its user, but it lives in a
  user-writable file. In the version history the model label is kept only on agent patches and approvals; the song also holds it for each plan request and for role answers from tool use, but not for every other role request. Records are per revision of the
  whole score, so they do not show which notes a person or a model wrote.
- **Not originality or legal non-infringement.** Similarity screens can flag near-literal overlap with stated
  references (Yin et al. 2022; Malandrino et al. 2022; studies with no copying ground truth or with cutoffs fitted on
  the authors' own cases). But see Velardo et al. (2016): melodic similarity has no agreed definition or shared ground
  truth. Similarity and diversity measures are corpus-relative diagnostics, not legal tests. A similarity screen is not
  a sound check and must not become a revision target. The screen was not tested in X1-X8; a later exploratory check on made-up pairs is in Table T11 (RQ19).

### 9.4 Future work (first revision)

1. Run the blocked provider arms (RQ01, RQ04, RQ05, RQ11) under an approved cap, with matched budgets, several runs
   per cell and pinned model versions.
2. Replace template briefs with paraphrased and free-form briefs, scoring sections and requested chords as well (a first paraphrase check was run on another build; Section 9.2, item 2).
3. Add an in-process metric harness so all 110 metrics (the registry at the pin f30c9b8d, `docs/metrics/metric-registry.json`; 124 on main at fc78084ba, 2026-12-06; 153 at 39b9708ea, 2026-12-22; Section 9.10 (old manuscript Section 10.2)), including gap fill, can be measured; fix the interval-entropy
   direction (and accent alignment's assignment) in future preregistrations.
4. Extend X4 to concurrent writers, crash injection, the MCP and studio paths, and a false-refusal measure on
   realistic valid edits; add stale-but-non-conflicting edits, a commit that clears a lock and edits at once, a
   `lock_change` from a non-person actor, valid edits to unlocked tracks while others are locked, a randomised class
   order, and an AI actor. How often valid edits by an AI are refused was not measured, and no such run is planned. Parts were run later on other builds (Section 9.2, items 5 and 6).
5. Re-run X3 at the declared integer levels as a test fixed in a plan before the run, and report response magnitude, not only ρ.
6. Complete X5 with the MIDI export and re-import roundtrip, tempo and metre map comparisons, and categorised
   decompiler messages. RC1 entry E07 re-imported and re-exported 50 items, but did not compare the first export with the composition.
7. Add graded degradations to X6 (the null-perturbation control has been run since), and environment perturbations (working directory,
   environment, thread count, second machine) to X1.
8. Run the deferred tests: traffic capture (RQ10), crash injection and archive roundtrip (RQ09), and reference-overlap screening error rates on real music (RQ19; made-up pairs were run on 2026-12-22).
9. Repeat X1 with the pinned build across machines and compilers (a later build matched on a Mac; `manuscript.md`, Section 7). The planned RC1 reproduction in Section 11 covers the RC1 runs, not X1.
10. Check the cited SeraEdit sections and numbers against the SoftwareX version of record, and the M6(GPT)3 plan
    schema and evaluation against its IEEE ICMEW version, once those are reachable; measure false refusals as SeraEdit
    does.

### 9.5 Conclusion (first revision)

MidiGenesis is designed so that a language model writes a plan in a schema- and range-validated language. Seeded
engines write the notes. Changes made in a workspace are revisioned and checked. This paper tested the deterministic
substrate of that design, offline, at one pinned build on one machine, with no language model. On that path, X1 found
byte-identical repetition (same machine and build) for fixed inputs and seeds. X4 found that the command line refused
every injected stale-token, locked-flag and invalid whole-score edit. It accepted one kind of valid edit, made before
any lock existed. X5 found that MGL fixtures roundtripped almost without loss. Engine-generated projects, by contrast,
lost same-pitch overlapping notes, which the decompiler drops with a counted warning. No ablation tested whether the
plan/engine separation causes any of these results. The same experiments also show limits. Our template briefs tied
the arms on the scored attributes, partly by design. The offline parser mapped most genre names to one default preset
(X2, post hoc). The density test sampled only three integer levels, and an energy parameter acted only as a few
thresholds (X3). Several metrics failed or were misassigned in construct checks (X6, MG-287). The composite score's top
three kept non-dominated candidates at the rate of a random ranking (X7). An earlier benchmark went against its own
hypothesis (MG-286). An adversarial review found several of these points after our first analysis. We report them as
corrections.

The paper does not test the questions that matter most for an LLM-first composition tool: whether plans beat notes,
whether roles or tools help, and how models compare. Those registered arms are blocked; later exploratory tool studies covered plan acceptance only (Sections 7.3 and 7.4). When they run, replay
can remove engine variance from those comparisons on the same build and machine. The compile step after an accepted plan can be re-executed on the same
build and machine (X1, X8). Pinning and archiving a complete environment is expected to address a leading cause of failed
re-execution. It is not expected to address data, path or nondeterminism failures (Trisovic et al. 2022; Pimentel et
al. 2021). In one study of Python software projects, pinning dependency versions repaired 859 of the 1,921 builds flagged as broken by dependencies. In a checked sample 16 of 50 such flags were false alarms (Mukherjee, Almanza and Rubio-González 2021). In a preprint that audited 72 replication packages from sociology, 40 could not be checked, most often because data were missing (Ikeuchi and Imai 2026). Available code, documented settings and recorded
derivation trails make it possible for reviewers to inspect how results were produced. That does not mean that they
do (Pineau et al. 2021; Raji et al. 2020). LLM results remain recorded but not shown to be reproducible. Local Qwen
repeatability is untested.

### 9.6 What the evidence reaches, per pipeline step

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 9.7 Alternative explanations and falsifying conditions

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 9.8 The main paper's list of limitations (its Section 8.2)

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 9.9 The main paper's list of RC1 limitations (its Section 8.3)

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

### 9.10 The main paper's Sections 7 to 10 as written before 24 December 2026

Copied word for word from the main paper on 2026-12-24, before the main paper's sections were shortened. Unprefixed section, slot, table, item and limitation numbers in it are those of the main paper at commit c2afc8fc9a.

#### Main paper 7.1: Principal findings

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

#### Main paper 7.2: Per pipeline step

What literature, tests and runs say about each pipeline step (plan, structure, tools, revision, metrics, re-execution) is in technical report Section 9.6.

#### Main paper 7.3: Alternative explanations and falsifying conditions

An alternative reading of the evidence for each step, and the result that would falsify its claim, are in technical report Section 9.7. One example, on revision: The gain from a repair loop may come from verification plus resampling rather than from located feedback (Stechly et al. 2025), although for two small models with six text constraints at once, repair with located tool feedback and past examples did better than resampling (Zhang et al. 2025b).

---

#### Main paper 8: Limitations

#### Main paper 8.1: Threats to validity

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

#### Main paper 8.2: Listed limitations

Beyond the threats above (full list of the earlier limitations in technical report Section 9.2):
1. One machine and one build: technical report Section 9.8, item 1.
2. **No language model was run in X1-X8;** X8 replays one recorded, accepted answer per cell (Section 5.8). Models were
   called only in the RC1 paid lines and the later exploratory studies (Section 6).
3. The prose parser and its misread keys and genres: technical report Section 9.8, item 3.
4. **Metrics:** our plan gave two to the wrong test, one failed velocity invariance, two were gameable in the earlier metric study, and 71
   of 110 (gap fill among them) could not be reached from the command line on the pinned build (a later build reports all, technical report Table T2).
5. **X4** has one principal, sequential command-line edits and no false-refusal measure, which SeraEdit's R1 manuscript
   reports (RC1 entry E06 measured one narrow case on the later build: 0 of 300 allowed edits refused, Section 6.2); unchanged state after a refusal follows from the design (technical report Section 9.2).
6. **X5 and X8 roundtrips** use compile, decompile and compile only; MIDI export and re-import was not run.
7. **Unrealised constructs:** 79 of 183 recorded plans carry constructs the compiler validates but does not generate. Our examples used both kinds, so another reference could give another count.
8. What was not tested, and counts from an unpinned binary: technical report Section 9.8, item 8.
9. Musical scope: Western, twelve-tone styles: technical report Section 9.8, item 9.
10. Results that depend on the C math library: technical report Section 9.8, item 10.
11. Locks bind roles, not authenticated callers: technical report Section 9.8, item 11.
12. No cost or energy accounting beyond recorded spend: technical report Section 9.8, item 12.
13. Selection toward typical output: technical report Section 9.8, item 13.
14. **How much the plan determines** the music was not measured on the pinned or the RC1 build. Two later exploratory runs looked at it. Two plans for a brief differed about six times as much as two seeds of one plan (Section 5.8). When one plan field was changed at a fixed seed in 28 plans, its own measure moved more than with another seed, for all five fields tried (`research-review-audit/rp601-rp606-rp214-seed-spread.md`). Both used averages over whole songs; neither says what a listener hears.
15. Thin direct literature for some claims: technical report Section 9.8, item 15.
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
18. Scope of the literature audit: technical report Section 9.8, item 18.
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
20. Limits that appeared only in the RC1 run outputs: technical report Section 9.8, item 20.
21. RC1 was a dry run: technical report Section 9.8, item 21.
22. Owner listening would be one listener, and was not held: technical report Section 9.8, item 22.
23. Lane O ran beside the frozen lines: technical report Section 9.8, item 23.
24. Checks that need a person or a device were not observed: technical report Section 9.8, item 24.
25. User and listening questions are unmeasured: technical report Section 9.8, item 25.

#### Main paper 8.3: RC1 limitations

RC1 is exploratory. Most limitations below were written before the results were read and hold whatever they are, and Section 8.1 still applies to every
symbolic metric used in RC1. Limits already listed in Section 8.2 (items 16, 17, 19 and 21-23) are not repeated.

**Design**

1. One frozen build: technical report Section 9.9, item 1.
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
5. Arms that do not differ as registered: technical report Section 9.9, item 5.
6. **One model id, one route per line.** Paid lines used one pinned model id (`claude-opus-5-5`, as listed on
   2026-12-09) and one route and template per line; arm C's template differs from that of arms A, B and D (Section 6, Slot G). Results may not hold for other models, versions, routes or
   effort settings, or for another wording of the same instruction: in a study of 20 models, most of them small open ones, rewording changed both scores and rankings (Mizrahi et al. 2024).
7. The next study is not registered: technical report Section 9.9, item 7.

**Measurement**

8. One General MIDI render: technical report Section 9.9, item 8.
9. The listening packet uses a newer build: technical report Section 9.9, item 9.
10. Fields that were not recorded: technical report Section 9.9, item 10.
11. What "tools" means depends on a flag: technical report Section 9.9, item 11.
12. The tool route of arm B as registered: technical report Section 9.9, item 12.
13. The same model id may not mean the same model later: technical report Section 9.9, item 13.

**Analysis**

14. Intervals of Newcombe's method 8 that carried the label "method 10": technical report Section 9.9, item 14.
15. A validity guard can stop an entry: technical report Section 9.9, item 15.
16. Definitions fixed during the runs: technical report Section 9.9, item 16.
17. Route failures are classified by a rule: technical report Section 9.9, item 17.
18. Null and negative results get equal weight: technical report Section 9.9, item 18.

**Process**

19. Deviations: technical report Section 9.9, item 19.
20. Drivers changed after protocols froze: technical report Section 9.9, item 20.
21. Stale fields in the operator log: technical report Section 9.9, item 21.
22. Key switches and second attempts: technical report Section 9.9, item 22.
23. Booked cost differs from billed cost, and a gap is unreconciled, never reported as zero: technical report Section 9.9, item 23.
24. Lost or overwritten attempts and false stops: technical report Section 9.9, item 24.
25. Readiness gaps known before the freeze: technical report Section 9.9, item 25.
26. T2 closed before its planned end: technical report Section 9.9, item 26.
27. E44 is not run of record: technical report Section 9.9, item 27.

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
31. Later lines were designed after earlier results were known: technical report Section 9.9, item 31.

---

#### Main paper 9: Claims not made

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

#### Main paper 10: Open tests and the planned 400 USD study

Sections 10.1 and 10.2 list tests this report could not run. The planned 400 USD study, as written, does not run these arms or reruns
(Section 10.3). Its latest draft has a tools-on against tools-off
contrast, which is not the tool-grounded diagnosis arm of Section 10.1. It scores its own endpoints on realised notes, which touches Section 10.2, item 3 only for its own
briefs. The tests stay open for later work under a separate approval.

#### Main paper 10.1: Arms that did not run

Eight arms of the analysis plan could not run (technical report Section 8, Table T11). Five need provider calls under an approved cap or
a product feature: direct-notation LLM writing against MGL plus engines and against engines only, roles against a
budget-matched single agent, tool-grounded diagnosis, a matched Claude-Qwen comparison with pinned model versions, and
an album-level plan (the pinned build had no album layer; the album claim C18 is a design proposal, and RC1 entry E31
could not estimate its registered contrasts on the frozen build). Three are deferred: persistence under power loss (RC1 entry E08 covered
killed processes only), a traffic-capture test of the network boundary, and error rates of the reference-overlap screen on real music (made-up pairs were measured later, technical report Table T11). X8 covers a sliver of the first
arm at no cost, recorded plans against the offline parser on declared attributes; the direct-notes arm remains
blocked.

#### Main paper 10.2: Planned reruns and deferred tests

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

#### Main paper 10.3: Candidate questions

Moved to `candidate-studies.md`, section "Candidate questions as the main paper stated them".

---

## 10. Simulated review waves and fact audit

Earlier, while a submission was still planned, we ran two review waves and a fact audit. All were **done by LLM
agents, not people**. The first wave used a review panel **simulated by LLM agents, not people**. Six agent referees
each took the lens of one field: music information retrieval, LLM agents, human-computer interaction, evaluation
statistics, software systems, and ethics and creative practice. Each read the claims assigned to its field, searched
the literature through a metered scholarly index and read open-access full texts. They raised 63 objections, 29 of
them major. Separate agent verifiers re-read every cited work. A work entered the paper's evidence only on a
verifier's "supports" verdict. The verifiers caught 14 false or overstated referee statements. We answered 5
objections with verified counter-evidence, 2 with evidence plus narrower wording, 34 by narrowing a claim and 20 by
concession. We recorded 2 as already answered. None was dropped. Thirteen supporting links and 30 contrary or context
entries were added. The record is in git history at 9b6750ccc, folder `docs/lab/paper/archive/review-wave1/`: reports, verifications, decisions, and a
claim-strength register graded before and after. The first wave's major objections, and where they changed the
paper:

- **Novelty of the pattern** (agents). A model writing a formal artefact that a deterministic program executes is
  established outside music (Section 1.1). We now say MidiGenesis is a music instance of that pattern; what differs among the sixteen systems compared is
  the instance and its audit.
- **Music-trained generators and learned structure** (MIR). Layout-conditioned learned models recover long-range
  structure without an LLM plan, and structure scores and listener ratings come apart. Music-trained generators are
  named as the stronger comparator class, outside our comparison (Section 3.1), and no structure claim is made for
  realised plans (Section 9.10 (old manuscript Section 9)).
- **X8 key adherence** (MIR, statistics, agents). The key contrast measures the rule parser's phrasing coverage on the
  tuning prompts, not the models; the abstract and conclusion now say so.
- **X7 is uninformative** (statistics). With 10 candidates and five independent objectives, 8.13 non-dominated
  candidates are expected by chance, which X7 observed (Section 6.12 (old manuscript Section 5.7)); the rerun's secondary endpoint is redesigned
  (Table 10 of the old manuscript (Section 6.12)).
- **Statistics** (statistics). Pseudo-replication on one preset and the missing sample-size step are now named threats.
  "Reproducible" is defined as same-machine, same-build repeatability, and outside readers cannot yet re-execute the
  study. The planned RC1 reproduction keeps this line: step W and Linux Track A use the same host, and only the macOS
  step uses an independent host (Section 11). That step reruns RC1 offline entries, not X1 or X8, on another build and
  CPU architecture, under tolerances, not byte identity, so it would not test the single-machine determinism limit.
- **Determinism across machines** (systems). At the pin, the Gaussian sampler, the four chaotic maps and at least six further generator
  files called library transcendental functions (the sampler and the four chaotic engines were replaced by a portable
  implementation after it, Table T2), so byte identity holds for one binary and runtime library (Section 6.12 (old manuscript Section 5.1), limitation 10 of Section 9.8);
  the second wave added that these calls reach default humanisation and `contour_wave`.
- **Locks and the command line** (systems). Locks bind roles, not authenticated callers, and every command-line call
  acts as the person (Section 2.9 (old manuscript Section 3.6), limitation 11 of Section 9.8). A partial fix is on main since then; an agent with shell access can still pass the option that clears a lock (limitation 11 of Section 9.8).
- **Spend and resend bounds** (agents, systems). By construction the layer bounds, where a limit is set (by default for Claude in the AI song flow, not for a local model), the request count and declared
  output; the money bound is an estimate, and resend below the application layer is untested (Section 2.9 (old manuscript Section 3.4)).
- **Editability and export losses** (HCI). "Editable" became "standard-format"; no export was opened in a DAW or
  notation editor for this study, and MusicXML export losses are listed in part (Section 2.9 (old manuscript Section 3.8)): church-mode key signatures and notes after the last section are lost
without a notice (exploratory check, later builds; `research-review-audit/rp318-rp490-musicxml-and-schemas.md`).
- **Disclosure through tools** (ethics). Tool-using role tasks sent note content (Section 2.9 (old manuscript Section 3.4); Section 3.3
  of this report).
- **Memorised melodies, cultural scope, AI involvement, effects on musicians** (ethics). Model-written motifs reach
  the notes unscreened (Section 9.10 (old manuscript Section 9)). The musical scope is Western and twelve-tone (limitation 9 of Section 9.8).
  The statement on AI assistance now lists the agent work. A short section on ethical considerations was added
  (manuscript "Ethical considerations").
- **Missing co-creation and closest-work literature** (HCI, systems). Added to Section 1.8 (old manuscript Section 2) and to Section 1
  of this report.
- **Album claim** (MIR). Kept, as the project's claim set requires, but marked as a design proposal: no study of
  generated albums exists and RQ18 has not run; album coherence also rests on thematic and lyrical threads that a MIDI
  plan does not represent.

Under a fixed rubric, the first wave left 3 claims at grade A, 12 at B, 5 at C and none at D; before it, the split
was 4, 11, 5 and 0. One claim fell from A to B (the spend bound).

**Citation health.** Every work in the source register with an identifier (644 of 665; 21 without one or not indexed)
was looked up in a scholarly index for retraction, type, date and a version of record. None was retracted. None of the
works we label as preprints has a version of record we could match by first author and title. For 302 of the 310 works
then behind counted links (313 now; `paper/validation-report.md:7`), the newest citing works seeded the second wave; the other 8 had no citing page. A second
look-up on 2026-12-12 covered the whole register of 693 works, of which 27 have no DOI or arXiv number. No work was marked as retracted or
withdrawn, two have a published correction that changes no claim, and three works that we list as preprints now have a published version,
which we did not read (rulings §243).

**Counting rule, link count and unreviewed links** (added 2026-12-09 from
`docs/lab/research-review-audit/rev09-evidence-separation.md`, sections 8-10). Counts are those of the literature
register, not of the works cited in this report. Line numbers of `integrate.py` are those at 3190b5597.
- *Rule as applied.* A link counts when it was read in full text, an independent link review under that reason
  records identity ok, locator checked, finding accurate and verdict `supports`, the work is not already counted under
  the reason, and, for links merged at revision 3 or later, a source URL and cache sha256 are recorded
  (`paper/tools/integrate.py:278-284, 346-349`). Directness is not a condition. A reason passes with at least two
  counted links, direct or not (`integrate.py:364`). Indirect links are reported as a separate count
  (`integrate.py:482`; `paper/validation-report.md:9`). The search design's line "Abstract-only and indirect links are
  reported separately" (`paper/search-design.md:46`) can be read as excluding indirect links. The tool reading is the
  one applied, from the first integration on: commit 643eb104d already counted 126 indirect links of 201 (rev09
  section 8).
- *What it costs.* The link count does not measure support. If only direct links counted, 21 of 80 reasons would fail
  the two-work minimum: 13 with one direct work and 8 with none (rev09 sections 5 and 8).
- *392 against the 120-300 bounds.* The bounds come from the research brief: 80 reasons x 3 works = 240 links, bounds
  120-300 (`docs/lab/engineering/research/research.md:21`). Only the floor of two counted links per reason is enforced
  (`integrate.py:364`); no tool fails on a total above 300 or on a reason with more than 3 works. The upper bound was a
  planning figure, never applied, and is not a recorded deviation in `paper/deviations.md` (rev09 section 9). The
  count passed 300 with the revision-3 merges (commit 3b955a8bb, 351 links) and reached 392 at commit 53d7ed127
  (rev09 section 9 table). Capped at 3 works per reason, the 392 would be 239. The other 153 are works beyond the
  third, added to answer review and red-team findings. So 392 counts verified links, not independent support. The
  figures that matter are 196 direct links, 313 distinct works and 59 of 80 reasons with two direct works (rev09
  Summary and section 9).
- *Unreviewed links.* The "Links without any review: 2" of the validation report (commits 3dc20cd66 to a6f090f39) are
  RoCo (doi:10.1109/icra57147.2024.10610855) under C04-R3 and AGDebugger (doi:10.1145/3706598.3713581) under
  C05-R4. Both are outside the 392 and uncounted (`paper/claim-evidence-matrix.csv:96, 122`). Until 2026-12-12 neither got a link
  review under its current reason. Neither would count as read: RoCo was rated partial under C04-R4, and
  AGDebugger's finding was accurate only in part. RoCo now qualifies C04-R3 (ruling 187). Neither is cited as evidence in this report or the manuscript
  (rev09 section 10). On 2026-12-12 both, and Laban et al. (arXiv:2604.15597) under C07-R4, were reviewed under their
  current reason: partial, not counted (ruling 192). The register now lists no link without a
  review (`paper/validation-report.md:8`). The counted totals are 392 links, 313 works (317 before repeated keys were merged on 2026-12-12), 196
  indirect (`paper/validation-report.md:6-9`).

**Fact audit.** Five agents checked 586 statements of the manuscript: every number, every finding attributed to a
cited work and every statement about the code. They checked them against the committed result files, the code at the
pin and the verified findings. Of these, 551 were verified, 30 were wrong and 5 could not be verified. The wrong and
unverifiable statements were fixed or softened, and one was kept with a stated reason
(`archive/review-wave2/fact-fixes.md`, git history, 9b6750ccc). None changed a measured X1-X8 result. They were stale post-pin counts, author
lists, section cross-references and descriptive statements. Examples are the description of X4's edits and the number
of fixed audit items.

**Second wave.** Five further agent referees took lenses the first wave lacked: computational creativity and
composition, programming languages, research software engineering, music copyright and licensing, and DAW production
practice. Each read 8 claims, so that every claim had two readers. They raised 49 objections, 20 of them major.
Verifiers checked 58 candidate works and caught 14 false or overstated referee statements. We answered 3 with
verified evidence, 32 by narrowing and 14 by concession. Seven counted links and 31 contrary or context entries were
added. The record is in git history at 9b6750ccc, folder `docs/lab/paper/archive/review-wave2/`. The major objections, and where they changed the
paper:

- **"Typed" and "roundtrip"** (programming languages). MGL is now called schema- and range-validated, with what is
  checked stated (Section 2.9 (old manuscript Section 3.2)); the roundtrip is note serialisation into an engine-free plan, not recovery of the plan
  (manuscript Abstract, Sections 5.5 and 5.8).
- **Repair content** (programming languages). X8's harness sent full diagnostics with hints; the product sends codes
  and locations only, so the 125 of 183 accepted within one repair turn do not estimate the product; the Qwen part of that count (58) also rests on the lost raw record (Section 6.12 (old manuscript Section 5.8)).
- **Typicality** (computational creativity). Ritchie (2007) treats how typical an item is and how good it is as separate
  ratings, normally given by people. Guard bands, the reviser and the ranking favour output near the band, and
  no novelty measure balances them (limitation 13 of Section 9.8); whether accepted repairs make songs less novel was not measured; how much the plan determines was looked at only in two later exploratory runs, with averages over whole songs (limitation 14 of Section 9.8).
- **Reproducibility and artifact** (research software). Continuous-integration and study builds agree on pinned MIDI
  hashes on one operating system family; fixture hashes fail on a CRLF checkout; the artifact gaps, licence classes and
  the X8 check as a same-team repetition are stated (Section 11).
- **Marks, screening and consent** (copyright). Both export formats have fields for AI-involvement marks and the build
  writes none; "originality screening" is now reference-overlap screening, uncalibrated; consent records agreement to
  send, not rights to the material (Sections 2.9 and 9.10 (old manuscript Sections 3.8, 9), Ethical considerations).
- **Production practice** (DAW). The stale-edit guarantee is stated for turn-taking or branch-based work; articulation
  and per-note expression are outside the controlled parameters; section plans state arrangement targets but no
  automation; MidiGenesis runs outside any DAW (Sections 1.8 and 2.9 (old manuscript Sections 2 and 3.6); Sections 1 and 6.3 of this report).

After the second wave the rubric now counts a claim-level concession like a conceded reason. It gives 0 claims at A,
15 at B, 5 at C and none at D. C06, C15 and C16 fell to B, because each now states an unmeasured weakness of its own
mechanism (`archive/review-wave1/claim-strength.md`, git history, 9b6750ccc, section 'Round 2', the second review wave). Simulated waves do not replace review by people with
standing in these fields. They can miss what such people would see, and they can agree with themselves more than
independent referees would.

---

## 11. Reproducibility and artifact detail

At the pin, continuous-integration builds (windows-2022, Visual Studio 2022, Qt 6.8.3) and study builds (Visual Studio
2026, Qt 6.11.1) passed the same pinned MIDI hashes when CI was green: 21 SMF hashes of the MGL corpus (2 using
`contour_wave`) and 26 song hashes through default humanisation. This is agreement across two toolchains on one
operating system family, not a cross-machine study (deviation 18). We did not check whether any CI run failed on a hash
alone. Since then the CI test job runs on windows-2025, because four statistics tests differ by one ulp under the
windows-2022 runtime library (`.github/workflows/windows-ci.yml:153-156`); output identity therefore depends on the
runtime library, as limitation 10 of Section 9.8 states. The X1 census now runs in CI for the current main build, not the
pinned one (`regression.x1_census`, Table T2). The planned RC1 reproduction at the end of this section adds the first
independent host only with its macOS step, which has not run; the Linux step, on the same PC, was reviewed on 2026-12-15.

At the pin the fixture hashes were of LF files and failed on a CRLF-converting checkout (0 of 20; 20 of 20 after LF
normalisation); `.gitattributes` now keeps them LF (Table T2). X1 kept booleans, not output hashes, for the fixture
compiles. The artifact is not yet ready for an artifact evaluation. This report will not be submitted. The later 400 USD study needs
its own artifact. Known gaps:
- no persistent identifier;
- run outputs only in a private repository (since 2026-12-12);
- X8 outside `artifact-manifest.json` and recorded with absolute paths;
- the X4 command line not filled in;
- no compiler version recorded;
- no generator for the manifest.

Licences differ by class. The code is MIT. The model-written plans and their outputs fall under the providers' output
terms. SoundFonts used for listening renders keep their own licences. A per-class licence statement will accompany the
release.

RC1 evidence build. The RC1 build was frozen on `3190b5597` (freeze record `3b30d4a9b`, bin-root manifest
`cddd8b152`). The post-freeze gate 20261209T213937Z on `06b90be17` reported no failed test of 2007 Release and 921 core
tests (tests skipped by design are in these totals; counts from the ledger entry; the gate logs are not committed, so they are not verifiable from commits;
`v2/reproduction-C.md`). On 2026-12-09 the MG-769 pass record was corrected, because it had ticked tasks after the gated revision. MG-769
was reopened in main's local ledger (`3f9a0d94f`, 18:31 EST) and re-recorded pass at 20:25 EST (`6834610c2`) from
correction gate 20261210T001944Z on `539659b55`, which passed every step. Two earlier correction gates failed on
governance checks (20261209T225056Z, fixed by the reopen; 20261209T233207Z, fixed by `539659b55`). The reopen never
reached origin's tip. It changed no frozen input, binary or registration. The full sequence is in the RC1 disclosure
register's addendum and in MG-769 amendment 002.

Every offline RC1 entry that completed was traced to its source commit, program, command and settings, and RP-031 was traced
with the gaps named below and in that file (`research-review-audit/record-trace.md`; tables `record-trace.tsv` and `record-trace-rp031.tsv`). For
the supplement lines R-1 to R-6 only result files and request logs were matched to their hashes. All 35 offline entries that completed (25 with a result, 10 not estimable) and all 15,982 scoring
files of RP-031 match their hash lists. Not recorded per call for RP-031's 71 paid lines: program hash, key label and the 600 s limit.

Planned RC1 reproduction. On 2026-12-09 the owner set the order Windows, Linux, macOS. On 2026-12-12 at about 14:25 EST
the owner moved the Linux step to the front (deviation item 70, rulings §185). Each step is
reviewed by research before the next one starts. Step W, "same-host recomputation (Windows, same frozen binaries)",
recomputes every reported RC1 number from the stored outputs with the frozen bin-root binaries (manifest `cddd8b152`).
It makes no paid calls and requires exact equality (deviation item 40). It is a repeatability check, not an
independent reproduction. Linux Track A is "same host, same commit, alternate OS and toolchain (Linux under WSL2)"
(deviation item 38, `8d24fd057`). Its legs are A-L1 (dev fixtures), A-L2 (recompute from stored outputs) and A-L3
(offline re-execution of the RC1 offline entries), under the REV-13 section 4 tolerances. Re-execution uses
single-entry invocations only, never `run-all` or another closure run. It covers only entries that have a run of
record; E43 and E63 (holdout sealed), E26 (not run), E44 (not run of record; its E44-r2-analysis line is reported apart and not re-executed as a primary) and any other not-run entry are listed as not re-executed, and E39
is re-run only over staged records, as in its run of record. It is not independent. The
macOS step is "A-ind (macOS arm64): independent host, cross-platform, same project team" (deviation item 39,
`cb74b0013`). It is the first independent-host leg, not an independent group. It uses an unpatched
`macos-appleclang-release` build and cross-architecture tolerances. If a platform patch is needed, its legs are
reported as "not reproduced (platform patch needed)". Track B is retired, and the earlier Windows A2 and A3 legs are
dropped. The Linux step was reviewed on 2026-12-15 (rulings §257); its outcome is in Section 11.1. The Windows and macOS steps have not started. No leg recomputes or re-executes E26, which was not
run (rulings §98; Section 9.10 (old manuscript Section 10.2), item 6). A call that hits an analysis timeout the record did not hit counts
as a mismatch and is not rerun. The frozen build stores no field for the 600 s request timeout. Plan:
`docs/lab/research-review-audit/rev13-reproduction-plan.md` (REV-13). Commands:
`docs/lab/research-review-audit/trackA-commands.md` (revision 4, frozen on 2026-12-12 at commit 4f56a80b1; rulings §194).

**Hash scope (10A.4-6).** The record names four kinds of hash. Each covers a different object, so a match on one says
nothing about another. Table T12 gives the scope of each. Paths are relative to `docs/lab/` unless they start with
`docs/`. This repository uses SHA-1 object ids.

**Table T12.** Which identity each hash covers.

| Hash | Form | What it covers | What it does not cover | Where recorded |
|---|---|---|---|---|
| Git blob id | SHA-1 of a `blob <size>` header plus the committed bytes | One file's content as committed, after Git's line-ending normalisation. It is the same for an LF or a CRLF checkout. | The sha256 of the file. The bytes of a working copy (a CRLF checkout has other bytes; see the fixture note above). Example: the bin-root manifest has blob `874881e3`, but its committed bytes have sha256 `f3557d99...` | `git ls-tree cddd8b152` on the manifest path. One note still puts the word "blob" next to `f3557d99...` (`paper/v2/reproduction-rules.md:75`): that value is the sha256 of the committed bytes, not the Git blob id. The same label in `research-review-audit/rev13-reproduction-plan.md:90` was corrected at `e1a3f60dc` (it now reads "file sha256 f3557d99... of the LF bytes, Git blob 874881e3"). |
| Source-register PDF sha256 (`cache_sha256`) | sha256 of the bytes of one cached file | One cached copy of a source, one edition, in `docs/lab/pdf` (or a working folder). `cache_status` "hash-verified" means that file was hashed and matched the recorded value. | The work as such, other editions, and other names: byte-identical copies under different names share one hash (`research-review-audit/rev01-archive-reconciliation.md:23`). | `paper/sources.json:88-94` (first work; same fields per work); `paper/sources.csv:1` (column `cache_sha256`); per link in `paper/evidence/literature/C01.json:31`, recomputed at `:37`. |
| Archive index sha256 | sha256 recorded per row of `index.csv` in the private MG-doc archive | The bytes of one archived PDF as recorded when indexed. REV-01 hashed the actual bytes: all 868 files match their rows, with 807 distinct contents (`research-review-audit/rev01-archive-reconciliation.md:22-23`, MG-doc pin `:16`). | The sha256 of `index.csv` itself. A join of the register to the index compares two recorded hashes, not bytes (`:18`). | `research-review-audit/rev01-archive-reconciliation.md:16-24`; per link in `research-review-audit/rev01-link-ledger.csv:1` (column `recorded_sha256`, with `match`). |
| Bin-root manifest `cddd8b152` | A Git commit id (SHA-1), not a sha256 | The commit that added `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`. Line 1 names the bin-root release folder; lines 2-47 give sha256, size and name for all 46 files in it (executables and DLLs). The build is not byte-reproducible, so these bytes are the only exact identity of what ran (`paper/v2/reproduction-rules.md:74-77`). | Source code, the run outputs, and the environment (`freeze-env.json` and `qt-listing.txt` have their own sha256, `paper/v2/reproduction-rules.md:78-79`). The file's own sha256 is of the committed LF bytes; a CRLF working copy hashes differently. | `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt:1-47`; `paper/experiments.md:453`; this section, "RC1 evidence build". |

Before two of these are joined, the bytes behind them are hashed again (as REV-01 did for the archive). A match
between two recorded values is not a payload check.

### 11.1 The Linux step of the RC1 reproduction: outcome

Moved word for word from the manuscript on 2026-12-23. Unprefixed section, slot, table, item and limitation numbers in it are the manuscript's.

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

---

## 12. Verification notes

This section holds the drafting metadata removed from the text: the argument-node tags that mapped each passage to
the claims C01-C20, and the verification and citation notes. Some section numbers here are those of the first
revision: the first column of Section 12.1 and the start of the Section 12.2 bullets. The first revision's text now
sits in Sections 1-3, 5, 6, 8 and 9 of this report (Section 3 rewritten per component). The first revision's draft
status note (old Appendix J.1) was cut in the split. Its text stays in git.

### 12.1 Argument-node tags by passage

| Passage (first-revision heading) | Now in | Argument nodes |
|---|---|---|
| 2.1 What the language model writes | Section 1.8 (old manuscript Section 2); Section 1.1 | C01; C03 |
| 2.2 Roles and multiple agents | Section 1.8 (old manuscript Section 2); Section 1.2 | C04, C06 |
| 2.4 Objective evaluation | Section 1.8 (old manuscript Section 2); Section 1.4 | C13 (open) |
| 3.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5) | Section 2.9 (old manuscript Section 3.2); Section 2.2 | C01; C01, C02, C15, C17 |
| 3.3 Procedural engines (implemented, tested-X1, tested-X3) | Section 2.9 (old manuscript Section 3.3); Section 2.3 | C03 |
| 3.4 Provider layer (implemented, tested-repo, observed) | Section 2.9 (old manuscript Section 3.4); Section 2.4 | C10, C11, C12 |
| 3.6 Song workspace (implemented, tested-repo, tested-X4) | Section 2.9 (old manuscript Section 3.6); Section 2.6 | C07, C09 |
| 3.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7) | Section 2.9 (old manuscript Section 3.7); Section 2.7 | C14; C13 (open) |
| 3.8 Reproduction and export (implemented, tested-repo, observed, tested-X1) | Section 2.9 (old manuscript Section 3.8); Section 2.8 | C08 |
| 5.1 X1: Determinism (RQ20, RQ01, RQ03) | Section 6.12 (old manuscript Section 5.1); Section 6.1 | C20 |
| 5.2 X2: Brief-constraint adherence, prose vs structured (RQ01, RQ17; offline path) | Section 6.12 (old manuscript Section 5.2); Section 6.2 | C01, C17 |
| 5.3 X3: Parameter control (RQ16, RQ03) | Section 6.12 (old manuscript Section 5.3); Section 6.3 | C03, C16 |
| 5.4 X4: Transactional edit safety (RQ07) | Section 6.12 (old manuscript Section 5.4); Section 6.4 | C07 |
| 5.5 X5: Roundtrip compile → decompile → compile (RQ08) | Section 6.12 (old manuscript Section 5.5); Section 6.5 | C08 |
| 5.6 X6: Metric behaviour under predeclared perturbations (RQ13) | Section 6.12 (old manuscript Section 5.6); Section 6.6 | C13 (open), C15 |
| 5.7 X7: Pareto vs a single score (RQ14) | Section 6.12 (old manuscript Section 5.7); Section 6.7 | C14 |
| 5.8 Earlier negative results | Section 6.12 (old manuscript Section 5.10); Section 6.9 | C06; C13 (open) |
| 5.9 Exploratory provider observations: a catalogue of failure modes | Section 6.12 (old manuscript Section 5.11); Section 6.11 | C05 |
| 6. Blocked | Section 9.10 (old manuscript Section 10.1); Section 8 | C04; C11; C18; C19 |
| 7.1 Construct validity | Section 9.10 (old manuscript Section 8.1); Section 9.1 | C15, C13 (open) |
| 8. Limitations | Section 9.8 (old manuscript Section 8.2); Section 9.2 | C04, C07, C09, C10, C11 |
| 9. Claims | Section 9.10 (old manuscript Section 9); Section 9.3 | C01; C04; C05; C13 (open), C14; C20; C10; C07; C19 |
| 10. Conclusion | Section 9.10 (old manuscript Section 7.1); Section 9.5 | C20 |
| Appendix C.1 Plan language | Section 3.1 | C01; C02, C15, C17 |
| Appendix C.2 Engines | Section 3.2 | C03 |
| Appendix C.3 Provider layer | Section 3.3 | C10; C12; C11 |
| Appendix C.4 Workspace | Section 3.4 | C07; C09 |

### 12.2 Verification and citation notes

- References (moved from the reference-list preamble in pass 3): literature entries come from `bibliography.bib`
  (generated from the verified evidence register). A literature citation in the text is used for a reason only where
  that work is a counted link, except where marked "but see" (contrary evidence) and except the sixteen compared
  systems of Section 1.8 (old manuscript Section 2) and Table 1 of the old manuscript (Section 1.8), which are cited as objects of comparison. Further exceptions: Allmendinger et
  al. (2022) is listed in `counterarguments.md` as contrary evidence to C14-R2, not a counted link, and is cited in
  Section 6.7 for the point it supports; Hudak (2012) is cited in Section 1.6 as related work only (reviewed in
  `evidence/literature/review-round11-C03.json` as accurate but bearing on no C03 reason, not counted). Six works are cited only for the limit or qualification they set and are contrary evidence, not counted links (all
  listed in `counterarguments.md`): Atıl et al. (2025) and Ouyang et al. (2025), C20-R1 contrary entries in
  `evidence/literature/C20.json` (Atıl also C03-R4 and C11-R4; reviewed in `evidence/literature/review-round4-C20.json`, `evidence/literature/review-round5-C03.json`
  and `evidence/literature/review-round7-C11.json`), cited in Section 6.12 (old manuscript Section 5.1) and Section 6.1; Du et al. (2024), a C06-R3 contrary entry in
  `evidence/literature/C06.json`, removed as a C04-R3 link by red team RP-141 (`evidence/literature/C04.json`, `evidence/literature/review-round4-C04.json`), cited in
  Section 1.2 as the reported gain that Huang et al. (2024) qualifies; Ibrahim et al. (2026), a C10-R4
  contrary entry in `evidence/literature/C10.json` (`evidence/literature/review-round12-C10.json`), cited in Sections 3.3 and 2.4; Smyth et al. (2026)
  and Yang et al. (2026b), C12-R4 contrary entries in `evidence/literature/C12.json` (`evidence/literature/review-round12-C12.json`), cited in Section
  3.3. Anders (2007), Keller and
  Morrison (2007) and Pachet and Roy (2001) are counted C03-R1 links (supports, indirect; `evidence/literature/C03.json`,
  `evidence/literature/review-round11-C03.json`); Herremans and Sörensen (2013) is the one direct C03-R1 link (supports the narrowed reason; accepted
  manuscript read). The compared systems' identifiers come from `novelty-matrix.md` and Allmendinger's
  from `counterarguments.md`; these are not in `bibliography.bib`. Provenance notes (which version was read, where venue
  details came from) are kept in `evidence/literature/*.json`, not in the reference entries. The 2021 ISMIR paper by S. Dai, Jin, Gomes and Dannenberg was removed from the list in
  pass 3 because no passage cites it.

- 2.2 Roles and multiple agents (first revision): bib: Khatua2026cooperbench (counted link C04-R4). Tran and Kiela (2026, arXiv:2604.02460) and Xu et al. (2026, OneFlow, arXiv:2601.12307) are evidence/literature/C04.json C04-R1 contrary entries, not counted links, so uncited (RP-002 T060d).
- 5.8 Earlier negative results (first revision): verified at pin f30c9b8d (RP-002 T060f): coordinator.cpp:629-646 calls proposeRevisions once per session; in the product DurableCritiqueLoop::run is called only from full_song_workflow.cpp:431, and runFullSongWorkflow only from tests (full_song_check, test_composer_journey, tests/tools/real_validation.cpp:1446); revision_specialist.cpp and localization.cpp identical to origin/main

### 12.3 Pass-2 placement of X8

X8 (Section 6.12 (old manuscript Section 5.8), Section 6.8) bears on C01 (plans declare stated attributes; no comparison with direct notes), C08 (compile-decompile-compile on recorded plans), C17 (stated attributes copied into metadata, unchecked by the compiler) and C20 (recorded plans re-execute bitwise on two builds: 181 compared directly, 2 through a validated re-encoder). The node files C01, C08, C17 and C20 record X8 as experiment entries without changing any verdict (C08: 181 of 183 plans roundtrip identical; 8 same-pitch overlaps dropped, none added).

### 12.4 The main paper's front matter, abstract and Section 1 as written before 24 December 2026

Copied word for word from the main paper on 2026-12-24, before the main paper's front matter, abstract and introduction were rewritten. Unprefixed section, slot, table, item and limitation numbers in it are those of the main paper at commit c2afc8fc9a.

**Internal RC1 exploratory research. Not for submission.**

#### Main paper: MidiGenesis RC1: an internal exploratory report on a plan-to-MIDI system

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

#### Main paper: Abstract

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

#### Main paper 1: Introduction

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

#### Main paper: Contributions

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

## 13. Works cited

Copied word for word from the manuscript's list on 2026-12-23. On 2026-12-24 the manuscript's own list was cut to the works it still cites; this full list stays here.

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

## Merged from docs/lab/mg621-sentence/README.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/mg621-sentence/README.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### MG-621 follow-up: phrase_sentence under chord_snap (research proposal)

Research lab, 2026-12-03. Offline, symbolic metrics only. **Nobody listened to any of these outputs.** No product files
changed, no provider calls, no LM Studio. This is a proposal for the engineering session; it stays backlog until
engineering takes it.

#### Problem

MG-621 acceptance: with `PARAM chord_snap = 1` each chord-blind lead engine, at its defaults, must put at least 0.85 of
its strong-beat notes on chord tones and keep `melody.motif_recurrence` at 0.7 or more. Snap off must stay
byte-identical. After the D8 statement snap (specs/621-.../research.md), `phrase_sentence` reaches 0.884 chord tones but
only 0.481 recurrence. Engineering's diagnosis: every 8-bar sentence draws new material, so only the basic idea and its
repetition recur by design.

#### Method

- Binary: a copy of `.claude/worktrees/slot-6/build/windows-msvc/Release/midigenesis.exe` (the D8 build that produced
  `.autonomy/evidence/MG-621/measure_snap.txt` (local evidence file, not found on 2026-12-12); its `catalog phrase_sentence` lists `chord_snap`).
  sha256 `3a4e603479016775b91b5f22b5536419ac40560873719133524b352f85c7d9c2`. The copy ran from a scratch folder.
- Songs, plan surgery, seeds and metrics are the same as `measure_snap.py`. There are four lab songs
  (`docs/lab/songs/*_E.mgl`: folk 3/4, lofi, pop, synthwave) and seeds 1-3. Strong-beat chord tones use the `fit.py`
  rule, and `melody.*` comes from `midigenesis analyze`.
- Reproduction (before any variant). All four engineering rows were reproduced exactly:

  | row | ours (CT / rec.) | measure_snap.txt |
  |---|---|---|
  | defaults, snap 0 | 0.499 / 0.702 | 0.499 / 0.702 |
  | defaults, snap 1 | 0.884 / 0.481 | 0.884 / 0.481 |
  | unit_bars 4, snap 0 | 0.542 / 0.786 | 0.542 / 0.786 |
  | unit_bars 4, snap 1 | 0.985 / 0.651 | 0.985 / 0.651 |

- Variants are emulated without changing the engine. `sentence_lab.py` takes the real `phrase_sentence` output. It
  segments every lead section into sentences the way the engine builds them: one `realize()` per 4u bars from the
  section's first bar, with units BI [0,u), REP [u,2u), F1/F2 the two halves of [2u,3u), the approach line [3u,4u-1)
  and the cadence bar. It then rewrites only the lead notes and keeps the engine's own rhythm cells, register and chord
  map. It writes a new `.mgproj` with the content hash recomputed and rescores it with the same CLI `analyze` and
  strong-beat rule. A Python mirror of the 4-gram metric matches the CLI on all 384 scored projects.
- Extra columns:
  - **design rec.**: the share of lead notes inside a statement (3 or more notes) whose semitone interval sequence
    occurs contiguously in an earlier statement.
  - **longest repeat**: the longest span repeated exactly (pitch interval, inter-onset interval and duration), measured
    in bars.
  - **bar copies**: the share of bars that copy an earlier bar exactly.
  - **max consecutive copies**: the longest run of bars that each copy the bar before. This is the guard against
    looping.

#### Variants

- **B**: the continuation is fragments of the sentence's own basic idea (its first half, as `fragmentOf` does now).
  Each fragment is re-placed by one whole-statement shift chosen for strong-beat chord tones. **Bplus** adds a third
  fragment in place of the free approach line.
- **A**: every later sentence restates the presentation (BI + REP) of the first sentence of its group. Each statement
  takes one whole-statement shift, and the continuation stays new. The group is the section type (`A`, cross-section)
  or the section itself (`A-sec`, within one engine call).
- **C**: A + Bplus. The fragments are cut from the shared basic idea, so the continuation recurs too. `C` is
  cross-section and `C-sec` is within one section.
- **D**: C built from the snap-off (raw) material, whose basic idea is first fitted to its own chords and then repeated
  by whole shifts. **Dafter**: C from raw material with exact shifts, then a plain strong-beat snap afterwards.
  **Cafter-sec**: the same within one section.
- **J / J-sec / J2**: the engine's D8 joint fit widened to every statement of the shared material across the song
  (`J`) or the section (`J-sec`): one exact shift per statement plus per-note changes shared by all statements. `J2`
  is J without the third fragment.
- **Shift modes (question E)**:
  - *exact*: a semitone transposition in -12..12 that keeps every note in the scale. Semitone 4-grams are preserved
    exactly.
  - *diatonic*: a scale-step shift in -3..3 (chromatic-within-scale).
  - *hybrid*: exact when it reaches the best diatonic chord-tone count, otherwise diatonic.
  - Every mode keeps all notes in the register. Fragments never repeat the previous fragment's pitches verbatim (no bar
    loop). The cadence goal keeps its pitch class, is re-voiced nearest to the previous note, and the note before it
    becomes the scale step next to the goal (the engine's `cadenceNote` rule).

#### Results (4 songs x seeds 1-3, 12 runs per row)

| row | strong CT mean | strong CT min song | motif rec. | stepwise | int. entropy | design rec. | longest repeat (bars, max) | bar copies | max consecutive copies |
|---|---|---|---|---|---|---|---|---|---|
| engine unit_bars 2 snap 0 | 0.499 | 0.448 | 0.702 | 0.649 | 0.644 | 0.456 | 2.3 | 0.530 | 0 |
| engine unit_bars 2 snap 1 | 0.884 | 0.734 | 0.481 | 0.588 | 0.742 | 0.352 | 2.2 | 0.411 | 0 |
| engine unit_bars 4 snap 0 | 0.542 | 0.493 | 0.786 | 0.651 | 0.665 | 0.408 | 4.3 | 0.504 | 1 |
| engine unit_bars 4 snap 1 | 0.985 | 0.969 | 0.651 | 0.621 | 0.722 | 0.303 | 4.3 | 0.402 | 1 |
| B (exact) | 0.864 | 0.731 | 0.628 | 0.582 | 0.749 | 0.553 | 2.2 | 0.508 | 1 |
| B (diatonic) | 0.916 | 0.795 | 0.590 | 0.587 | 0.744 | 0.430 | 2.2 | 0.480 | 0 |
| B (hybrid) | 0.916 | 0.795 | 0.602 | 0.586 | 0.745 | 0.486 | 2.2 | 0.481 | 1 |
| Bplus (exact) | 0.844 | 0.691 | 0.622 | 0.566 | 0.752 | 0.600 | 2.2 | 0.488 | 2 |
| Bplus (hybrid) | 0.911 | 0.787 | 0.573 | 0.568 | 0.749 | 0.531 | 2.2 | 0.469 | 1 |
| A (exact) | 0.893 | 0.772 | 0.661 | 0.616 | 0.705 | 0.548 | 10.1 | 0.570 | 0 |
| A (diatonic) | 0.917 | 0.820 | 0.656 | 0.613 | 0.705 | 0.530 | 10.1 | 0.559 | 0 |
| A (hybrid) | 0.917 | 0.820 | 0.656 | 0.611 | 0.706 | 0.533 | 10.1 | 0.559 | 0 |
| A-sec (exact) | 0.890 | 0.760 | 0.579 | 0.598 | 0.722 | 0.467 | 6.5 | 0.503 | 0 |
| A-sec (diatonic) | 0.912 | 0.818 | 0.573 | 0.597 | 0.723 | 0.439 | 6.5 | 0.485 | 0 |
| A-sec (hybrid) | 0.912 | 0.818 | 0.572 | 0.596 | 0.723 | 0.444 | 6.5 | 0.485 | 0 |
| C (exact) | 0.849 | 0.733 | 0.975 | 0.576 | 0.697 | 0.859 | 36.2 | 0.832 | 2 |
| C (diatonic) | 0.936 | 0.853 | 0.971 | 0.579 | 0.694 | 0.803 | 36.2 | 0.812 | 0 |
| **C (hybrid)** | **0.936** | **0.853** | **0.970** | 0.585 | 0.687 | 0.823 | 36.2 | 0.818 | 0 |
| C-sec (exact) | 0.858 | 0.743 | 0.874 | 0.570 | 0.724 | 0.762 | 8.1 | 0.682 | 2 |
| C-sec (diatonic) | 0.938 | 0.865 | 0.869 | 0.576 | 0.724 | 0.660 | 8.3 | 0.660 | 0 |
| **C-sec (hybrid)** | **0.938** | **0.865** | **0.869** | 0.575 | 0.722 | 0.704 | 9.0 | 0.663 | 1 |
| D (exact) | 0.741 | 0.705 | 0.979 | 0.576 | 0.666 | 0.861 | 36.1 | 0.826 | 2 |
| D (diatonic) | 0.912 | 0.837 | 0.976 | 0.580 | 0.679 | 0.772 | 36.1 | 0.790 | 0 |
| Dafter (exact) | 1.000 | 1.000 | 0.971 | 0.555 | 0.686 | 0.767 | 36.1 | 0.773 | 0 |
| Cafter-sec (exact) | 1.000 | 1.000 | 0.827 | 0.544 | 0.717 | 0.572 | 9.0 | 0.560 | 1 |
| J (exact) | 0.819 | 0.789 | 0.982 | 0.565 | 0.645 | 0.858 | 36.1 | 0.838 | 2 |
| J-sec (exact) | 0.846 | 0.812 | 0.887 | 0.553 | 0.718 | 0.757 | 9.0 | 0.693 | 2 |
| J2 (exact) | 0.799 | 0.696 | 0.914 | 0.598 | 0.671 | 0.768 | 34.0 | 0.797 | 1 |
| B (hybrid), unit_bars 4 | 0.977 | 0.963 | 0.784 | 0.620 | 0.708 | 0.463 | 4.3 | 0.490 | 1 |
| Bplus (hybrid), unit_bars 4 | 0.975 | 0.960 | 0.771 | 0.591 | 0.707 | 0.525 | 4.3 | 0.519 | 0 |
| C (hybrid), unit_bars 4 | 0.976 | 0.964 | 0.978 | 0.616 | 0.673 | 0.753 | 36.1 | 0.762 | 0 |
| C-sec (hybrid), unit_bars 4 | 0.976 | 0.964 | 0.770 | 0.591 | 0.707 | 0.525 | 4.3 | 0.519 | 0 |

These are per-run minima of the recommended rows. C-sec (hybrid): strong CT 0.836 (synthwave, seed 1), motif
recurrence 0.805. C (hybrid): strong CT 0.767, motif recurrence 0.924. Per song, C-sec (hybrid) gives CT / recurrence
of: folk 1.000 / 0.886, lofi 0.992 / 0.839, pop 0.895 / 0.838 and synthwave 0.865 / 0.912.

##### Findings

1. **The gap is across sentences, not inside one.** Better fragmentation alone (B, Bplus) lifts recurrence only to
   0.57-0.63. Reusing the presentation alone (A, A-sec) gives 0.57-0.66. Only the combination clears 0.7: C-sec gives
   0.869 and C gives 0.970. In C, the continuation fragments come from the reused basic idea, so they recur too.
2. **Exact and diatonic shifts (question E).** Exact transposition that stays in the scale has few legal values (0 and
   ±12, sometimes ±5 or ±7), so chord tones drop: C-sec exact gives 0.858 with a min song of 0.743, below the 0.85 the
   per-song guard needs. Diatonic shifts reach 0.938 / 0.865 and cost almost no recurrence (0.869 vs 0.874). The
   reason is that the same material over the same harmony takes the same shift, so its 4-grams still recur. Hybrid
   mode (exact on ties) matches diatonic on chord tones and recovers design recurrence (0.704 vs 0.660). Use hybrid.
3. **Chord-aware material vs snapping afterwards (question D).** Fitting the basic idea once to its first chords and
   then using exact shifts (D exact, 0.741) is worse than the existing D8 fit plus hybrid shifts. Snapping after reuse
   (Dafter, Cafter-sec) reaches 1.0 chord tones with recurrence 0.971 / 0.827, but it breaks the designed restatements
   (design rec. 0.57-0.77). Snapping afterwards is viable only because material is repeated over repeated chords. The
   joint per-note fit across every statement (J, J-sec) misses 0.85, because one note cannot suit every chord.
4. **No degenerate looping.** C-sec (hybrid) has its longest exact repeat at 9 bars, and at most one bar ever copies
   the bar before (one run: synthwave seed 1). C (hybrid) has no consecutive copy, and its 36-bar repeat is verse 2
   restating verse 1 plus the pre-chorus and chorus. That is the same profile as the AI-written theme songs (see the
   guard section), whose repeats run 16-36 bars with bar copies of 0.75-0.875.
5. **Melodic side effects.** Stepwise motion falls from 0.649 (snap off) to 0.575 and interval entropy rises from 0.644
   to 0.722, because strong-beat chord tones turn some steps into thirds and fourths. D8 already shows this (0.588 /
   0.742). C-sec does not make it worse.

#### Recommendation: "sentence theme reuse" under chord_snap = 1 (variant C-sec, hybrid shifts)

Implement C-sec now. It is engine-local, so there are no compiler or `StrategyInput` changes. Keep C (cross-section)
as a follow-up that needs a song-level theme stream.

##### Algorithm sketch for `phrase_architecture.cpp` (all of it only when `r.snap`)

1. **Shared material per engine call.** The strategy lambda already loops `realize()` over the sentences of one
   section. Under snap:
   - Pass a `SharedTheme*` (a `Material m0`, its D8 `shift[0]` / `delta[0]`, and the realised basic-idea notes
     relative to the sentence start) into `realize()`.
   - The first sentence draws `m0`, `m1` and `m2` as now, runs the existing D8 per-material fit, and stores
     `m0 + shift + delta` (the realised BI pitches, relative onsets and durations) in the shared theme.
   - Later sentences still call `makeMaterial` three times, so the random draws stay aligned, but they use the shared
     BI cell instead of their own `m0`.
2. **Statement placement (per statement, not per material).**
   - Place each presentation statement (BI at `s`, REP at `s+u`) with the shared cell.
   - Score shifts:
     - exact transpositions t in -12..12 where every note stays in the scale and in [low, high];
     - diatonic shifts k in -3..3 (`degreeToPitch` on degree + k, keeping each note's chromatic offset), also in
       the register.
   - Pick the one with the most strong-beat chord tones (`isStrongBeat`, `chordAt`). Ties go to exact, then the
     smallest |shift|, then downwards.
   - Mark the notes as statement notes (frozen), as now.
3. **Continuation by fragmentation.**
   - F1 at `s+2u` and F2 at `s+2u+u/2` are the shared cell's first half (`fragmentOf` on the shared cell), each placed
     by rule 2.
   - F3: in the cadential unit, the body `[3u, 4u-1)` gets one more fragment statement by rule 2 instead of
     `approach()`. If the body is longer than the fragment (u >= 3), fill the rest with `approach()` as now.
   - A fragment whose chosen pitches equal the previous fragment's takes the next-best shift (no literal bar loop).
4. **Cadence unchanged.** `cadenceNote()` already voices the goal nearest the last note and turns the previous note
   into the neighbouring scale step.
5. Then `snapStrongBeatsToChordTones(out, ..., &frozen)` runs on the free notes, as now: the cadence notes and any
   approach remainder.
6. **Follow-up C (cross-section).**
   - Add an optional `StrategyInput` field such as `themeKey` (the section type) and a song-level stream. The MGL
     compiler could pass `root.substream("mgl/" + track + "/theme/" + sectionType)`.
   - The engine draws `m0` from that stream instead of the section stream, but only under snap and only when the field
     is set.
   - The fit stays per call, because chords may differ between sections.
   - Measured upside: recurrence 0.970, CT 0.936, with a verse-2 = verse-1 profile.
   - Gate it behind its own opt-in parameter (e.g. `theme_reuse`), because it changes form across sections.

##### Snap off stays byte-identical

- Every change is inside `if (r.snap)` branches. Under snap 0, `realize()` runs the same `makeMaterial` calls in the
  same order with the same random draws, and it places the same notes.
- The random draws under snap 1 also stay aligned (each sentence still draws m0, m1, m2), which keeps the other tracks
  untouched.
- Catalogue fixtures use defaults (snap 0), so they stay byte-identical.
- Snap-1 fixtures or tests added by MG-621 for `phrase_*` will change and should be re-baselined. The redesign changes
  the musical design under snap, which is opt-in.
- Scope: `phrase_sentence`, and also `phrase_compound_period`, which uses the same sentence builder. The other
  `phrase_*` structures can share the code path but were not measured here.

##### Proposed acceptance (defaults, 4 lab songs x seeds 1-3, `measure_snap.py` method)

| criterion | proposed | measured (C-sec hybrid) | margin |
|---|---|---|---|
| strong-beat chord tones, mean of 12 runs | >= 0.85 (unchanged) | 0.938 | +0.088 |
| strong-beat chord tones, per song (mean of seeds) | >= 0.82 | 0.865 (synthwave) | +0.045 |
| melody.motif_recurrence, mean | >= 0.75 (stricter than 0.7) | 0.869 | +0.119 |
| melody.motif_recurrence, every run | >= 0.70 | 0.805 | +0.105 |
| relative: snap-on mean recurrence >= snap-off mean - 0.02 | >= 0.682 | 0.869 vs 0.702 | +0.187 |
| design: in every sentence, REP and F1..F3 restate the BI cell (prefix for fragments) with identical scale-step pattern; exact semitone pattern whenever the chosen shift is exact | unit test | by construction | - |
| anti-loop: no bar copied by its next two bars (max consecutive copies <= 1) | <= 1 | 1 | 0 (tight; see note) |
| unit_bars 4 still meets 0.85 / 0.7 | yes | 0.976 / 0.770 | +0.126 / +0.070 |
| snap off byte-identical (catalogue fixtures, `measure_snap` snap-0 rows 0.499 / 0.702) | identical | - | - |

Notes:
- The anti-loop limit equals the measured worst case. If engineering wants headroom, the fragment rule can also refuse
  a fragment that copies the bar before it (any statement), which makes 0 reachable.
- unit_bars 1 and 3 were not emulated, so engineering should measure them.
- These are emulation numbers. The in-engine version re-runs the D8 fit on the first sentence only, as emulated here,
  so the numbers should be close but are not guaranteed. Expect ±0.02.

#### Second question: is motif_recurrence >= 0.7 the right guard for a sentence engine?

Reference material available offline: the repo holds no human-composed melodies (every in-repo MIDI file is MidiGenesis
output). The closest references are the THEME melodies of the lab H plans, written by Claude in earlier lab rounds.
They are written to a plan rather than generated by an engine, but they are **not** human references.
`reference_recurrence.py` scores them at seeds 1-3:

| material | motif rec. (whole song) | within-section rec. | longest repeat (bars) | bar copies | max consecutive copies |
|---|---|---|---|---|---|
| lab H themes, 7 songs with a Lead track | 1.000 | 0.82-1.00 | 15.6-35.8 | 0.75-0.875 | 0 |
| cinematic H (no Lead track; the analyzer takes its own melody source) | 0.917 | n/a | n/a | n/a | n/a |
| phrase_sentence snap 0 | 0.702 | 0.645 | 2.3 | 0.530 | 0 |
| phrase_sentence snap 1 (D8) | 0.481 | 0.448 | 2.2 | 0.411 | 0 |
| C-sec hybrid | 0.869 | 0.907 | 9.0 | 0.663 | 1 |
| C hybrid | 0.970 | 0.912 | 36.2 | 0.818 | 0 |

Reasoning from the form:
- In Caplin's sentence the presentation phrase states a basic idea and repeats it, and the continuation fragments it
  and moves to the cadence. So inside one 8-bar sentence roughly the presentation plus the fragments recur by design,
  and the free cadential notes do not.
- In songs, recurrence comes mostly from sections restating material: verse 2 restates verse 1 and choruses repeat.
  That is why the written themes sit at 1.0 for the whole song and 0.82-1.0 within a section.
- So 0.7 is not too strict for a sentence engine. A sentence engine that reuses its basic idea within a section reaches
  0.87, and one that reuses it across sections reaches 0.97.

The metric is still a weak guard on its own:
- It cannot tell design from chance. Snap-off reaches 0.702, but only 0.456 of its notes are in designed restatements.
  The rest are chance repeats of small scale steps, which is engineering's D8 diagnosis and the reason snapping
  "loses" recurrence it never designed.
- It has no ceiling, so looping one bar scores 1.0.

Guard recommendation:
- Keep the absolute floor of 0.7. It is reachable and in line with the other snap engines (0.71-0.96 at defaults).
- Add the relative guard (snap-on >= snap-off - 0.02).
- Add the design-recurrence unit test (repetition and fragments restate the basic idea's scale-step pattern).
- Add the anti-loop cap (max consecutive bar copies <= 1).
- Do not cap the longest repeated span or the share of copied bars. Written songs repeat whole sections (up to 36 bars,
  with 0.75-0.875 of bars copied), so such a cap would punish normal song form.

#### Sources (identities checked 2026-12-03)

- W. E. Caplin, *Classical Form: A Theory of Formal Functions for the Instrumental Music of Haydn, Mozart, and
  Beethoven*, Oxford University Press, 1998, DOI 10.1093/oso/9780195104806.001.0001. Chapter "Sentence", pp. 35-48,
  DOI 10.1093/oso/9780195104806.003.0004 (Crossref).
  - The chapter abstract (read) says the sentence is an eight-measure theme of two four-measure phrases with three
    functions: presentation, continuation and cadential.
  - The book was not read in full here. Fragmentation and sequence as continuation traits are the book's general
    account (source register S017), cited without page numbers.
- A. Schoenberg, *Fundamentals of Musical Composition*, ed. G. Strang and L. Stein, Faber & Faber, 1967. The book was
  not read. Its identity was checked through OpenAlex W2167379809, which is the review "Fundamentals of Musical
  Composition", *Notes* 25 (1968), DOI 10.2307/893988.
- Á. Heneghan, "Schoenberg's Sentence", *Music Theory Spectrum* (2018), DOI 10.1093/mts/mty014. Title and identity
  only, via Crossref and OpenAlex; not read. Cited for the sentence's origin in Schoenberg's teaching.
- E. H. Margulis, *On Repeat: How Music Plays the Mind*, Oxford University Press, 2013 (Oxford Academic 2014), DOI
  10.1093/acprof:oso/9780199990825.001.0001. From the abstract only: repetition is pervasive in music worldwide and lies
  at the core of musical experience.
- S. Dai, H. Zhang, R. B. Dannenberg, "Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm
  and Harmony in Popular Music", Proc. CSMC-MuMe 2020, arXiv:2010.07518. From the abstract: repetition is a basic
  indicator of structure, and detected two-level phrase/section repetition interacts with melody, rhythm and chords.
  - Correction to the brief: the structure-analysis paper is Dai, Zhang and Dannenberg (CSMC-MuMe 2020). Dai, Jin,
    Gomes and Dannenberg is the ISMIR **2021** paper below.
  - The abstract does not name the dataset, so this note does not claim it was POP909.
- S. Dai, Z. Jin, C. Gomes, R. B. Dannenberg, "Controllable deep melody generation via hierarchical music structure
  representation", Proc. ISMIR 2021, arXiv:2109.00663. From the abstract: full-length melody generation guided by
  section- and phrase-level repetition structure, a precedent for planning repetition above the phrase (variant C).

#### Files

- `sentence_lab.py`: stage 1 reproduction plus stage 2 variants. Usage:
  `python -I sentence_lab.py EXE OUTDIR RESULTS_JSON`. Each run compiles and scores 48 engine projects and rescores 336 variant
  projects (about 30 s, 4 helper processes).
- `reference_recurrence.py`: the guard question. Usage: `python -I reference_recurrence.py EXE OUTDIR
  [SENTENCE_LAB_OUTDIR]`.
- `results.json`: per-run records and the summary table above.
- `reference_recurrence.json`: per-run records for the guard table.
- Large outputs (`.mgproj`, `.mid`) were written to a scratch folder and are not kept.

## Merged from docs/lab/paper/baseline.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/baseline.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### RP-001 Baseline inventory (computational-systems paper)

Research lead, 2026-12-02 (US Eastern; repository commits are dated 2026-12-03 UTC). Read-only on the product: no
source, test, spec, ledger or engineering file was changed, no provider was contacted, and nothing was spent. Every
statement below is labelled **observed** (I ran it or read its output evidence), **implemented** (code exists, read),
**tested** (a named CTest or test file exists; I did not re-run the suite), **planned** (roadmap or proposal only) or
**blocked**. "Reported" means the repository says so; "reproduced" means I got the same number by command.

#### 1. Pinned source

| Item | Value |
|---|---|
| Pinned SHA (this worktree, branch `research/paper`) | `f30c9b8df05c47f5569f60d12fd0d29c05294b0a` (record(mg-610)) |
| Program baseline in `docs/research.md` | `c1506e00` (14 commits behind the pin) |
| Baseline in `docs/lab/paper/ledger.json` | `5367ddd1` (inconsistent with docs/research.md; the pin above supersedes both for RP-001) |
| Last full gate at a known SHA | MG-610 run `20261203T033829Z` on `8e738030` (clean tree): Release suite 1059/1059 passed, core-only 468/468 |
| Binary used for the commands below | `build/windows-msvc/Release/midigenesis.exe` 0.1.0, sha256 `560c493b8a3c140cfa90a1db8167ee2d46755dcb4a27896e60f23c64281ad010`, built 2026-12-02 23:22 -0500 |

**Caveat on the binary (important for every "reproduced" value).** The main checkout's HEAD is `f30c9b8d` (+ a
`.gitignore` commit `d3ad89ad`), but its working tree carries uncommitted engineering edits
(`src/composer/brief.cpp`, `include/midigenesis/composer/brief.h`, a test and a script; EP-25-style brief parsing).
Running `scripts/docs_check.py` against this binary gives 7 defects that the gate at `8e738030` did not have: three
sample-hash mismatches (ambient_piano, folk_waltz, cool_jazz), the MCP tool count (below) and two `midigenesis_ws`
"not supplied" items (my invocation omitted `--ws`). So this binary is **not proven to be a build of the pinned SHA**.
The paper's frozen manifest needs its own clean Release build of the pinned SHA in an isolated build directory (RP
follow-up), with its executable hashes recorded.

##### Commits since c1506e00 (`git log c1506e00..HEAD --oneline`)

| Commit | Subject (abridged) | Relevance to the paper |
|---|---|---|
| f30c9b8d | record(mg-610): gate pass, final reconciliation, release HOLD | Pin; ledger shows 609 pass / 2 blocked; release still held |
| 8e738030 | docs(mg-610): Round 4 handoff, MG-607/609 results, backlog EP-1..EP-26 | Summarizes MG-607 real runs and open engineering proposals; context only |
| 1026d9ed | Merge build/test-consolidation | Test topology changed (see 48614f65); test names stay |
| bf22ee74 | docs(lab): pilot P1a Qwen results | Exploratory evidence for RQ01/RQ17 (refusal rate, tempo override) |
| 47b09270 | evidence(mg-609): native screenshot re-capture | GUI only; not relevant (owner visual review pending) |
| 421ca57a | Merge main from GitHub | None |
| 1a8dd62d | Merge worktree agent | None by itself |
| ba67d563 | docs(research): initialize computational-only paper program | Creates docs/research.md and docs/lab/paper/* (this program) |
| 5367ddd1 | Merge worktree agent | None by itself |
| 29db3740 | fix(gui): stale dock tab strips | GUI only; not relevant |
| ffabd281 | Merge origin/main into build/test-consolidation | None |
| 48614f65 | build(tests): consolidate 732 test programs into three runners | Reproducibility: test executables differ from those named in older evidence; CTest names preserved |
| 8a9285df | fix(ci): print QTest log of failed Qt tests | CI only |
| 718aa013 | fix(ci): hyperv-clean-vm SecureString | CI/packaging only |

No product behaviour that the 20 claims depend on changed between c1506e00 and the pin, apart from test packaging.

#### 2. Counts: reported vs reproduced

| Count | README (reported) | Reproduced | Command (main-checkout Release binary) |
|---|---|---|---|
| Catalog strategies | 292 | **292** (also 292 with `--include-disabled`) | `midigenesis strategies \| tail -1` |
| Genre profiles | 52 | **52** | `midigenesis presets \| tail -1` |
| MGL 1 constructs | 126 | **126** = 101 compiled + 9 validated + 16 recorded (110 counted as realized) | `midigenesis mgl coverage --out F` |
| Metrics | 110 | **110** (`mg.metrics.v1`, total 110) | MCP `metrics.catalog` over stdio |
| MCP tools | 69 | **70** tool contracts (65 distinct operations, 5 variants, 0 aliases) | MCP `tools/list` (with and without `--root`); `midigenesis_mcp --print-catalog` also says 70 |
| Role profiles | 20 | **20** | grep of the role table in `src/orchestration/role.cpp` |
| Mutation operators / crossover kinds / arrangement templates | - | 66 / 5 / 108 | `--print-catalog` |
| Sealed holdout / tuning prompts | - | 10 / 30 | `docs/protocol/prompts/{holdout,tuning}.json` |
| Ledger | 610 + MG-611 | 611 records: 609 pass, 2 blocked (MG-010 withdrawn, MG-135 release candidate) | python over `.autonomy/ledger.json` (read-only) |

**MCP discrepancy.** README and `docs/guides/api-mcp-setup.md` say 69; the generated `docs/mcp/tool-catalog.md` and the
live server say 70 (`guide.read`, present in source since MG-197, 2026-11-30). The gate's `docs.check` passed at
`8e738030`, so either the gate binary reported 69 or the difference comes from the dirty main-checkout build. Resolved by reading
on 2026-12-22: the catalogue and source at the pin both have 70, so 70 may be cited. The pinned build itself has no MCP
server to query.

Ledger `real_validation` states: 15 pass, 24 pending, 572 not_applicable. "Pass" in the ledger means the feature's
gate passed; it is not an experimental result.

#### 3. Capabilities relevant to claims C01..C20

Status words as defined above. File:line points at the entry function or the guarding check.

| Claim | Capability | Code location | Status | Notes |
|---|---|---|---|---|
| C01 | MGL validate and deterministic compile with seed | `src/mgl/semantic.cpp:403` `validateSemantics`; `src/mgl/compiler.cpp:154` `compile` | **observed**, tested | `mgl validate` on `ep-pilot/01_ignition.mgl`: ok, 0 warnings; two compiles at seed 1 gave byte-identical MIDI (sha256 `670d1f01…`). Tests `cli.mgl_compile_deterministic_midi`, `cli.mgl_compile_deterministic_project`, `test_mgl_compiler` |
| C01 | Direct LLM note output (comparison arm) | `src/orchestration/full_song_workflow.cpp:287` (8-bar windows, `mg.role.result/1` notes) | observed in logs (MG-375) | The only existing "direct notes" path; LLM writes notes per window, not MGL |
| C01/C03 | Real-model benchmark arms (direct MGL, MGL + tools) | `src/evolution/comparative_benchmark.cpp:501` `generateRealArm` | observed in logs (MG-286), tested with mocks (`test_comparative_real_arms`) | Exploratory subset only |
| C02 | Hierarchical plan (sections, arrangement, themes, patches) | `src/mgl/arrangement.cpp`, `src/mgl/timeline.cpp`, `src/mgl/patch.cpp:95` | implemented, tested (78 registered `mgl`-named CTests) | 16 constructs are "recorded" only (e.g. ENERGY..TO, VARIATION, DEVELOPMENT, VOICING) and do not change notes; CADENCE goals are validated only |
| C03 | Procedural engines | `src/generators/` (42 files) | **observed** (292 strategies) | Lab sweep: 5 of 7 lead engines ignore the chord under each note (docs/lab/params) |
| C04 | 20 role profiles; coordinator | `src/orchestration/role.cpp:92..` ; `src/orchestration/coordinator.cpp:29-36` | implemented, tested | The coordinator's runnable list has 9 roles; melody, bass, rhythm, percussion, orchestrator, counterpoint, expression, form and genre specialists never run in the AI song flow |
| C05 | Curated per-role tools (<=20, read/analyze/propose) and tool loop | `src/orchestration/role_tools.cpp`; `src/ai/toolloop.cpp:27` `runToolLoop`; `src/mcp/tool_registry.cpp:263` | **observed** in logs, tested (`core.role_tools`, `core.role_tool_loop_resume`, `test_mcp_role_tools`) | Tool use depends on settings: Claude effort low made 0 tool calls; effort medium made 520 |
| C05 | Diagnosis tools (`evaluate.diagnose`, `score.*`) | MCP registry | **observed** (tools/list), lab-observed (mcp-trial) | mcp-trial: diagnose misleading on 2 of 4 songs |
| C06 | Bounded critique / refinement | `src/orchestration/durable_critique.cpp:222`; `src/evolution/critic_guided.cpp`; `src/evolution/local_refinement.cpp` | tested (`core.durable_critique_standalone`, `test_comparative_benchmark`) | A1 vs A2 offline arms exist (24 proposals per cell) |
| C07 | Transactional edits, stale-revision and lock refusal | `src/workspace/service.cpp:495` (`ws.service.stale`), `:508` (locks); `src/mgl/transaction.cpp:92` | implemented, tested (`test_mgl_transaction`, `test_workspace_lock`, `core.region_locks`) | `midigenesis_ws` exit code 7 = refused (stale, locked) |
| C08 | Decompile, MIDI/MusicXML export | `src/mgl/decompiler.cpp:136,470`; `src/export/package.cpp:189` (MusicXML 4.0) | **observed** (decompile ran with 2 explicit notes on non-carried data), tested (`export.musicxml_xsd`, `midi.roundtrip_probe_*`) | MusicXML drops percussion tracks (announced) |
| C09 | Durable workspace, recovery, archive | `src/workspace/` (`startup_recovery.cpp`, `archive.cpp`, `checkpoint_scheduler.cpp`, `request_journal.cpp`) | tested (`test_workspace_crash`, `core.workspace_recovery_standalone`, `test_fault_archive_portability`; 13 recovery/archive tests) | Checkpoint replay observed in real-run harness (0 replays needed) |
| C10 | Network policy, consent, offline core | `src/qt/netpolicy.cpp:122`; `src/ai/consent_policy.cpp`; `src/ai/privacy.cpp`; ADR 0001 (Qt-free, network-free core) | tested (`test_netpolicy`, `governance.offline_probe_selftest`, `test_consent_policy`, `test_privacy_payload`) | No traffic capture exists as evidence; privacy guarantee not claimed. Import lists of a later Windows build (5a4c65af3e, read 2026-12-23): `midigenesis.exe` and `midigenesis_mcp.exe` import only the Windows kernel library and the C/C++ runtime; `midigenesis_ws.exe` and the studio, which can use a provider, link Qt Network; the other two load a Windows network library only through Qt Core. This does not show that nothing can connect: `midigenesis.exe` can start other programs |
| C11 | Provider-neutral factory, Claude + local Qwen | `src/ai/provider.cpp`, ADR 0007; `src/ai/claude_connect.cpp` | **observed** in logs (MG-607 connect, MG-375, MG-286) | Single model versions: `claude-opus-5-5`, `qwen/qwen3.8-27b` |
| C12 | Budget reservation, worst-case preflight, caps | `src/ai/budget.cpp:237`; `src/workspace/provider_budget.cpp:195`; harness hard cap `tests/tools/real_validation.cpp:115` | **observed** in logs (spend.jsonl: 0 cap refusals in real runs; one MG-286 in-memory budget refusal before send), tested (`test_budget`, `core.provider_budget_standalone`) | |
| C13 | Metric registry and validity tooling | `src/analysis/metric_registry.cpp`; `src/analysis/metric_validity.cpp`; `include/midigenesis/analysis/metric_validity.h` | **observed** (110 metrics), tested (`metrics.validity_report`, `oracle.validity_statistics`) | MG-287 negative results, section 4 |
| C14 | Pareto ranking (non-dominated sorting, crowding) | `src/analysis/ranking.cpp:57`; `src/evolution/diversity_search.cpp` | tested (`test_ranking`, `oracle.multiobjective_ranking`) | No Pareto-vs-scalar experiment exists |
| C15 | Harmony context, motifs, themes | `src/mgl/harmony.cpp`, `src/mgl/motif.cpp`; `src/analysis/analysis.cpp:86` `melodyLine` | implemented, tested (`test_mgl_harmony`, `test_mgl_motif`, `test_motif_transforms`) | The melody metrics read only the first LEAD track (the highest pitched track if there is no lead); `longform.theme_recurrence` is unknown for MGL songs (its value field shows 0; themes not tagged) |
| C16 | Groove, rhythm and expression engines/metrics | `src/generators/`, `src/analysis/metric_groove.cpp`, `metric_expressive.cpp` | tested (`test_groove_algorithms`, `test_expression_generation`, `test_metric_groove`) | |
| C17 | Full-song workflow, AI song flow, plan from brief | `src/orchestration/full_song_workflow.cpp:287`; `src/composer/ai_song_flow.cpp`; `src/orchestration/plan_editing.cpp:427` `planBriefText` | observed in logs (MG-375, MG-607, P1a), tested (`core.full_song_standalone`) | P1a: default `Tempo: 120 BPM` line overrides a prose tempo |
| C18 | Album layer | none in product | **planned** (lab proposal only); lab prototype checks in `docs/lab/ep-pilot/build.py` | "No album, setlist or collection concept exists" (pipeline-map) |
| C19 | Originality screening (MG-085) and diversity fingerprints (MG-270) | `src/analysis/analysis.cpp:530-565`; `src/analysis/diversity.cpp:45`; `include/midigenesis/analysis/diversity.h` | implemented, tested (`test_diversity`) | Disclaimer in code: not a legal determination; refuses unapproved references |
| C20 | Seeded reproduction, bundles, governance | `src/export/package.cpp:456`; `src/cli/main.cpp:335` `reproduce` | **observed**: `generate --preset progressive_trance --seed 2026` gave the README's line exactly (160 bars, 7 tracks, 6970 notes); `export` + `reproduce` said "identical canonical MIDI" | Bundle has 18 files here vs README "files=19" (README elides with `...`; not a defect by itself) |

Architecture ADRs: `docs/architecture/adr/0001..0008` (Qt-free network-free core; MGL in core; orchestration state in
core; provider transport in service layer; MCP tool service process; CLI/studio composition; unified provider factory;
workspace single authority) and `docs/round3/adr/0001-workspace.md`. Release: HOLD (OD-4); MG-135 blocked.

#### 4. Existing evidence classes

All repository evidence below is **system-specific and exploratory**. None counts toward literature slots, and none
was produced under a paper preregistration.

##### 4.1 Lab exploratory results (research lead, offline unless stated)

| Study | What was measured | Key result (metrics are guards, not quality) |
|---|---|---|
| P0 EP pilot (`docs/lab/ep-pilot/REPORT.md`) | 4 hand-written MGL plans (the session itself as planner), 3 seeds, guards + album checks | All 4 tracks pass all guards after <=3 revision rounds (11 plan edits); half the failures were deterministic (role gate ranges, engine register minimums); guard values identical across seeds 1-3 in these 4 plans (no selection signal from these guards; on a later build, a9fe87a1e0 (not gated), 12 metrics were the same at four seeds in 7 of 28 plans with a written theme, and the theme notes in all 28, RP-729). Plans written by Claude Code, not an in-app provider: not a matched LLM arm |
| P1a (`docs/lab/p1/RESULTS.md`) | Product `real_validation aisong` with local Qwen on the 4 P0 briefs, 0 USD | 2 of 4 plans refused after one repair (`mgl.sem.duplicate_name` x7; `mgl.arr.too_many_tracks`); both accepted songs at 120 BPM instead of 92/84 (brief tempo overridden); no bass; 94% of output tokens were reasoning; 0 role tool calls. Claude arm (C1, C2) ran 2026-12-03 after the EP-25 fix (08892d1e): 1.211896 USD of the approved 1.50 (main commits b5474266 and 4fd52255) |
| Parameter sweep (`docs/lab/params/REPORT.md`) | 2,592 + 96 offline runs in 4 songs: 7 lead engines (2,268 + 96 runs) and one reference engine (324 runs) | Only `search_cadence_target` (phrase_bars 4, density 0.55-0.6) meets the target; 5 engines are chord-blind (strong-beat chord tones 0.50-0.60); fractional integer params silently truncated; `phrase_bars=3` in 3/4 fails deterministically |
| Song trial 1 (`docs/lab/songs/TRIAL.md`) | 4 songs x (AI-written THEME vs engine lead), seeds 1-3 | AI-written themes: strong-beat chord tones 0.99-1.00 vs engine 0.44-0.77; melody metrics read only the first lead track (the highest pitched track if there is no lead); `theme_recurrence` is unknown for MGL songs (its value field shows 0). **Contains a mention of owner ratings: excluded (4.4)** |
| MCP trial (`docs/lab/mcp-trial.md`) | One agent session improving 4 corpus songs via MCP only | 7-9 calls suffice when primed (16-30 cold); a gamed candidate scored "in band" on every objective (A4/G4 oscillation); `evolve_refine` results cannot be kept; 11 tool defects listed |
| Pipeline map (`docs/lab/pipeline-map.md`) | Source reading at a52136ad | 9 of 20 roles run in the AI song flow; no album layer; unrealized constructs |

##### 4.2 MG-287 metric validity study (negative results; `docs/metrics/validity-study.md`, data `validity-study.json`, CTest `metrics.validity_report`)

Material: 36 original synthetic pieces (MG-273; three styles) + the MG-286 tuning report. No human data
(human correlation and inter-rater reliability are tooling-only, verified on synthetic data; blocked, out of scope).

- **Invariance** (tempo x1.3, velocity x0.82): passes for known values; `rhythm.accent_alignment` moves up to 0.046
  under velocity scaling (within its 0.05 tolerance). **O3 `longform.energy_arc_fit` is unknown on all 36 pieces**
  (counted as failures).
- **Known groups** (seeded pitch shuffle; pass needs >=70% lower, exact Wilcoxon p<=0.05, r<0):
  O4 phrase development **fail** (25 of 36 lower, one short of the 70% rule; the 11 unchanged start at 0 and cannot fall; r -1.00, p 6.0e-8); O5 gap fill **fail, wrong direction**
  (rises; 33% lower, mean +0.262, r +0.67 [+0.37, +0.88], p 2.5e-4); leap recovery **fail** (19% lower, r +0.29
  [-0.11, +0.68], p 0.15); chord-tone ratio pass (100%, mean -0.456); O1, O2, accent alignment unchanged as expected;
  O3 inconclusive.
- **Gaming** (single-metric random mutation, 40 proposals, 6 pieces): leap recovery **gameable** (mean +0.232, max
  +1.000, others -0.029); accent alignment **gameable** (+0.159, others -0.038); O4 and O5 inflatable (+0.222,
  +0.150); O1-O3 "resistant" only because no operator reaches them. Both gameable metrics are in the MG-286 critique
  fitness.
- **Rank stability** of MG-286 arm rankings: originally only O3 stable; after the MG-290 re-run (87-90 cases)
  bootstrap agreement O1 0.55, O2 1.00, O3 0.51, O4 0.81, O5 0.49 (record of 2026-11-30; remade on
  2026-12-06: O3 0.36, O4 0.875, O5 0.41), so only O4 is a stable full ranking.
- **11 failures** recorded in total; conclusion: every studied metric remains diagnostic, none is a quality proxy.

Related offline benchmark (MG-286 tuning set, `docs/benchmarks/round2-comparative-tuning.md`, 0 USD): A1 (MGL +
critique) vs A0 (round-1 procedural) on primary O3: mean -0.152, r -0.920, Holm rejected, **opposite to the
preregistered H2**; A2 vs A1 (critique removed) on O3 not distinguishable from zero; O1/O2 unknown for MGL arms (no
chord map). Holdout evaluation never run (sealed, owner-run).

##### 4.3 Real provider runs (owner-approved, engineering session; read from logs, keys not opened)

Spend source: `.autonomy/evidence/real-runs-20261201/spend.jsonl` (2,843 lines) and `spend.md` (local file, not found on 2026-12-12; the totals here can no longer be re-checked from it). Price: Opus 5.5
input 4 / output 20 USD per MTok (official page, read 2026-12-01). Models: `claude-opus-5-5` (API), `qwen/qwen3.8-27b`
(LM Studio, loopback, 0 USD).

| Target | Claude requests | Claude USD | What was measured |
|---|---|---|---|
| MG-496 smoke, MG-494 resume | 2 + 3 (1 outcome unknown, charged at worst case 0.034265) | 0.041 + 0.069 | smoke and durable tool-loop kill/resume |
| MG-375 reduced (7 provider windows of 140) | 40 | 1.337 | plan_only vs tool_use, effort low: Claude 0 tool calls; Qwen 13 |
| MG-286 real benchmark arms | 334 | 13.016 | Claude direct MGL 54 ok / 2 failed, Claude + 2 MGL tools 55/0 (86 tool calls); Qwen direct 46/13, Qwen + tools 28/30 (31 failed in the recorded cells, see Table T10; 398 requests, 6.5 h). Matched subset of tuning prompts, one sample per cell |
| MG-375 full 140 windows, effort low | 393 | 14.769 | Claude plan_only 137 merged / 3 quarantined; tool_use 132/2/6 failed, **0 tool calls**. Qwen (66k ctx, 0 USD) plan_only 104 merged / 36 failed, tool_use 70/70 (391 tool calls; failures mostly output cut off by reasoning) |
| MG-375 full, effort medium, 10 curated tools + draft-check | 627 | 32.480 | plan_only 140/140 merged (9.46 USD); tool_use 140/140 merged, 520 tool calls (21.72 USD, 2.3x); 83 of 101 metrics differ; one run per variant |
| MG-607 connect + AI song | 1 models request + 23 | 0.530 | Claude: 22 role calls, 35 tool calls, 1 proposal applied, **20 bars** for a 60 s brief, 7 tracks. Qwen: 10 requests, 0 tool calls, 2 proposals applied, 30 bars, 5 tracks; 7,524 of 8,208 output tokens reasoning |
| **Total Claude** | ~1,425 | **62.24** (62.207 from reported usage + 0.034 worst case) | Cap history: 10 -> 30 -> 79.23 USD; MG-607 cap 71.71 |

The research P1 cap (total 63.741685 USD, i.e. +1.50) was used after this baseline was written: P1 Claude runs C1/C2 ran on 2026-12-03 for 1.211896 USD (main commits b5474266 and 4fd52255; summary in experiments.md §4). All runs:
single model version, one run per variant (two for MG-375 reduced Claude), no quality claim, explicitly exploratory
in their own notes. They can be cited only as exploratory system observations (feasibility, failure modes, cost, tool
use rates), not as confirmatory comparisons.

##### 4.4 Human-study items: OUT OF SCOPE, must not be cited as evidence

- MG-285 human study: `docs/protocol/human-study/status.json` = owner-blocked, **0 participants, 0 ratings**.
- MG-284 blind-listening packages, Bradley-Terry preference model, per-task preference feedback: tooling only.
- MG-287 human correlation / Krippendorff alpha: tooling verified on synthetic data only.
- Owner informal ratings mentioned in `docs/lab/songs/TRIAL.md` ("owner's first ratings, pairs 01-04") and listening
  sets in `out/`: informal, excluded.
- MG-119 and MG-070..075: not applicable by owner decision. The checks in Section 9.8, item 24 were not observed; MG-609 owner visual review pending.
- MG-606 "scripted journeys" are labelled scripted, not human usability: may be cited only as automated UI checks.

##### 4.5 Literature state

`docs/lab/paper/evidence-register.json`: status empty-awaiting-verification, 0 works, 0 links. Seed list has 5
entry points (ComposerX, MuseCoco, ChatMusician, ByteComposer, an evaluation survey), not verified. The engineering
source register (`docs/research/source-register.md`) references about 612 distinct S-IDs; reuse only after
independent verification. `access-probes.jsonl` (8 lines) and `evidence/literature/` are untracked RP-002 work in progress.

> Update 2026-12-03 (later): superseded. The regenerated register counts 366 of 460 proposed links (292 distinct
> works); 80 of 80 reasons have at least 2 counted links, 76 have at least 3, and 8 have no counted direct link
> (`validation-report.md`, `claim-evidence-matrix.csv`).

#### 5. Feasibility of RQ01..RQ20 tests

Offline = existing binaries, 0 network, 0 USD (`midigenesis`, `midigenesis_ws`, `midigenesis_mcp` over stdio,
`compare_tool`, `validity_tool`, `metric_tool`, `real_validation --mock yes` for connect/aisong, `real_validation
fullsong --variant offline`). Provider = needs Claude spend and/or LM Studio time (new owner authorization and cap).
Existing logs may supply exploratory, non-preregistered data for provider arms.

| RQ | Feasibility | Offline command family / blocker |
|---|---|---|
| RQ01 plan-and-compile | **Partial**: engines-only and MGL-compile arms offline; direct-LLM and LLM-plan arms need provider (MG-286/MG-375 logs exploratory) | `midigenesis generate --preset/--prompt --seed`, `mgl validate`/`compile --seed`, `analyze`; `compare_tool run` (A0-A3) |
| RQ02 hierarchical vs flat | **Offline** at compiler level with research-authored fixture plans (flat vs sectioned MGL); LLM-authored plans need provider | `mgl validate/inspect/compile`, `analyze` (sections, structure adherence) |
| RQ03 procedural engines | **Partial**: engine families fully offline; direct-LLM comparator needs provider | `midigenesis strategies`, `catalog ID`, `preview ID --param --seed`, `pipeline`, `analyze` |
| RQ04 role specialization | **Needs provider** (mock tests plumbing only); also limited by 9-of-20 roles in the coordinator | `real_validation aisong --mock yes` for harness dry runs only |
| RQ05 tool grounding | **Partial**: seeded-fault construction and tool facts offline; LLM diagnosis needs provider | `midigenesis_mcp` stdio (`evaluate.diagnose`, `evaluate.gate`, `score.*`), `analyze` |
| RQ06 bounded revision | **Offline** for algorithmic critique vs none vs uniform random matched proposals (A1/A2/MG-281 baseline); LLM critique needs provider | `compare_tool run` (tuning set only), MCP `evolve.refine`/`evolve.search` |
| RQ07 transactional edits | **Offline** | `mgl patch --dry-run`, `mgl revision`; `midigenesis_ws command` (stale/locked -> exit 7); MCP `edit.*`, `candidate.*`; state hashes via `midigenesis_ws export --format json` |
| RQ08 interoperability | **Offline** | `mgl compile` -> `mgl decompile` -> `mgl compile`; `midi-export`, `export` (MusicXML), `validate`, `midigenesis_ws import/export` |
| RQ09 persistence | **Offline** (crash injection via existing fault tests; archive roundtrip) | `midigenesis_ws create/import/export/history/health/validate`; existing CTests `test_workspace_crash`, `test_fault_archive_portability` |
| RQ10 local-first | **Offline** (canary payloads, offline probe, process-level traffic observation of CLI/MCP) | `governance.offline_probe_*`, `test_netpolicy`; run CLI/MCP under a network monitor. No privacy guarantee |
| RQ11 provider comparison | **Needs provider** for new matched data; existing MG-286/MG-375/MG-607 logs usable as exploratory only | — |
| RQ12 resource governance | **Offline** with mocks + existing logs | `real_validation aisong/connect --mock yes`; reanalysis of `spend.jsonl` and `wire.jsonl`; budget CTests |
| RQ13 metric validity | **Offline** | `validity_tool check`; `analyze` on seeded corruptions (shuffle, transpose, tempo/velocity scale); `metric_tool snapshot` |
| RQ14 multiobjective | **Offline** | candidate pool from seeds/strategies; MCP `evolve.search`/`evolve.rank`/`evaluate.compare`; scalar = `analyze` composite |
| RQ15 harmony and motif | **Partial**: engine leads and research-authored THEMEs offline (lab songs/params scripts); in-app AI hooks need provider | `mgl compile`, `analyze`, `docs/lab/songs/fit.py`, `docs/lab/params/sweep.py` |
| RQ16 rhythm and expression | **Offline** | `preview ID --param K=V --seed`, `mgl compile` with groove/expression params, `analyze` (timing, density, velocity) |
| RQ17 full-song structure | **Partial**: section-plan compile offline; LLM plans need provider; sealed holdout `docs/protocol/prompts/holdout.json` is reserved for the owner-run round-2 evaluation (`compare_tool final-evaluation --confirm-sealed-run`) and must not be reused without owner decision, so the paper needs its own new holdout | `mgl compile`, `analyze`, `real_validation fullsong --variant offline` |
| RQ18 album structure | **Blocked in product** (no album layer); offline only as lab-script checks on authored plans; shared-bible LLM arm needs provider | `docs/lab/ep-pilot/build.py` style checks over `mgl compile` + `analyze` |
| RQ19 originality risk | **Offline** with synthetic positive/negative controls (transposed/tempo-changed copies, unrelated pieces) and approved original references | MG-085 screening and MG-270 fingerprints are in core; exposure via `analyze` / `metric_tool` needs checking (no dedicated CLI verb found) |
| RQ20 reproducibility | **Offline** | clean pinned build; `generate`/`mgl compile` twice -> hash compare; `export` + `reproduce`; the two CTest tests `cli.reproduce` and `cli.mgl_corpus_reproduce` |

Summary (20 RQs): offline 12 (RQ02, 06, 07, 08, 09, 10, 12, 13, 14, 16, 20, and RQ19 once its screening entry point
is confirmed); partial 5 (RQ01, 03, 05, 15, 17: offline arms only); provider-only 2 (RQ04, RQ11); blocked 1 (RQ18,
no album layer in the product).

> Update 2026-12-03: this baseline describes the build of its date. An album layer (`midigenesis_ws album`,
> MG-629/630) has since been merged on `main` (not yet gated, not evaluated), so RQ18's offline arm no longer needs a
> product change; see deviations.md item 17.
>
> Update 2026-12-03 (later): the "not yet gated" status above is superseded. On `origin/main` ef73eb90 the
> engineering ledger records 28 of 32 Round 5 features (MG-612..643) as pass, MG-629/630 among them, at the batch gate
> of 2026-12-03; MG-638, MG-639 and MG-643 are pending and MG-642 is in progress. Passing a gate is not an evaluation:
> the album layer is still not evaluated here.
>
> Update 2026-12-03 (latest): on `origin/main` b7fdcf55 the engineering ledger records 29 of 32 Round 5 features as
> pass (MG-642 recorded pass); MG-638, MG-639 and MG-643 are pending.
>
> Update 2026-12-03 (node alignment): RQ19 is held to node C19. The library screen flags near-literal overlap of a
> track's top line with approved references at an unmeasured error rate; no shipped GUI, CLI or MCP path runs it, and
> it is not overlap-risk assessment or proof of originality. <!-- node: C19 --> RQ18 is held to C18: an album plan
> could state and check album-level constraints; perceived coherence and diversity are not claimed. <!-- node: C18 -->

#### 6. Open items for later RP tasks

1. Build the pinned SHA cleanly in an isolated directory; record executable hashes; re-check the MCP count (70 by catalogue and source)
   and the three sample hashes.
2. Decide a paper-specific holdout (new briefs) instead of the sealed round-2 holdout.
3. Confirm an entry point for MG-085 originality screening (RQ19).
4. Any provider arm (RQ01, 03, 04, 05, 11, 15, 17, 18) needs a new owner-approved cap; until then use existing logs
   as exploratory and label the arms unavailable.

## Merged from docs/lab/paper/v2/regrade-worksheet.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/v2/regrade-worksheet.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Paper v2 regrade worksheet (RP-184, 2026-12-05)

Fill after R6-090 from the claim table, family table and release manifest, then read the grade off by
`decision-rules.md` (frozen; sha256 in `specs/rp-184-paper-v2-prebuild/status.md`). Machine-readable copy with every
column: `regrade-worksheet.csv`. No result is filled in: Round 6 has produced none at the time of writing.

Reasons: 80; family reasons (an entry can strengthen them): 16; listing-only (can only be weakened): 49; unmapped (unmoved by Round 6): 15.

Columns: now = round 2 grade (G-1 for reasons; claim-strength.md for claims, git history, 9b6750ccc, `docs/lab/paper/archive/review-wave1/`); links = direct/counted; flags: c = conceded, d = design property. Branch grades assume every other entry on the reason passes and a family
support that passes M-1, M-3 and M-4; `robust`/`mixed` is the E39 label (M-2). `list fail` = a listing entry
ends contrary or fails its invariant (W-2/L-2). Empty columns (`outcome`, `adj p`, `status`, `after`) are filled
after R6-090; `after` is computed by C-1 over all mapped entries, not read from one branch.

#### C01 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C01-R1 | A | 5/5 | - | - | E42 E57 E65 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C01-R2 | A | 2/5 | - | - | E05 E49 E50 E56 E57 E58 | W-1..W-3 L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C01-R3 | B | 1/5 | c | E63 | E42 E52 | O-1..O-6 M-1..M-4 W-1..W-3 L-1..L-2 | B (claim B) / B (claim B) | B (claim B) | C (claim C) | B (claim B) | B (claim B) | | | | |
| C01-R4 | A | 4/4 | - | E52 | E63 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |

Support predicate (C01-R3): E63: holm_p < 0.05 and lower_95(heldout_rate - tuning_rate) > -0.15

Support predicate (C01-R4): E52: holm_p < 0.05 and notes_only_clear_accuracy > 0.90

#### C02 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C02-R1 | A | 5/5 | - | E02 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C02-R2 | A | 3/3 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C02-R3 | A | 4/5 | - | - | E17 E51 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C02-R4 | A | 6/7 | - | - | E29 E50 E56 E57 E59 E65 | W-1..W-3 L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C02-R1): E02: holm_p < 0.05 and hl_shift(full - flat) > 0 on notes-only brief-level form adherence

#### C03 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C03-R1 | B | 1/7 | - | - | E41 E51 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C03-R2 | A | 4/4 | - | - | E03 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C03-R3 | B | 1/4 | - | - | E42 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C03-R4 | B | 0/6 | - | - | E01 E49 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |

#### C04 (now B; cap none; reachable by rule: best A, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C04-R1 | A | 2/7 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C04-R2 | A | 3/8 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C04-R3 | B | 1/4 | - | E47 | E48 | O-1..O-6 M-1..M-4 W-1..W-3 | A (claim A) / B (claim B) | B (claim B) | C (claim C) | B (claim B) | B (claim B) | | | | |
| C04-R4 | A | 2/3 | - | - | E06 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C04-R3): E47: holm_p < 0.05 (family C04-R3, computed in R6-090) and hodges_lehmann_shift > 0 over the 24 song differences

#### C05 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C05-R1 | B | 1/4 | c | - | E34 E36 E48 E56 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C05-R2 | A | 2/3 | - | E05 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C05-R3 | A | 4/5 | - | E50 | E05 E35 E49 | O-1..O-6 M-1..M-4 W-1..W-3 L-1..L-2 OPT | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C05-R4 | B | 4/4 | c | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |

Support predicate (C05-R2): E05: holm_p < 0.05 and false_pass_rate < 0.05

Support predicate (C05-R3): E50: holm_p < 0.05 and mean_code_difference(C - B) > 0

#### C06 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C06-R1 | A | 3/3 | - | E29 | E47 E50 E58 | O-1..O-6 M-1..M-4 W-1..W-3 L-1..L-2 OPT | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C06-R2 | B | 5/6 | c | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C06-R3 | A | 6/8 | - | - | E29 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C06-R4 | A | 4/5 | - | - | E29 E34 E36 E47 E48 | W-1..W-3 L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C06-R1): E29: holm_p < 0.05 and hl_shift(L - O) > 0 on the anytime AUC (evaluations 1-12)

#### C07 (now C; cap none; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C07-R1 | B | 1/4 | - | - | E06 E60 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim C) | B (claim C) | | | | |
| C07-R2 | C | 1/5 | d | - | E08 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | C (claim C) | C (claim C) | | | | |
| C07-R3 | C | 0/3 | - | E06 | E34 E36 | O-1..O-6 M-1..M-4 W-1..W-3 | B (claim C) / C (claim C) | C (claim C) | C (claim C) | C (claim C) | C (claim C) | | | | |
| C07-R4 | A | 2/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |

Support predicate (C07-R3): E06: holm_p < 0.05 and adjacent_false_refusal_rate < 0.1

#### C08 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C08-R1 | B | 1/3 | - | - | E07 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C08-R2 | B | 1/4 | - | - | E07 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C08-R3 | B | 1/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C08-R4 | B | 4/4 | c | - | E07 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |

#### C09 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C09-R1 | C | 0/3 | - | E08 | - | O-1..O-6 M-1..M-4 OPT | B (claim C) / C (claim C) | C (claim C) | C (claim C) | C (claim C) | n/a | | | | |
| C09-R2 | A | 3/5 | - | - | E08 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C09-R3 | A | 2/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C09-R4 | C | 0/3 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | C |

Support predicate (C09-R1): E08: holm_p < 0.05 and loss_count == 0

#### C10 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C10-R1 | A | 3/6 | - | - | E15 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C10-R2 | A | 2/6 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C10-R3 | A | 6/8 | - | - | E15 E34 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C10-R4 | A | 2/4 | - | - | E15 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |

#### C11 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C11-R1 | A | 2/6 | - | - | E56 E58 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C11-R2 | B | 4/5 | c | - | E35 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim C) | B (claim C) | | | | |
| C11-R3 | A | 3/4 | - | - | E13 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C11-R4 | A | 3/4 | - | - | E13 E14 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |

#### C12 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C12-R1 | B | 5/10 | c | - | E13 E36 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C12-R2 | A | 4/6 | - | - | E36 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C12-R3 | B | 2/6 | c | - | E13 E14 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C12-R4 | A | 5/7 | - | - | E29 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

#### C13 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C13-R1 | B | 1/8 | c | E43 E59 | E09 E41 E44 E51 E52 E57 E64 | O-1..O-6 M-1..M-4 C-2 W-1..W-3 L-1..L-2 | B (claim B) / B (claim B) | B (claim B) | C (claim C) | B (claim B) | B (claim B) | | | | |
| C13-R2 | A | 5/7 | - | - | E39 E59 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C13-R3 | A | 2/5 | - | E10 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C13-R4 | A | 3/9 | - | - | E09 E39 E44 E64 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C13-R1): E43: holm_p < 0.05 (family C13-R1, computed in R6-090) and hodges_lehmann_shift > 0 on the 12 holdout songs || E59: holm_p < 0.05 and composite_auc > 0.75 against every trivial generator

Support predicate (C13-R3): E10: holm_p < 0.05 and hl_shift(unguarded_share - random_share) > 0

#### C14 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C14-R1 | B | 1/2 | - | - | E11 E44 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C14-R2 | A | 2/5 | - | - | E11 E44 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C14-R3 | B | 1/4 | - | - | E04 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C14-R4 | B | 0/4 | - | - | E11 E39 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |

#### C15 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C15-R1 | A | 5/5 | - | - | E51 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C15-R2 | A | 4/4 | - | E04 | E43 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C15-R3 | A | 3/5 | - | - | E02 E43 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C15-R4 | A | 2/3 | - | - | E02 E41 E51 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C15-R2): E04: holm_p < 0.05 and mean_song_recall > 0.8

#### C16 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C16-R1 | A | 4/4 | - | E03 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C16-R2 | A | 3/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C16-R3 | A | 2/4 | - | - | E03 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C16-R4 | A | 2/6 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |

Support predicate (C16-R1): E03: holm_p < 0.05 and median_rho > 0.9 for every parameter (intersection-union p)

#### C17 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C17-R1 | A | 4/5 | - | - | E02 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C17-R2 | B | 1/3 | c | - | E43 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C17-R3 | A | 5/7 | - | E17 | E51 | O-1..O-6 M-1..M-4 W-1..W-3 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C17-R4 | A | 3/3 | - | - | E03 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C17-R3): E17: holm_p < 0.05 and hl_shift(boundary-aware - current) > 0

#### C18 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C18-R1 | A | 3/4 | - | - | E31 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C18-R2 | A | 2/4 | - | E31 | E04 E32 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim C) / A (claim C) | B (claim C) | C (claim C) | A (claim C) | B (claim C) | | | | |
| C18-R3 | C | 0/4 | - | - | E31 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | C (claim C) | C (claim C) | | | | |
| C18-R4 | A | 4/5 | - | E32 | E31 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim C) / A (claim C) | B (claim C) | C (claim C) | A (claim C) | B (claim C) | | | | |

Support predicate (C18-R2): E31: holm_p < 0.05 and hl_shift(A - B) > 0

Support predicate (C18-R4): E32: holm_p < 0.05 and mean_song_recall > 0.8 and false_flag_upper <= 0.1

#### C19 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C19-R1 | B | 0/3 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C19-R2 | A | 3/3 | - | - | E04 E32 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C19-R3 | B | 1/4 | c | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C19-R4 | A | 4/7 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |

#### C20 (now B; cap none; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C20-R1 | B | 3/8 | c | - | E01 E26 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C20-R2 | A | 4/4 | - | - | E41 E52 E58 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C20-R3 | B | 4/4 | c | - | E01 E26 E39 E41 E49 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C20-R4 | B | 2/7 | c | - | E02 E26 E46 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
