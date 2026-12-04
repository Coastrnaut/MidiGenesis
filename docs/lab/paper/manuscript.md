# A Deterministic, Transactional Substrate for LLM-Planned Symbolic Composition: The MidiGenesis System and Seven Offline Tests

Status: RP-036 final-audit draft with integrated citations, revised after the adversarial review
(`adversarial-review.md`) and the second closest-work reading (`novelty-matrix.md`, 16 works), 2026-12-03; audit log in
`final-audit.md`. Not submitted. Every literature citation is author-year
and is taken only from the counted (independently verified) links of the matching reason in
`claim-evidence-matrix.csv`; "but see" marks contrary evidence from `counterarguments.md`. Sentences that rest on the
literature follow the revised reason wording in `lit/C01.json`..`lit/C20.json`.
Authors, affiliations, repository URL and the venue-required statement on AI assistance are left as placeholders.

Authors: [AUTHORS]. Repository: [URL withheld for review]. Licence: MIT.

---

## Abstract

We describe MidiGenesis, an open-source Windows system for symbolic (MIDI) composition, and test the deterministic
substrate it offers to a language-model planner. In the system's AI path, a general-purpose language model (Claude
through its API, or a local Qwen model) writes a plan in a typed plan language (MGL), and seeded C++ engines compile
the plan to multitrack MIDI. Around this sit a metric registry, a revisioned song workspace with track and note locks,
stale-revision refusal and atomic commits, and a provider layer with consent, budget reservation and an offline default.

We report seven computational experiments (X1-X7) under an internal analysis plan committed before the runs.
**No experiment includes a language model.** All ran offline, on one machine, against a build pinned to one
commit. They test the engines, compiler, workspace and metrics that an LLM planner would use, not LLM planning.
- **X1, determinism:** repeated generation was byte-identical in 72 of 72 (brief, seed) pairs, and repeated MGL
  compilation in 60 of 60, on the same machine and build.
- **X2, brief adherence (offline parser):** every scored constraint was met in both arms (tempo, key and metre in
  both; duration in the prose arm), a ceiling partly built into the design. Post hoc, on the unscored genre, the prose
  parser recognised only 5 of 23 non-default genre names (6 of 24 including the default), against 24 of 24 for
  structured input (exploratory).
- **X3, parameter control:** `density` is an integer parameter (1-4). Our fractional levels were truncated to 1, 2, 2
  and 3, so the preregistered test sampled three integer levels and never level 4. Notes per bar rose over those
  levels in 6 of 6 strategies; whether `density` is a fine-grained control was not tested. The exploratory `energy`
  parameter changed notes per bar by 1-19% and did not control velocity.
- **X4, edit safety (command line, one principal):** all 240 injected faults (80 per class, over 8 workspaces) were
  refused with state unchanged: whole-score replacements sent with a non-head revision token, edits to tracks
  flagged locked, and invalid scores (10 fault types, 7 of them out-of-range values). All 80 valid controls were
  accepted, but all ran before any lock existed. No AI actor was involved. These are enumerated outcomes of
  deterministic checks, not sampled rates.
- **X5, roundtrip:** the engines emitted same-pitch overlapping notes, which MIDI cannot represent, in 22 of 24
  generated projects (2,505 note events, up to 302 in one piece). The decompiler drops them with a counted warning,
  so compile, decompile and compile was identical for only 2 of the 24.
- **X6, metric validity:** five of five testable pitch metrics passed a pitch-shuffle known-groups test, but two of
  the five (leap recovery, phrase development) failed the same test in an earlier study. Two metrics were misassigned
  by our analysis plan (interval entropy rises, as an entropy should; accent alignment is a rhythm metric). Accent
  alignment failed velocity invariance (11 of 24 within tolerance). Gap fill could not be measured through the
  command line.
- **X7, Pareto vs one score:** a mean 0.68 of non-dominated candidates fell outside the composite score's top three.
  A ranking that is random with respect to dominance gives 0.70 in expectation (permutation 95% 0.66-0.74), so the
  composite cannot be told apart from a random ranking on this endpoint. The composite, a fixed genre profile,
  agreed only moderately with random weightings of five other objectives (median Kendall τ 0.42; two random
  weightings agree at 0.56).

We also report two earlier negative results: an offline benchmark that went against its own preregistered
hypothesis, and a metric-validity study with 11 failures. LLM behaviour appears only in exploratory provider runs,
mostly one run per cell.
There was no human listening and no user study, and we make no claim about musical quality. No matched comparison
between language models, or between LLM-written notes and LLM-written plans, was run: those arms are blocked without
an approved provider budget.

---

## 1. Introduction

Large language models (LLMs) can write music in text notations. They can also call tools and coordinate as several
"agents". Several recent systems combine these abilities for symbolic composition (Section 2). These systems differ
in what the LLM writes. Some write the notes directly in ABC notation. Some write musical attributes that a trained
model turns into notes. Some write a song plan that non-neural engines expand into notes. Some write programs in a
live-coding language that an interpreter renders. Some call editing tools on a project. These choices can affect
validity, control, reproducibility
and safety of edits. They are rarely tested apart from listening quality. <!-- node: C01, C07, C20 -->

MidiGenesis takes one position in this design space. The LLM writes a *plan* in a typed language. Deterministic,
seeded engines write the notes. A transactional workspace guards every change, whether it comes from a person, a
script or a model. The design rests on reasons we take from the literature, such as explicit intermediate attributes
giving the
generator checkable targets (Lu et al. 2023; von Rütte et al. 2023; Dai et al. 2021), grammar or parse checks exposing
malformed output (Yuan et al. 2024; Scholak et al. 2021), and commit-time revision checks detecting edits invalidated
by intervening commits, at the granularity checked (Kung and Robinson 1981; Berenson et al. 1995). These reasons
motivate the design. They are not evidence that the design works. <!-- node: C01, C02, C07 -->

This paper tests only what can be tested offline and without people: the deterministic substrate that an LLM planner
uses (engines, plan compiler and decompiler, workspace and metrics). **No experiment in this paper includes a language
model.** Whether LLM-written plans are better, safer or more faithful than other designs is not tested; LLM
observations are exploratory only.

The paper has a narrow scope by choice:
- It is computational only. No listening test, survey, rating or usability study was run.
- It makes no claim about musical quality, creativity, coherence or legal originality.
- It spends no provider budget. Every arm that needs a language model call is reported as blocked.

### Contributions

1. **A system description** of an architecture in which an LLM writes a typed plan (MGL), seeded engines compile it
   to multitrack MIDI, and a revisioned workspace guards edits from any source. Each component is labelled as
   implemented, tested in the repository, tested in this paper, observed in exploratory logs, or planned.
2. **Seven offline experiments under an analysis plan committed before the runs** (X1-X7) on determinism, brief
   adherence, parameter control, edit safety, roundtrip loss, metric validity and Pareto vs scalar ranking, with no language
   model in the loop. We report the actual numbers, including a ceiling result (X2), a parameter test that sampled
   only three integer levels (X3), lossy roundtrips (X5), metric failures (X6), a ranking endpoint that a random
   ranking matches (X7), and post hoc corrections found by an adversarial review (Section 4.5).
3. **Reported negative results** from earlier protocols (MG-286, MG-287) and exploratory provider runs, kept separate
   from the confirmatory results.
4. **A closest-work comparison** with sixteen systems (Section 2). Much of the design has prior work there: an LLM
   song plan expanded by non-neural engines into multitrack MIDI (Poćwiardowski et al. 2025), LLM-written code in a
   typed music language rendered deterministically (Ding 2026; Kim et al. 2026), and stale-source refusal with
   protected scopes for LLM-proposed score edits (Gao 2026). What we did not find among the sixteen systems examined:
   - a typed plan *language* (grammar, validation, formatting) between the LLM and *seeded* generative engines that
     write notes the LLM did not write. This is a design difference; LLM authorship of such plans is not tested here.
     What we tested is seeded, byte-identical replay of the offline generation path, on research-authored plans, on one
     machine (X1); <!-- node: C01, C20 -->
   - track and note locks that persist in workspace state and bind every later commit, combined with stale-revision
     refusal, in one store shared by manual, plan, agent, command-line and MCP edits. This is design only: X4 did not
     test persistent locks across actors. It tested one command-line principal, with the lock carried as a flag in the
     submitted score and no AI actor. <!-- node: C07 -->

   These are statements about the sixteen works we examined, not claims to be first. Typed and rule-based
   composition formalisms are much older than LLMs (Section 2.6), so the remaining difference is narrow: an LLM as
   the author of a typed, validated plan whose notes come from seeded engines, with replay. Two further items are
   not novelty claims: the invariance, known-groups and gaming tests of the system's own symbolic metrics, used as
   diagnostics of selected constructs (tested in X6 and MG-287; perturbation testing of metrics is not a new method,
   Section 2.4) <!-- node: C13 (open) -->, and the joining of the plan language, propose-only role tools, the
   workspace, budget governance and an offline default in one system (design; parts tested only as stated in Section
   3). On edit safety, SeraEdit's R1 manuscript reports stronger evidence than ours: it measures false refusals, and
   we do not.

Byte-identical replay of a seeded procedural generator is a generic property of such generators; we report it because
everything after a model's output depends on it, not as a differentiator.

Section 2 reviews the closest work. Section 3 describes the system. Section 4 gives the method. Section 5 reports
X1-X7, the earlier negative results, the exploratory observations and a claims-versus-code audit. Section 6 lists
the blocked arms. Sections 7
to 9 cover threats to validity, limitations and claims we do not make. Section 10 concludes.

---

## 2. Related work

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

### 2.1 What the language model writes

**Notes directly.** ComposerX (Deng et al. 2024) has role agents write ABC notation. ABC is parsed but not compiled
from a plan. CoComposer (Xing, Plaat and van Stein 2025) also writes ABC directly. ChatMusician (Yuan et al. 2024) is a
fine-tuned LLaMA2-7B that writes ABC. Libretto (Xu 2026) defines an LLM-native note grammar (bar blocks, chord labels,
pitch at onset slot with duration). The grammar renders to MIDI by direct encoding, so the notes still come from the
model. In all of these, converting the LLM's text to MIDI is deterministic; what differs from MidiGenesis is that no
generative engine adds notes the LLM did not write.

How well general-purpose LLMs meet explicit constraints when they write notes directly has now been measured; all
three works below are preprints. On MusicConstraintBench, Llama-3.1-70B writing ABC satisfied every constraint on 0.630 of
single-constraint items but on 0.044 of four-constraint items, and it wrote a parseable score for 0.970 of mixed items
while satisfying all their constraints on only about 0.38 (Liu and Tang 2026). Across families, zero-shot general LLMs
did far worse on bar-duration bookkeeping (at most 0.248) and length (at most 0.281) than the two strongest did on key
(0.719 and 0.767); a 4B model trained on the benchmark's deterministic verifiers, with no plan layer, reached 0.580
all-satisfied over all items (Liu and Tang 2026). An 8B instruction model editing a persistent ABC score was
admissible to an operation checker in 29.37% of 1,750 attempts, partly through format failures (Fernandes et al.
2026). On 40 twelve-tone briefs with four paired models, a pipeline that compiles the brief to a structured
specification, plans, assigns pitch content symbolically and verifies raised constraint-checked delivery from 13.3% to
48.1% of 480 runs against raw one-shot LLM writing; the components are not isolated (Dai et al. 2026). <!-- node: C01 -->

**Code in a music language.** StruSpec (Ding 2026, a preprint) has LLMs write Strudel live-coding programs; a bounded,
deterministic subset is executed by the pinned official runtime and checked against typed contracts, with
counterexample-guided repair. Decomposer (Kim et al. 2026) has frontier LLMs and fine-tuned open Qwen3 models write
Strudel programs that a deterministic headless runtime renders to MIDI; random modifiers are forbidden to keep rendering
deterministic. Okuda and Jo (2023) had a fine-tuned GPT-3 write TidalCycles code that ChatGPT then modified during live
performance. A typed, validated language between the LLM and the MIDI output is therefore not new. In these works the
program's expressions denote the notes and their repetitions, so the LLM still writes the patterns that become notes.
StruSpec also shows that admission is not correctness: of 4,000 generations from four models, 81.03% compiled but only
15.98% met every hard constraint, and showing the correct contract before generation lowered first-attempt success
(23.17% without it, 18.67% with it).

**A plan or attributes, executed by another stage.** M6(GPT)3 (Poćwiardowski et al. 2025) is the closest work on the
plan side. An LLM writes a JSON song template (sections, tempo, metre, scales, tracks with instruments, chord
progressions, repeats, valence-arousal points), which the user can have the LLM revise. A genetic algorithm, Markov
chains and rules then write melody, bass, motif, chord and drum tracks of a multi-minute, multitrack MIDI song. Its
engines are randomised, and no seed or replay test is reported. This is the same architecture class as an MGL plan
compiled by engines. Its listening test (hand-picked pieces, 23 listeners, no significance test) is the only
comparison we found of an LLM plan plus a training-free realiser against LLM-only output, so whether such realisers
complement an LLM planner is unmeasured. <!-- node: C03 --> ByteComposer (Liang et al. 2024) has an expert LLM choose musical attributes; the generator is
GPT-4 writing ABC or a trained TunesFormer-Plus sampler. MuseCoco (Lu et al. 2023) maps text to attributes with a
fine-tuned BERT classifier, not a generative LLM, and a trained transformer samples the notes. Text2Score (Bhandari et
al. 2026) has an LLM write a structured bar-wise plan (instruments, range, density, tempo, metre, key, pitch-class
harmony, dynamics). A trained decoder with a plan encoder generates ABC. Text2Score also reports a matched comparison of
its plan-then-execute approach against direct LLM composition (ComposerX re-run with a newer model), in its favour, and
tests open-weight planners. In that comparison ComposerX produced valid output for only half of the prompts, but on
its valid outputs it matched the requested key and time signature every time, the key significantly more often than
the plan route; the mechanism behind the plan route's advantage is not isolated. Any general statement that plans beat direct notes
is therefore Text2Score's result, about trained executors and mainly validity and bar bookkeeping, and not ours.
<!-- node: C01 -->

**Tool calls.** IteraSong (Lu et al. 2026) is the closest work on the tool side. A single LLM agent (hosted Qwen-Max)
calls MCP editing primitives at global, track, section and bar or note level on a persistent multitrack project. A
rule-based pop generator produces drafts and generative edits. WeaveMuse (Karystinaios 2025) has a manager agent route
tool graphs to neural generators. MusicAgent (Yu et al. 2023) has an LLM task planner decompose a request into
subtasks and select music tools, mostly trained neural models. DAWZY (Elkins et al. 2025) generates Lua scripts and MCP
calls for a digital audio workstation, mainly for audio, effects and track operations.

**Edits.** SeraEdit (Gao 2026) has an LLM write JSON patch operations on an existing MusicXML score, which deterministic
operations apply. Its code, but not its paper, also has a small composition path: an LLM fills a schema-constrained
JSON plan, and a seeded local realizer writes pitches for existing notes of a selection.

MidiGenesis writes a typed plan language with sections, arrangement, engine choices and optional explicit theme notes,
and seeded engines compile that plan. Relative to M6(GPT)3 the difference is a typed, validated language and seeded,
replayable engines, not the plan-plus-engines idea. Relative to the Strudel and TidalCycles works, the difference is
that the plan level leaves the notes to generative engines. A direct-notes path also exists in the product, but this
paper does not compare the two (Section 6).

### 2.2 Roles and multiple agents

ComposerX, CoComposer and WeaveMuse use several role or specialist agents. ByteComposer uses staged modules rather
than peer roles, MusicAgent one LLM in planner and selector steps, and Okuda and Jo two models in a loop. The evidence
on benefit is mixed. In CoComposer's own comparison (its Table 2), a single GPT-4o agent scored above ComposerX on all
four axes of an automatic audio-aesthetics predictor, and close to CoComposer on three of them; on production
complexity CoComposer reports an advantage over the single agent. In Text2Score's comparison, ComposerX's multi-agent
output was valid for only half of the prompts. In the wider literature, role prompts partition a task into
subproblems, and one agent can follow the same partition. That evidence comes from code and symbolic-music agents and
is not budget-matched (Deng et al. 2024; Qian et al. 2024; Dong et al. 2024). At matched budgets or workloads,
separate specialised agents gained only conditionally, with parity or loss in most comparisons (Khatua et al. 2026).
<!-- bib: Khatua2026cooperbench (counted link C04-R4). Tran and Kiela (arxiv:2604.02460) and OneFlow (arxiv:2601.12307) are lit/C04.json C04-R1 contrary entries, not counted links, so uncited (RP-002 T060d). -->
A separate critic exposes errors mainly when it brings information or capability the generator lacks (Olausson et
al. 2024; Stechly et al. 2024). Du et al. (2024) report that multi-agent debate raised accuracy above single-agent
reflection, rising with up to four rounds, at several times the calls. But see Huang et al. (2024): there, multi-agent
debate did worse than self-consistency with an equal number of responses, so reported multi-agent gains may come from
larger inference budgets. For the reason that explicit staged workflows make
failures attributable to a stage or role, no supporting study was found. MidiGenesis has 20 role profiles, but only 9
run in its AI song flow, and we did not test roles against a single agent (Section 6). <!-- node: C04, C06 -->

### 2.3 Edits, transactions and safety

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
of 20 valid controls were also rejected. It also reports that, with one live model on development tasks, the full
SeraEdit pipeline changed no non-target content but erroneously refused 34 of 110 tasks. These numbers are from the
R1 manuscript and have not been checked against the version of record. SeraEdit therefore measures the trade-off between protection and completion. We
have no false-refusal or completion measure (Section 8). SeraEdit's protected scopes are declared per patch; we found no
persistent lock state in its code. Like X4, its stale check has no stale-but-non-conflicting case. StruSpec's repair
loop has a related guard: a repair is accepted only if every previously satisfied obligation stays satisfied.

### 2.4 Objective evaluation

Most systems report listening tests or expert ratings: ComposerX, ByteComposer, MuseCoco, ChatMusician, Text2Score,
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
<!-- node: C13 (open) --> SeraEdit reports constructed-error
detection, false refusals and a same-reviewer task review. IteraSong reports functional task success and no perceptual
evaluation. Okuda and Jo give a qualitative performance report. WeaveMuse and MusicAgent report no evaluation.

### 2.5 Local models and availability

WeaveMuse runs local quantized models. ChatMusician is an open 7B model. ByteComposer uses a LLaMA2-70B variant.
Text2Score tests open-weight planners. Decomposer fine-tunes open Qwen3 models. SeraEdit states that local processing
supports offline use, with optional remote models; no local LLM is described. M6(GPT)3, MusicAgent, StruSpec and Okuda
and Jo use hosted models. Most systems release code, though several repositories have no licence file. MidiGenesis is
offline by default, can use a local Qwen model through LM Studio on the loopback interface, and is MIT-licensed.

### 2.6 Works considered but not compared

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
above, is narrow: a general-purpose LLM is the intended author of a typed, validated plan whose notes come from
seeded engines that the LLM does not control note by note, and the realisation can be replayed. We have not yet
compared MGL with specific pre-LLM composition languages; that comparison needs a verified reading of those works.

### 2.7 Summary

Table 1 condenses the comparison. "Level of the LLM output" is *notation* (the LLM writes every note), *pattern code*
(a music-language program whose expressions denote the notes), *plan* (parameters or directives; an engine writes notes
the LLM did not write), *edits* or *tool calls*. "Who writes the notes" separates deterministic transcription or
interpretation of the LLM's text from a generative engine that adds notes. The third column records whether that
generative step is seeded and whether a replay test is reported; for notation and pattern code the conversion is
deterministic by construction ("n/a").

**Table 1.** Closest-work comparison (from our novelty matrix, where the evidence locations are given).

| System | Level of the LLM output | Who writes the notes | Seeded; replay tested | Roles | Tool use | Edit transactions / locks | Evaluation | Local model |
|---|---|---|---|---|---|---|---|---|
| MidiGenesis | Plan in a typed language (MGL), may carry explicit theme notes; a direct-notes path also exists | Non-neural seeded engines | Seeded; byte-identical replay tested on research-authored MGL only (X1) | 20 profiles, 9 run | Curated propose-only per role; MCP | Revisions, persistent locks, stale refusal (design). Tested: CLI refusal of stale-token, lock-flag and invalid whole-score edits, one principal, no AI actor, no false-refusal measure (X4) | Objective only; no listening | Optional (Qwen via LM Studio) |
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

---

## 3. System

This section describes only what exists in the code at the pinned commit (`6e97dd06`). We use five status words:
- **implemented:** code exists and was read;
- **tested-repo:** a named repository test exists; this paper did not re-run the suite;
- **tested-X*n*:** measured in this paper's experiment X*n*;
- **observed:** seen in exploratory provider logs, not confirmatory;
- **planned:** does not exist in the product.

Behaviour that changed on the main branch after the pin is not described here; Appendix A lists each change with
its effect on our results (none).

The last full repository gate at a known commit ran on `10d1e791`, the parent of the pin, with a clean tree: the
Release suite passed 1,059 of 1,059 tests and the core-only suite passed 468 of 468. The pin is the record commit
that follows that gate. The strategy, genre-preset and MGL-construct counts in this section were taken from the pinned
Release binary (`midigenesis.exe`, sha256 `d5590d71...`; commands `strategies`, `presets` and `mgl coverage`) and equal
the earlier inventory values. The pinned build has no command that lists metrics, mutation operators, crossover
kinds, arrangement templates or MCP tools, and the paper build tree contains no MCP server executable. Those counts
come from the baseline inventory (MCP `metrics.catalog` and `tools/list` over stdio, and `midigenesis_mcp
--print-catalog`), taken on a main-checkout Release binary with uncommitted engineering edits, and are marked as such
below (Section 8).

### 3.1 Architecture overview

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

### 3.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5)

MGL describes sections, arrangement, harmony and metre timelines, named themes and motifs, engine choices with
parameters, patches and explicit notes. The pinned build lists 126 constructs (`mgl coverage`). Of these, 101 change
the compiled notes, 9 are validated only, and 16 are recorded only. The first figure is generous by at least one:
`section.tension` is counted as compiled because it is stored on the section and measured by a metric
(`tension.curve_correlation`), but no engine reads it, so it changes no notes. Recorded constructs, such as energy
ramps, variation, development and voicing, are kept in the plan but do not change notes; cadence goals are only
validated against a harmony's last two chords. In the pinned build the written grammar contract (MG-149) named 32 of
the 53 lexer keywords, so there was no single written grammar of the accepted language. A validator checks
semantics, and the compiler takes a seed. A decompiler turns a project back into MGL. Material the plan cannot carry
is written as explicit notes, and the decompiler reports it; same-pitch overlapping notes are dropped with a counted
warning (Section 5.5). The repository has 78 MGL-named tests.

The layer exists to give the generator explicit, checkable targets and to expose malformed model output to a
validator (Lu et al. 2023; Yuan et al. 2024). The comparisons with direct LLM note writing are three preprints whose
mechanisms are not isolated: MuseCoco on 21 unmatched prompts (Lu et al. 2023), a twelve-tone plan-and-verify
harness on 40 briefs (Dai et al. 2026) and Text2Score (Section 2.1). <!-- node: C01 --> We do not test whether
LLM-written MGL is better than LLM-written notes. Appendix C.1 gives the fuller rationale and its counterevidence.
<!-- node: C01, C02, C15, C17 -->

### 3.3 Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators. The pinned catalog lists 292 strategies (`strategies`) and 52 genre profiles
(`presets`). The baseline inventory (unpinned binary, see above) also lists 66 mutation operators, 5 crossover kinds
and 108 arrangement templates. Strategies expose typed parameters with declared ranges. An exploratory lab sweep found
that 5 of 7 lead engines largely ignore the chord under each note, and that fractional values for integer parameters
are truncated without warning; the same truncation shaped X3 (Section 5.3). Genre tempo ranges were handled
inconsistently: generation treats them as soft, the genre specialist checks tempo against the preset range with a
0.01 BPM tolerance and proposes a clamp, and the AI layer warns only beyond ±10%. The engines need no model training. Rules
encode known constraints, so written constraints hold by construction, at the cost of encoding them by hand
(Fernández and Vico 2013; Herremans et al. 2017). Appendix C.2 summarises the evidence on parameter control.
<!-- node: C03 --> Section 5.3 shows how far parameter control holds for two of our parameters.

### 3.4 Provider layer (implemented, tested-repo, observed)

A provider-neutral factory serves Claude through its official API and a local Qwen model through LM Studio on the
loopback interface. The logs we cite used one model version each: `claude-opus-5-5` and `qwen/qwen3.8-27b`. The Claude
connect step selects the newest Opus model available to the key, so versions are recorded, not pinned, and no check
compares the requested with the served model.
The layer is designed to enforce the following project requirements:
- an offline default, with no outbound connection until the person accepts;
- recorded consent for cloud use;
- a host allowlist;
- minimized payloads and redacted logs;
- budget reservation with a worst-case preflight before each request, and hard caps;
- no automatic resend of a request whose outcome is uncertain;
- no silent switch between remote providers.

These parts are tested in the repository. Request redaction covered the system text, turn text and tool descriptions
but not the content of tool results, so track names, which the prompt withholds by default, reached the provider
through the `song.summary` and `song.notes` tool results. Nothing checks that the local server binds to loopback. On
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
prompt or reply text; redacted text is kept only with opt-in transcripts. With transcripts, `ReplayProvider`
(`src/ai/audit.cpp`) feeds the recorded answers back offline and stops with `replay.diverged` when a request's hash
differs from the recorded one (commit 29120a86, before the pin). Capability checks use the capabilities each
provider declares and the per-model parameters from the provider's model list and a documented capability table
(`src/ai/provider.cpp:184-187`, `src/ai/claude_connect.cpp:175`, `src/ai/model_parameters.cpp:94-123`); no empirical
capability probe is shipped. There is no traffic capture, so we claim no privacy guarantee. The provider layer is
design rationale, not an evaluated result; no study we found evaluates such a layer. Appendix C.3 gives one reason per
mechanism. <!-- node: C10, C11, C12 -->

### 3.5 Roles and tools (implemented, tested-repo, observed)

There are 20 role profiles. The coordinator's runnable list has 9 of them, so the melody, bass, rhythm, percussion,
orchestrator, counterpoint, expression, form and genre specialists never run in the AI song flow. Each role gets a
curated subset of at most 20 strict tools from the MCP registry. The tools only read, analyze or propose. Tool
changes are staged as proposals. No role gets shell, network, file or code tools. In the baseline inventory
(unpinned binary) the MCP server listed 70 tool contracts (65 distinct operations and 5 variants); the README states
69. The paper build tree has no MCP server executable, so this count was not re-taken on the pinned build and the
discrepancy is unresolved. In exploratory logs, tool use ranged from 0 to 520 calls depending on settings (Section 5.9).

### 3.6 Song workspace (implemented, tested-repo, tested-X4)

The workspace holds the score with persistent revisions and branches. Commits are atomic and validated. A commit
that names an older base revision is refused (`ws.service.stale`). A commit that changes a locked track is refused
(`ws.service.locked`). The workspace command line returns exit code 7 for these refusals. An edit through
`change.commit` supplies a whole replacement score; there is no operation that names a track or note by reference.
Section locks guarded only section metadata at commit, so a whole-score edit to a locked section's notes passed; X4
did not test section locks. The workspace also has a request journal, periodic checkpoints, startup recovery and
portable archives. These are covered by 13 recovery and archive tests in the repository, but not by experiments in
this paper. The design reasons come, by analogy, from transaction, recovery and groupware work, where these
mechanisms are standard: commit-time validation detects proposals invalidated by intervening commits, but only at
the granularity of what is checked (Kung and Robinson 1981; Berenson et al. 1995). Appendix C.4 gives the fuller
rationale. No experiment here tests recovery, restoration, branching or transfer. <!-- node: C07, C09 -->

### 3.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

The metric registry lists 110 metrics with directions and validity tooling (baseline inventory, unpinned binary; the
pinned CLI has no metric-listing command). The command line `analyze` of the pinned build reports 39 of them
(Section 4.5). A ranking module provides non-dominated sorting and crowding distance; inside a front it orders
candidates by the weighted preference score first and uses crowding distance only to break ties, and it then keeps a
small diversity archive (up to five candidates at least 0.05 apart in root-mean-square objective distance;
`src/analysis/ranking.cpp:142-157`). A candidate with an unknown objective is incomparable for dominance, so it stays
in the first front, and is ordered by a score averaged over its known objectives only. Other components handle
unknown values differently: the composite excludes them and rescales, and the diversity search imputes 0.5
(`src/evolution/diversity_search.cpp:187`); the claims-versus-code audit (Section 5.10), read on the main branch,
counts four different rules. The discovery lab's shortlist skips semantic near-duplicates in rank order; MCP
`evolve.search` does not use the archive and evaluates at most 64 candidates (population at most 16, at most 8
generations). The command-line `campaign`, by contrast, evolves on the composite score alone
(`src/evolution/campaign.cpp:160`), so this ranking rule does not cover it. This is not NSGA-II crowded-comparison
selection: crowding does not keep diversity in the order itself. <!-- node: C14 --> A composite score is also
reported; it is a fixed weighted sum over the analyzer's metrics, with a weight profile chosen by the project's genre
preset. Two analyzer limits matter for interpretation: the analyzer reads only the first lead track, and the theme
recurrence metric reads 0 for MGL songs because their themes are not tagged. Metrics capture selected constructs
only (Yang and Lerch 2020; Lerch et al. 2025), so we treat all metrics as diagnostics, not as quality measures: each
needs a matched reference and can be exploited under strong optimisation, and agreement with listeners at the level of
systems would not license judging the individual candidates that MidiGenesis ranks. <!-- node: C13 (open) -->

### 3.8 Reproduction and export (implemented, tested-repo, observed, tested-X1)

An export bundle can be replayed with `reproduce`. During the baseline inventory, `generate --preset
progressive_trance --seed 2026` matched the README's stated result exactly (160 bars, 7 tracks, 6,970 notes), and
`reproduce` reported identical canonical MIDI. MusicXML 4.0 export exists; it drops percussion tracks and says so, but, without listing them, it also drops tempo changes after the
first tick, key changes and duplicate pitches and unifies the durations within one chord to the longest, and MIDI export
rewrites same-pitch overlaps without a count. We therefore claim neither deterministic nor lossless roundtrip through
these formats. <!-- node: C08 -->

### 3.9 Not implemented

The pinned build has no album, setlist or collection layer (for later changes see Appendix A). There is no
command-line entry point to the originality screening and diversity fingerprints, which exist in the core.

**Table 2.** Status summary (pinned build).

| Component | Status |
|---|---|
| MGL validate and seeded compile | implemented, tested-repo, tested-X1 |
| Decompile and roundtrip | implemented, tested-repo, tested-X5 |
| Engines (292 strategies) and parameters | implemented, tested-X1, tested-X3 |
| LLM-written MGL plans | observed (MG-286, MG-375, MG-607, P1a) |
| Direct-notes path (8-bar windows) | implemented, observed |
| 20 role profiles (9 run) | implemented, tested-repo; roles vs generalist blocked |
| Curated propose-only role tools and MCP server | implemented, tested-repo, observed |
| Workspace revisions, locks, stale refusal | implemented, tested-repo, tested-X4 |
| Crash recovery, archives, checkpoints | implemented, tested-repo |
| Network policy, consent, offline default | implemented, tested-repo; no traffic capture |
| Budget reservation and caps | implemented, tested-repo, observed |
| 110 metrics and validity tooling | implemented, tested-repo, tested-X6 (39 reachable by CLI) |
| Pareto ranking | implemented, tested-repo, tested-X7 |
| Originality screening | implemented, tested-repo; no CLI entry point |
| Album layer | not in the pinned build (Appendix A) |

---

## 4. Method

### 4.1 Analysis plan committed before the runs

The analysis plan (`preregistration.json`) is internal and written by the same team; we do not call it a
preregistration in the registry sense, and "preregistered" below means only "fixed in that plan". It was committed to the repository at
d45e6eb6 (2026-12-03 04:36 UTC), 11 minutes before the first logged run (04:47 UTC), and was not lodged with any
third-party registry. It fixes the experiments, units, endpoints, tests, multiple-comparison policy, interval methods
and missing-data rules. It does not name the X4 fault types or their order; the X4 harness (`exp/x4_run.py`) that
fixes them was committed after the X4 run. The rule on tuning is strict: no brief, seed, parameter level or threshold
may change after the first run. Every departure is recorded in an append-only deviations file with its reason and
timing (Section 4.5). Analyses added after the adversarial review are labelled post hoc and exploratory.

### 4.2 Source, build and environment

The source was pinned at commit `6e97dd06f563ef370748d0d44026196355d76552`. The paper worktree carried only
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

### 4.3 Briefs and fixtures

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
the manifest. They were written in earlier lab studies by the research session (the EP pilot plans by Claude Code),
not by the product's in-app provider.

In X1 and X2, `generate --prompt` reads the prose with the product's **offline** parser. No language model is
involved. The experiments therefore test the deterministic path, not LLM planning.

### 4.4 Units and statistics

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

### 4.5 Deviations

The deviations file has 21 entries. Entries 1-7 were written during the runs; entries 8-16 were added after the
adversarial review and disclose departures the first draft had missed; entries 17-21 were added later the same day.
None changes a preregistered result. In summary:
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
   return codes were not checked; the 360 logged runs of the same commands all exited 0.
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
    to be re-run with the key. No experiment is affected.
20. **Two cached full-text files re-rendered by Europe PMC** (version change, content unchanged); hashes updated, no
    verdict changed.
21. **Latency wording narrowed:** the pinned build's product audit records no latency, but the validation tool's
    developer wire log does (Section 3.4). No result uses latency.

### 4.6 Execution

The X1, X2, X3 and X5-X7 runs issued 1,096 logged commands (336 for X1/X2, 144 for X3 and 616 for X5-X7). All exited
with code 0. Each logged command records its arguments and wall time; total logged wall time was about 27 seconds
(26.8 s, so about 25 ms per command). In addition, X5-X7 ran each of its 360 `analyze` commands a second time,
unlogged, to capture full output (deviation 9). X4 was scripted through the shipped `midigenesis_ws command`
interface; its 2,387 logged requests (including setup, export and validation) took 132 seconds in total. The post hoc
analyses (Sections 5.2, 5.3, 5.5 and 5.7) read the saved outputs; two of them also re-ran the pinned binary offline
(`mgl decompile` on the 44 X5 inputs, and `preview` level maps for X3).

---

## 5. Results

All preregistered numbers in this section come from the run outputs listed in the artifact manifest. Post hoc,
exploratory numbers come from `exp/posthoc_*.py` and their outputs in `out/paper-exp/run1/posthoc/`, which are not
in the manifest. Metrics are diagnostics. None
of these results says anything about how the music sounds.

### 5.1 X1: Determinism (RQ20, RQ01, RQ03)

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
hosted LLMs varied across runs even at temperature 0 (Atil et al. 2024, accuracy by up to 15% over 10 runs; Ouyang et
al. 2025, no equal test outputs for 48% to 76% of code tasks over five requests), so LLM results are recorded, not
reproducible (by default as hashes and the musical result; prompt and reply text only with opt-in transcripts,
Section 3.4). Repetition on one machine is not replication, robustness or correctness. <!-- node: C20 -->

### 5.2 X2: Brief-constraint adherence, prose vs structured (RQ01, RQ17; offline path)

**Table 3.** X2 constraint satisfaction.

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
not estimated from the notes (Section 7.1). In the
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
attributes; different on the unscored genre". <!-- node: C01, C17 -->

X2 does not show adherence for free-form prose or for LLM-written plans. Separately, and only as an exploratory
observation on a different evidence class, the P1a pilot (Section 5.9) found a brief attribute lost in the LLM plan
path: a default `Tempo: 120 BPM` line overrode the tempo stated in the prose. That defect was fixed after the pin
(Appendix A).

### 5.3 X3: Parameter control (RQ16, RQ03)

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
and timing carry performance variation (Gillick et al. 2019; Cancino-Chacón et al. 2018; Oore et al. 2020), so this
dimension is left uncontrolled by `energy`. A monotone response, where it exists, is not evidence that the change is
musically useful: in a deterministic engine, explicit parameters make attributes settable and measurable by
construction, and the targets they meet are style- and tempo-relative ranges set by hand. <!-- node: C03, C16 -->

### 5.4 X4: Transactional edit safety (RQ07)

X4 used 8 workspaces (briefs B01-B08, prose arm, seed 1) and 10 cases per class per workspace, in a fixed order:
controls, then stale, then invalid, then locked. Every edit in every class was the same velocity change to one note,
so the classes differ only in their fault. Every commit came from one command-line principal; no AI actor and no
actor or permission distinction was exercised.

**Table 4.** X4 results.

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
tested. <!-- node: C07 -->

### 5.5 X5: Roundtrip compile → decompile → compile (RQ08)

The main X5 finding is an engine defect that the roundtrip exposed. The engines emit same-pitch overlapping notes on
one track, which MIDI cannot represent. They did so in 22 of the 24 generated projects: 2,505 of their 57,529
canonical note events (4.4%), from 24 to 302 events per affected piece (median over all 24 projects 84.5; 1.8-6.2% of
an affected piece's events). MIDI export rewrites these overlaps without a count (Section 3.8), and the decompiler
drops them with a counted warning. A breakdown by engine was not computed. The MGL fixtures are a weaker test: their
roundtrip mostly exercises explicit-note serialisation (below), so their 19 of 20 says little about the engines.

**Table 5.** X5 results.

| Material | Identical canonical note events | Preserved fraction (median; minimum) |
|---|---|---|
| MGL-authored fixtures (serialisation only) | 19 of 20 | 1.0; 0.993 |
| Projects made by `generate` | 2 of 24 | 0.954; 0.938 |
| All | 21 of 44 (Wilson 0.34-0.62) | |

**What is lost** (post hoc, `exp/posthoc_x5_losses.py`; deviation 14). Across the 23 non-identical roundtrips, 2,521
note events were lost and none were added. All 2,521 lost events overlap another note of the same pitch on the same
track: the decompiler drops same-pitch overlapping notes, which MIDI cannot represent. In `02_long_watch` this is 16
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
roundtrips. <!-- node: C08 -->

### 5.6 X6: Metric behaviour under predeclared perturbations (RQ13)

X6 replicates the tests of the earlier MG-287 study on new material: the 24 prose-arm pieces at seed 1. The
perturbations were tempo ×1.3, velocity ×0.82, transposition +5 semitones, and a within-track pitch shuffle (seed
20261203). A metric passes invariance if at least 90% of pieces change by at most 0.05. It passes known groups if at
least 70% of pieces are lower after the shuffle, with Wilcoxon p ≤ 0.05 (Holm over metrics) and r < 0.

**Table 6.** X6 results.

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

These are construct checks only. No metric here is a quality measure. <!-- node: C13 (open), C15 -->

### 5.7 X7: Pareto vs a single score (RQ14)

For each brief, the pool was 10 prose-arm generations (seeds 1-10), scored on five objectives: chord-tone ratio,
motif recurrence, groove consistency, role separation, and the negative of register collisions.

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
returns a set of trade-off alternatives where a weighted sum returns one point per weighting (Akhter et al. 2024;
Freitas and Guimaraes 2011), and musically relevant objectives can conflict (Freitas and Guimaraes 2011; Jaques et al.
2017), though here the correlations were small. Nondominated selection with diversity maintenance can retain
trade-offs that one fixed weighted sum discards only when a few objectives genuinely conflict and the pool is large
enough to populate the front; X7 missed that condition (nearly unrelated objectives, pools of 10, composite weights
never varied), so it shows nothing that a few weightings would miss. X7 does not show that Pareto search finds better
music. <!-- node: C14 --> Because most
candidates are non-dominated, Pareto filtering is also of limited use on pools this small, consistent with Allmendinger
et al. (2022), where the share of non-dominated solutions grows quickly with the number of objectives.

### 5.8 Earlier negative results

Two earlier computational studies in the repository ran under their own protocols, not under this paper's
analysis plan. We report them because they are negative, and negative findings delimit hypotheses (Dacrema et al.
2019; Melis et al. 2018; Musgrave et al. 2020).

**MG-286 offline benchmark (tuning set, 0 USD).** Arm A1 (MGL with algorithmic critique) was compared with arm A0
(the earlier procedural generator) on the primary objective O3 (`longform.energy_arc_fit`). The mean difference was
-0.152 with r = -0.920, and the Holm-corrected test rejected the null. The direction was **opposite to the
preregistered hypothesis H2**. Removing critique (A2 vs A1) gave an O3 difference not distinguishable from zero.
Objectives O1 and O2 were unknown for the MGL arms because they had no chord map. The sealed holdout evaluation of
that protocol was never run. The critique fitness of arm A1 includes two metrics that MG-287 later found gameable
(leap recovery and accent alignment), so this result is also partly circular. No experiment in this paper tests
revision. The literature supports bounded revision only with a sound deterministic check the reviser cannot edit, with
gains that depend on the model and with resampling as a competitive baseline; the product's reviser instead reseeds a
window against the window's distance from the song's own median (`src/orchestration/revision_specialist.cpp:192-214`,
`src/analysis/localization.cpp:136-147`), the default studio session runs one pass, and the multi-round loop runs only
in tests. This is the pinned build's behaviour; a later documentation-only change is listed in Appendix A. <!-- node: C06 --> <!-- verified at pin 6e97dd06 (RP-002 T060f): coordinator.cpp:629-646 calls proposeRevisions once per session; DurableCritiqueLoop::run is called only from full_song_workflow.cpp:431, and runFullSongWorkflow only from tests (full_song_check, test_composer_journey, tests/tools/real_validation.cpp:1446); revision_specialist.cpp and localization.cpp identical to origin/main -->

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
optimization pressure, a proxy can rise while the target falls (Gao et al. 2023; Jaques et al. 2017); MG-287 applied
only weak pressure (40 random single-metric mutations), so it shows that two metrics can be inflated, not that
optimizing them harms anything. The product's evolutionary search, however, iterates selection on such metrics, so
exploitation remains a live risk there. The unknown
values above change how the remaining results can be read (Agarwal et al. 2021; Sterne et al. 2009).
<!-- node: C13 (open) -->

### 5.9 Exploratory provider observations: a catalogue of failure modes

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
   channels; the MG-286 real arms had failed plans in three of four cells.
2. **Brief attributes lost between brief and plan.** In P1a, the plan prompt added a default `Tempo: 120 BPM` line
   when no structured tempo was given, and the model followed it over the tempo stated in the prose, so neither
   accepted local-model song used the briefed tempo. In MG-607, one song had 20 bars for a 60-second brief.
3. **Output cut off by reasoning.** Most local-model failures in MG-375 were output cut off by reasoning; reasoning
   was 94% of output tokens in the P1a local arm and 7,524 of 8,208 in the MG-607 local run.
4. **Tool use depends on settings.** Role tool calls ranged from 0 (Claude at effort low in MG-375; the local model in
   P1a and MG-607) to 520 in one MG-375 run, and in that run cost rose with tool use.
5. **A misleading diagnosis tool.** An exploratory MCP trial found the diagnosis tool misleading on 2 of 4 songs.

Tool observations can ground a model's reasoning in computed facts and reduce hallucinated claims, but this was
shown for search, calculators and interpreters, not for note inspection (Yao et al. 2023; Gou et al. 2024; Schick et
al. 2023). Musical diagnoses are untested, and validators err in both directions. Recorded action-observation traces
let failures like these be classified coarsely by inspection, although automated attribution to a specific step is
still unreliable (Cemri et al. 2025; Zhang et al. 2025). None of this tests whether tools help. <!-- node: C05 -->

### 5.10 Claims-versus-code audit

After the first draft, the paper's statements were read against the code, as a check of the paper rather than of the
product. **Method.** A separate planning session listed every place where a statement in the manuscript, an
argument node or the analysis plan rested on design text, documentation or node wording, and re-read the cited code
on the main branch of the day (inventory and re-reads at commits 089194fa to 85739b61); the research lead added items
from the literature review rounds and from its own code checks. Each item names the statement, the code locations
and the fix. The list is kept with the round-6 planning documents (`paper-code-mismatches.md`).

**Result.** The audit found 23 items; three extend earlier ones, so 20 distinct issues:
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
work not yet gated is cited, and no sentence depends on it. Engineering has since fixed 12 items on
the main branch (two of them in part), 8 by a change of behaviour and 4 in documentation or field listings only
(Appendix A); 11 remain open in the code. No item changed an X1-X7 number: the experiments ran on the pinned build, and no X number depends on a
corrected statement. The audit is itself a finding about method. In a system paper whose components were first
described from design documents, 23 statements needed correction or scoping once the code was read, which is why
Section 3 labels every component with what was read, tested in the repository, tested here, or only observed.

---

## 6. Blocked and deferred arms

The analysis plan lists eight arms that this paper could not run. Five need provider calls or a product feature.
Three are deferred.

**Table 7.** Blocked and deferred arms.

| Arm | Status | What is needed to run it |
|---|---|---|
| RQ01: direct-notation LLM vs MGL plus engines vs engines only | Blocked (provider) | An owner-approved provider cap; matched briefs, model versions, token budgets and repair turns per arm; the existing direct-notes path (8-bar windows) as the comparison arm; brief adherence scored as in X2 but on free-form prose |
| RQ04: role agents vs a single generalist | Blocked (provider) | A cap; a budget-matched single agent following the same role partition, and uncoordinated-role baselines (published role gains were not budget-matched: Deng et al. 2024; Qian et al. 2024); ideally the coordinator running more than 9 of the 20 roles <!-- node: C04 --> |
| RQ05: LLM tool-grounded diagnosis | Blocked (provider) | A cap; offline seeded faults (constructible now); three arms: no tools, precomputed facts, tool calls; scoring of supported vs unsupported diagnoses |
| RQ11: matched Claude vs Qwen | Blocked (provider and LM Studio time) | A cap and local compute time; pinned model versions (the connect step currently selects the newest Opus, so a pin option or a served-model check is needed); one prompt contract with multiple prompt variants (Liang et al. 2023; Biderman et al. 2024); several runs per cell; results compare stated configurations (model, precision, runtime, hardware), not local against hosted execution, which needs the same open weights run both ways <!-- node: C11 --> |
| RQ18: album-level shared plan | Not run | The pinned build had no album layer; one has since been merged on the main branch (Appendix A), so the offline arms (shared bible vs independent songs vs shuffled order) can run at 0 USD, off the pinned build. In that layer the album palette and harmonic signature are stored but never checked, and there is one fixed arc template, so the order profile is not user-chosen; a provider cap is needed only for an LLM-planned shared-plan arm; such arms could check album-level constraints, not perceived coherence, heard links or diversity <!-- node: C18 --> |
| RQ09: persistence under crash injection | Deferred | A paper harness for crash injection and archive roundtrip beyond the existing repository tests, which we cite as tests, not as paper experiments |
| RQ10: network boundary | Deferred | A traffic-capture setup around the command line and MCP server, with canary payloads; even then, no privacy guarantee |
| RQ19: originality screening error rates | Deferred | A command-line or harness entry point to the core screening (a product change), synthetic positive and negative controls, and lawful reference material; even then, the screen sees only user-chosen references <!-- node: C19 --> |

In the existing logs, any comparison across these arms is confounded by model, settings, prompt version and run
count. We therefore report them only as exploratory observations (Section 5.9).

---

## 7. Threats to validity

### 7.1 Construct validity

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
  practice. <!-- node: C15, C13 (open) --> No reference group from outside the system was tested (for example a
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

### 7.2 Internal validity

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

### 7.3 External validity

- **One machine, one build, one compiler** (MSVC 19.51, recovered post hoc; deviation 18). X1 says nothing about other platforms; missing dependencies and
  environment drift are measured leading causes of failed re-execution (Trisovic et al. 2022; Samuel and Mietchen
  2024).
- **Offline path only.** No X experiment involved a language model. The LLM-planning part of the architecture is
  covered only by exploratory logs.
- **Material.** The briefs sample 24 of 52 presets with template prose, but 19 of the 24 seed-1 prose projects used
  for X4-X7 are `progressive_trance`. The MGL fixtures were written by one research session. Neither set represents
  real users' requests.
- **Small pools.** X7 used 10 candidates per brief.

### 7.4 Conclusion validity

- Several endpoints are descriptive with Wilson intervals and no test, as preregistered.
- X3 has only 6 strategies per parameter, so its Wilson intervals are wide (0.61-1.00). Its ρ ≥ 0.8 endpoint ignores
  magnitude: one drum strategy passes with a 2% change.
- X7's within-brief correlations rest on 10 candidates each (standard error about 0.33 per coefficient).
- Exploratory provider runs have one run per cell and cannot support inference.

---

## 8. Limitations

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
   specialization (C04), the in-domain comparisons found are mixed and unmatched, and the one single-agent comparison
   favours the single agent on an automatic aesthetics predictor (Xing, Plaat and van Stein 2025); no
   supporting study was found for the reason that staged workflows make failures attributable to a stage or role.
   <!-- node: C04, C07, C09, C10, C11 -->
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

---

## 9. Claims this paper does not make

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
  the request. <!-- node: C01 -->
- **Not that roles help.** RQ04 is blocked, only 9 of 20 roles run, and the in-domain contrary result (CoComposer's
  Table 2) stands. <!-- node: C04 -->
- **Not "first" anything:** not the first MCP music system (IteraSong and DAWZY predate us); not the first
  transactional, stale-checked or scope-protected music editing (SeraEdit, IteraSong); not the first design in which
  an LLM plans and a generator writes the notes, including non-neural generators (M6(GPT)3, ByteComposer, Text2Score);
  not the first in which an LLM writes music-language code that is rendered deterministically (StruSpec, Decomposer,
  Okuda and Jo); not the first local-model music agent (WeaveMuse); and not the first open multitrack LLM composer.
  Our statements are limited to the sixteen works in Section 2, and are worded "not found among the sixteen systems
  examined".
- **Not that tools improve outcomes.** Tool use ranged from 0 to 520 calls with settings, LLM tool-grounded diagnosis
  is blocked, and the diagnosis tool misled on 2 of 4 songs in an exploratory trial. <!-- node: C05 -->
- **Not that metrics measure quality.** X6 and MG-287 are construct checks with failures. X7 shows that most
  candidates are non-dominated, not that Pareto selection picks better pieces, and not that the composite discards
  trade-offs more than a random ranking would. <!-- node: C13 (open), C14 -->
- **Not cross-machine or LLM-level determinism.** X1 covers one build, one machine and fixed inputs. <!-- node: C20 -->
- **Not a privacy guarantee.** There is no traffic capture; RQ10 is deferred. <!-- node: C10 -->
- **Not edit safety beyond X4,** and not safety for AI-proposed edits. X4 covered single-process, sequential
  command-line edits from one principal, with the lock carried as a flag in the submitted score and no false-refusal
  measure. Persistent locks across actors are design only. <!-- node: C07 -->
- **Not that the plan/engine separation causes any result.** No ablation tested it.
- **Not originality or legal non-infringement.** Similarity measures can flag near-literal overlap with stated
  references (Yin et al. 2022;
  Malandrino et al. 2022), at an error rate we did not measure; but see Velardo et al. (2016): melodic similarity has
  no agreed definition or shared ground truth, so a flag is not proof of copying. Screening exists in the core but
  was not tested here. Neither provenance records nor such a screen trace material a language model imports from its
  training data, and reference and licence labels are user declarations checked only for form. The app version is
  stored per workspace, not per revision. <!-- node: C19 -->

---

## 10. Conclusion

MidiGenesis is designed so that a language model writes a typed plan, seeded engines write the notes, and every
change goes through one revisioned workspace. This paper tested the deterministic substrate of that design, offline,
at one pinned build on one machine, with no language model. On that path, X1 found byte-identical reproduction for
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
archiving a complete environment addresses a leading cause of
failed re-execution, though not data, path or nondeterminism failures (Trisovic et al. 2022; Pimentel et al. 2021),
and available code, documented settings and recorded derivation trails make it possible for reviewers to inspect how
results were produced, which does not mean that they do (Pineau et al. 2021; Raji et al. 2020). LLM results remain
recorded, not reproducible. <!-- node: C20 -->

### Future work

1. Run the blocked provider arms (RQ01, RQ04, RQ05, RQ11) under an approved cap, with matched budgets, several runs
   per cell and pinned model versions.
2. Replace template briefs with paraphrased and free-form briefs, scoring sections and requested chords as well.
3. Add an in-process metric harness so all 110 metrics, including gap fill, can be measured; fix the interval-entropy
   direction (and accent alignment's assignment) in future preregistrations.
4. Extend X4 to concurrent writers, crash injection, the MCP and studio paths, and a false-refusal measure on
   realistic valid edits; add stale-but-non-conflicting edits, a commit that clears a lock and edits at once, a
   `lock_change` from a non-person actor, valid edits to unlocked tracks while others are locked, a randomised class
   order, and an AI actor.
5. Re-run X3 at the declared integer levels as a confirmatory test, and report response magnitude, not only ρ.
6. Complete X5 with the MIDI export and re-import roundtrip, tempo and metre map comparisons, and categorised
   decompiler messages.
7. Add a null-perturbation control and graded degradations to X6, and environment perturbations (working directory,
   environment, thread count, second machine) to X1.
8. Run the deferred tests: traffic capture (RQ10), crash injection and archive roundtrip (RQ09), and originality
   screening error rates (RQ19).
9. Repeat X1 across machines and compilers.
10. Check the cited SeraEdit sections and numbers against the SoftwareX version of record, and the M6(GPT)3 plan
    schema and evaluation against its IEEE ICMEW version, once those are reachable; measure false refusals as SeraEdit
    does.

---

## Artifact availability

Source, scripts, briefs, preregistration, deviations, manifest and run logs: [repository URL withheld for review],
pinned commit `6e97dd06`. Run outputs are stored outside version control and identified by the hashes in
`artifact-manifest.json`. The repository is MIT-licensed. The release tag is on hold.

## Statement on AI assistance

[To be written by the authors to the target venue's policy.]

## Appendix A. Changes after the pinned build

Every experiment ran on the pinned build `6e97dd06`, which Section 3 describes. The rows below record behaviour and
documentation that changed on the main branch afterwards (all on 2026-12-03), from the claims-versus-code audit
(Section 5.10; item numbers refer to its list). None of them changes an X1-X7 number.

**Table A1.** Changes after the pinned build.

| Audit item | Pinned behaviour (described in the paper) | Change on main | Effect on our results |
|---|---|---|---|
| 9, 21: tool-result redaction | Tool results were not redacted; withheld track names reached the provider through `song.summary` and `song.notes` (Section 3.4) | 926478c7: `sanitizeRequest` redacts and caps tool results and replaces withheld track names with "<role> <n>" aliases in system text, turns, tool results and earlier tool inputs; the real names are restored in the reply. The loopback-bind check is still absent | None: no experiment used a provider |
| 18 (and 4): per-call records | The product audit held no latency; only the developer wire log recorded wall time and the provider's stop reason (Section 3.4) | 71c309d2: audit format 2 records `latency_ms` and `stop_reason_raw`; the default and opt-in transcript fields are listed in code and in `docs/guides/privacy-security.md`, checked by `docs.audit_fields` | None: no result uses latency |
| 7, 20: section locks | Section locks guarded only section metadata at commit; a whole-score edit to a locked section's notes passed (Section 3.6) | 01326a11: a commit that changes notes, controller events or chords inside a locked section's bars on any track is refused (`ws.service.locked`, exit 7) | None: X4 did not test section locks |
| 23: written grammar | The MG-149 grammar contract named 32 of 53 lexer keywords (Section 3.2) | 26fa60e6: `docs/mgl/grammar.md` documents all 53 keywords, checked by `docs.mgl_grammar_complete`; the generated model reference still omits four | None: documentation only |
| 6: ranking order | Score-first order inside a front, crowding only for ties (Section 3.7) | 82c27ea5 (merged a7b6f391): the order and the product caps are documented and exposed as `kRankingOrder`; no behaviour change | None |
| 12: revision loop | Seeded regeneration against the piece's own median; the multi-round loop runs only in tests (Section 5.8) | b17e7f04 (merged a7b6f391): documentation states this; no behaviour change; a product entry point is pending | None |
| 5: genre tempo ranges | Soft in generation; the genre specialist checked tempo with a 0.01 BPM tolerance; the AI layer warned beyond ±10% (Section 3.3) | ebe068d8 (merged a7b6f391): soft everywhere through a shared penalty; the tempo clamp stays an approval-gated proposal | None |
| 11, 22: key estimate | `estimateKey` weighted the chord map's final root by 1.25, and section estimates used the song's final chord (Section 7.1) | 5133b933: a notes-only option (`KeyEvidence::NotesOnly`), used for section estimates and shown by `promptAdherence`, which still scores the declared key; the default keeps the weight; accuracy unmeasured | None: X2 scored the declared key |
| (P1a) plan-prompt tempo | The plan prompt added a default `Tempo: 120 BPM` line when no structured tempo was given (Section 5.9) | 115ed397: when the structured fields are unset, the brief now reads a tempo or metre stated in the prose, so the plan prompt no longer defaults to 120 BPM in that case | None on X1-X7; the P1a Claude arm ran after this fix, the Qwen arm before it |
| 1: album layer | No album, setlist or collection layer (Section 3.9) | MG-629/630, passed at the batch gate on main a3408665: `midigenesis_ws album`; palette and harmonic signature stored but never checked; one fixed arc template | None: RQ18 not run; the layer is not evaluated |

## Appendix B. Exploratory provider-run counts

**Table B1.** Counts behind the failure modes of Section 5.9. Each cell is one configuration, mostly one run; cells
differ in model, settings, prompt version and build, so no row may be compared with another.

| Run | Model and settings | Outcome counts | Tool calls | Cost |
|---|---|---|---|---|
| P1a, 4 briefs | Qwen 3.8-27b, local, before engineering proposal EP-25 | 2 of 4 plans refused after one repair turn; 0 of 2 accepted songs at the briefed tempo (both 120 BPM); both at target length for the tempo used | 0 role tool calls; reasoning 94% of output tokens | 0 USD |
| P1a, 2 briefs | Claude Opus 5.5, effort medium, after EP-25 | 2 of 2 plans accepted on the first attempt, at the briefed tempo and length | 31 and 36 role tool calls | 1.21 USD together |
| MG-286 real arms (one sample per cell, matched subset of tuning prompts) | Claude, direct MGL | 54 accepted, 2 failed | - | part of the total below |
| | Claude, 2 MGL tools | 55 accepted, 0 failed | 86 | |
| | Qwen, direct MGL | 46 accepted, 13 failed | - | 0 USD |
| | Qwen, 2 MGL tools | 28 accepted, 30 failed | not recorded here | 0 USD |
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
direct LLM note writing are three preprints whose mechanisms are not isolated: MuseCoco on 21 unmatched prompts (Lu
et al. 2023), the twelve-tone harness (Dai et al. 2026) and Text2Score (Section 2.1). See also von Rütte et al. (2023)
for fine-grained attribute control without an LLM comparison. For general-purpose LLMs without music training, a
plan's expected advantage lies mainly where direct writing fails structurally: validity, and bar-duration and
bar-count bookkeeping (Section 2.1). A plan-free LLM reads an explicitly requested key and time signature as well.
Checking or verifier training can raise adherence without a plan. The plan's fidelity to the brief is lossy and
unmeasured, and the compiler's advantage over direct writing is untested. <!-- node: C01 --> Direct LLM symbolic
output contains malformed content that a grammar or parse check detects, and typed output exposes such errors to a
validator (Yuan et al. 2024; Poesia et al. 2022; Scholak et al. 2021). But see Tam et al. (2024), where strict output
formats lowered LLM accuracy on reasoning tasks. <!-- node: C01 -->

Hierarchy (sections, named motifs, timelines) is meant to expose form and recurrence. In trained symbolic
generators, hierarchical or cascaded generation conditioned on a whole-song form layer is associated with better
whole-song structure than flat generation; form labels alone, given to a flat generator, did not produce it (Wang et
al. 2024; Zou et al. 2022). The studies are few and unreplicated, use unvalidated structure measures, and none tests
LLM-written form plans. The support is not uniform: in Zou et al. (2022), a generator conditioned on an explicit
structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure, so an explicit structure
layer is not sufficient by itself. Explicitly given themes make their recurrence countable by construction (Shih et
al. 2023; Herremans and Chew 2019); recurrence is not development. In real pop songs, phrase and section boundaries
are marked by cadential harmony and long notes (Dai et al. 2020; Dai et al. 2022). A generator given explicit phrase
positions marks boundaries more often than its ablations, though still less clearly than real songs (Naruse et al.
2022). The same generator did not make phrases with a repeated label alike, so naming a section does not by itself
produce recurrence. Section plans therefore state targets that can be checked outside the generator; whether
LLM-authored plans improve brief adherence or the music is untested. <!-- node: C02, C15, C17 -->

**C.2 Engines.** In small studies, some explicit parameters of training-free procedural generators, such as affect
settings or target tension profiles, shifted output as intended (Herremans and Chew 2019; Wallis et al. 2011; Agres
et al. 2023). Parameters interact, and such checks certify compliance, not quality. Measured gains in text-to-music
adherence mostly come from trained models. A checked or verifier-trained LLM is an alternative to a procedural
realiser, and the two have never been compared. <!-- node: C03 -->

**C.3 Provider layer.** One reason per mechanism. Local processing sends no data to a remote operator (Kleppmann et
al. 2019). Free text sent to an LLM can carry inferable personal information (Staab et al. 2024). Default-deny
destinations block exfiltration paths that LLM-integrated applications otherwise expose, provided the allowed hosts do
not relay or redirect (Greshake et al. 2023). LLM call costs are not reliably bounded by the model itself, so the
caller must cap spend before dispatch (Kapoor et al. 2025). After an uncertain failure the caller cannot know whether
a remote call executed, so refusing automatic resend avoids silent duplicate execution (Birrell and Nelson 1984).
These boundaries can reduce unnecessary disclosure (fewer requests, content categories and destinations). Minimization
does not bound what can be inferred from what is sent, and after consent the accepted provider receives what is sent
under its own retention terms. <!-- node: C10 --> Caps, per-role shares and at-most-once dispatch bound spend by
construction and expose detectable incompleteness through stop reasons. They cost completion and throughput and miss
runs that end normally but incomplete, and no gain in overall predictability was measured. <!-- node: C12 --> The
common task contract, capability checks and per-call records can make comparisons of stated configurations (model
version, precision, runtime, hardware, provider) more interpretable. They do not make comparisons of local against
hosted execution interpretable, and this is untested. <!-- node: C11 -->

**C.4 Workspace.** The workspace applies standard transaction, recovery and groupware mechanisms to a music score.
Commit-time validation against the state a proposal was based on detects proposals invalidated by intervening
commits, but only at the granularity of what is checked, and it misses write skew (Kung and Robinson 1981; Berenson
et al. 1995). Atomic commit avoids partial changes only when it is correctly implemented on the actual storage stack.
But see Pillai et al. (2014), who found 60 crash vulnerabilities in the update protocols of 11 widely used
applications, including SQLite and Git. Locks on hierarchical units, such as a track over its notes, keep other actors
from modifying the locked unit, and lock granularity sets the trade-off between protection and permitted edits (Gray
et al. 1976). A refused proposal is never applied to the committed store, so rejection leaves accepted state
unchanged. This follows from the previous mechanisms and is not independent evidence of benefit; it holds only at the
checked granularity and costs refused valid proposals, which we did not measure. <!-- node: C07 --> Logged
transactions with crash recovery are designed to return storage to the last transaction-consistent state, provided
the device, file system, fsync handling and transaction scope behave as assumed (Haerder and Reuter 1983).
Never-overwriting revision history keeps earlier stored states addressable (Maddox et al. 2016). The history records
workspace changes, not their causes, and restoring a stored state is not regenerating it. These are design properties
checked by repository tests. <!-- node: C09 -->

## References

Literature entries come from `bibliography.bib` (generated from the verified evidence register); a citation in the
text is used only for a reason where that work is a counted link, except where marked "but see" (contrary evidence)
and except the sixteen compared systems of Section 2 and Table 1, which are cited as objects of comparison. One
further exception is disclosed in its entry (Allmendinger et al. 2022). Entries marked "(identity from novelty-matrix.md)" or "(identity from counterarguments.md)" are not in
`bibliography.bib`; their identifiers come from those files. **Preprint** marks works whose recorded venue is an arXiv
preprint. Venue notes in parentheses are the provenance notes recorded in the bibliography.

- Rishabh Agarwal, Max Schwarzer, Pablo Samuel Castro, Aaron Courville and Marc G. Bellemare (2021). Deep Reinforcement Learning at the Edge of the Statistical Precipice. NeurIPS 2021 (arXiv v4 read). arXiv:2108.13264.
- Kat R. Agres, Adyasha Dash and Phoebe Chua (2023). AffectMachine-Classical: a novel system for generating affective classical music. Frontiers in Psychology 14:1158172. doi:10.3389/fpsyg.2023.1158172.
- Junaid Akhter, Paul David Faehrmann, Konstantin Sonntag, Sebastian Peitz and Daniel Schwietert (2024). Common pitfalls to avoid while using multiobjective optimization in machine learning. arXiv preprint v2 (2025). arXiv:2405.01480. **Preprint.**
- Allmendinger, Jaszkiewicz, Liefooghe and Tammer (2022). What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization. Computers & Operations Research 145, 105857. arXiv:2106.03275 (v1 read). Listed in counterarguments.md as contrary evidence to C14-R2, not a counted link; cited in Section 5.7 for the point it supports. (identity from counterarguments.md)
- Berk Atil, Sarp Aykent, Alexa Chittams, Lisheng Fu, Rebecca J. Passonneau, Evan Radcliffe, et al. (2024). Non-Determinism of "Deterministic" LLM Settings. arXiv preprint (v5); publication venue not verified. arXiv:2408.04667. **Preprint.**
- Hal Berenson, Phil Bernstein, Jim Gray, Jim Melton, Elizabeth O'Neil and Patrick O'Neil (1995). A critique of ANSI SQL isolation levels. Proceedings of the 1995 ACM SIGMOD International Conference on Management of Data, pp. 1-10. doi:10.1145/223784.223785; arXiv:cs/0701157.
- Philip A. Bernstein, Vassos Hadzilacos and Nathan Goodman (1987). Concurrency Control and Recovery in Database Systems (Chapter 6, Centralized Recovery). Addison-Wesley, Reading MA (book; author-hosted free copy at Microsoft Research). https://www.microsoft.com/en-us/research/people/philbe/book/.
- Bhandari et al. (2026). Text2Score: Generating Sheet Music From Textual Prompts. arXiv preprint. arXiv:2605.13431v2. **Preprint.** (identity from novelty-matrix.md)
- Stella Biderman, Hailey Schoelkopf, Lintang Sutawika, Leo Gao, Jonathan Tow, Baber Abbasi, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint (v3, 31 May 2026). arXiv:2405.14782. **Preprint.**
- Andrew D. Birrell and Bruce Jay Nelson (1984). Implementing remote procedure calls. ACM Transactions on Computer Systems 2(1):39-59. doi:10.1145/2080.357392.
- Carlos E. Cancino-Chacón, Maarten Grachten, Werner Goebl and Gerhard Widmer (2018). Computational Models of Expressive Music Performance: A Comprehensive and Critical Review. Frontiers in Digital Humanities 5:25. doi:10.3389/fdigh.2018.00025.
- Mert Cemri, Melissa Z. Pan, Shuyi Yang, Lakshya A. Agrawal, Bhavya Chopra, Rishabh Tiwari, et al. (2025). Why Do Multi-Agent LLM Systems Fail? NeurIPS 2025 Datasets and Benchmarks Track (per arXiv v3 PDF footer). arXiv:2503.13657.
- Kyoyun Choi, Jonggwon Park, Wan Heo, Sungwook Jeon and Jonghun Park (2021). Chord Conditioned Melody Generation With Transformer Based Decoders. IEEE Access 9:42071-42080. doi:10.1109/access.2021.3065831.
- Maurizio Ferrari Dacrema, Paolo Cremonesi and Dietmar Jannach (2019). Are we really making much progress? A worrying analysis of recent neural recommendation approaches. Proceedings of the 13th ACM Conference on Recommender Systems, pp. 101-109. doi:10.1145/3298689.3347058; arXiv:1907.06902.
- Shuqi Dai, Huan Zhang and Roger B. Dannenberg (2020). Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music. arXiv preprint (venue not verified; an extended journal article by the same authors, Music & Science 7, 2024, doi:10.1177/20592043241234758, could not be read: publisher bot check). arXiv:2010.07518. **Preprint.**
- Shuqi Dai, Zeyu Jin, Celso Gomes and Roger B. Dannenberg (2021). Controllable deep melody generation via hierarchical music structure representation. Proceedings of the 22nd International Society for Music Information Retrieval Conference (ISMIR 2021). doi:10.5281/zenodo.5574609; arXiv:2109.00663.
- Shuqi Dai, Huiran Yu and Roger B. Dannenberg (2022). What is missing in deep music generation? A study of repetition and structure in popular music. Proceedings of the 23rd International Society for Music Information Retrieval Conference (ISMIR 2022), per arXiv comment. arXiv:2209.00182.
- Congren Dai, Danni Zhao, Enyang Liu, Michael Ching Yam, Zhancheng Guo, Siyi Gu, et al. (2026). Verifier-Guided Twelve-Tone Composition: A Generate-Verify-Repair Harness for Symbolic Music Generation. arXiv preprint (v2 read). doi:10.48550/arxiv.2607.11334; arXiv:2607.11334. **Preprint.**
- Qixin Deng, Qikai Yang, Ruibin Yuan, Yipeng Huang, Yi Wang, Xubo Liu, et al. (2024). ComposerX: Multi-Agent Symbolic Music Composition with LLMs. Proceedings of the 25th International Society for Music Information Retrieval Conference (ISMIR 2024), San Francisco, pp. 669-679 (Zenodo record 14877425; camera-ready read). doi:10.5281/zenodo.14877425; arXiv:2404.18081.
- Ding (2026). Executable but Wrong: Verifier-Grounded Contracts and Counterexamples for LLM-Generated Music Programs (StruSpec). engrXiv preprint, August 2026, not peer reviewed. doi:10.31224/7995. **Preprint.** (identity from novelty-matrix.md)
- Yihong Dong, Xue Jiang, Zhi Jin and Ge Li (2024). Self-collaboration Code Generation via ChatGPT. ACM Transactions on Software Engineering and Methodology 33(7), pp. 1-38. doi:10.1145/3672459; arXiv:2304.07590.
- Yilun Du, Shuang Li, Antonio Torralba, Joshua B. Tenenbaum and Igor Mordatch (2024). Improving Factuality and Reasoning in Language Models through Multiagent Debate. ICML 2024 (per OpenAlex locations). arXiv:2305.14325.
- Elkins et al. (2025). DAWZY: A New Addition to AI powered "Human in the Loop" Music Co-creation. NeurIPS 2025 AI for Music workshop. arXiv:2512.03289v1. **Preprint.** (identity from novelty-matrix.md)
- André Ricardo Ducca Fernandes, Jean-Pierre Briot, Simone Diniz Junqueira Barbosa and Hélio Côrtes Vieira Lopes (2026). From One-Shot Generation to Incremental Music Composition: Adapting a General-Purpose Instruction LLM for Persistent Symbolic Editing. arXiv preprint. doi:10.48550/arxiv.2609.34994; arXiv:2609.34994. **Preprint.**
- Jose David Fernández and Francisco Vico (2013). AI Methods in Algorithmic Composition: A Comprehensive Survey. Journal of Artificial Intelligence Research 48:513-582. doi:10.1613/jair.3908; arXiv:1402.0585.
- Francesco Foscarin, Florent Jacquemard and Raphael Fournier-S'niehotta (2019). A diff procedure for music score files. 6th International Conference on Digital Libraries for Musicology (DLfM 2019), pp. 58-64. doi:10.1145/3358664.3358671.
- A. R. R. Freitas and F. G. Guimaraes (2011). Melody Harmonization in Evolutionary Music Using Multiobjective Genetic Algorithms. Proceedings of the Sound and Music Computing Conference (SMC 2011); Zenodo record 849964. doi:10.5281/zenodo.849964.
- Leo Gao, John Schulman and Jacob Hilton (2023). Scaling Laws for Reward Model Overoptimization. ICML 2023 (per OpenAlex W4307001524; arXiv v1 read). arXiv:2210.10760.
- Gao (2026). SeraEdit: Scoped and validated language-guided MusicXML editing. SoftwareX 36, 103158. doi:10.1016/j.softx.2026.103158. Read from the author's R1 manuscript and source code in Zenodo deposit doi:10.5281/zenodo.23117392 ("SoftwareX R1 source and evidence", 2026-10-03); that manuscript is not the published version of record, which was not reachable, and its wording and numbers may differ from the journal text (the abstracts match). (identity from novelty-matrix.md)
- Jon Gillick, Adam Roberts, Jesse Engel, Douglas Eck and David Bamman (2019). Learning to Groove with Inverse Sequence Transformations. Proceedings of the 36th International Conference on Machine Learning (ICML), PMLR 97. arXiv:1905.06118.
- Zhibin Gou, Zhihong Shao, Yeyun Gong, Yelong Shen, Yujiu Yang, Nan Duan, et al. (2024). CRITIC: Large Language Models Can Self-Correct with Tool-Interactive Critiquing. ICLR 2024 (per arXiv comment). arXiv:2305.11738.
- J. N. Gray, R. A. Lorie, G. R. Putzolu and I. L. Traiger (1976). Granularity of Locks and Degrees of Consistency in a Shared Data Base. Modelling in Data Base Management Systems (G. M. Nijssen, ed.), North-Holland, pp. 365ff. https://www.cs.purdue.edu/homes/bb/cs542-20Spr/readings/cc/granularity-locks.pdf.
- Kai Greshake, Sahar Abdelnabi, Shailesh Mishra, Christoph Endres, Thorsten Holz and Mario Fritz (2023). Not What You've Signed Up For: Compromising Real-World LLM-Integrated Applications with Indirect Prompt Injection. Proceedings of the 16th ACM Workshop on Artificial Intelligence and Security (AISec 2023), pp. 79-90. doi:10.1145/3605764.3623985; arXiv:2302.12173.
- Gaëtan Hadjeres, François Pachet and Frank Nielsen (2017). DeepBach: a Steerable Model for Bach Chorales Generation. Proceedings of the 34th International Conference on Machine Learning (ICML), PMLR 70:1362-1371. arXiv:1612.01010.
- Theo Haerder and Andreas Reuter (1983). Principles of transaction-oriented database recovery. ACM Computing Surveys 15(4):287-317. doi:10.1145/289.291.
- Jan Hajic jr., Jiri Novotny, Pavel Pecina and Jaroslav Pokorny (2016). Further Steps Towards a Standard Testbed for Optical Music Recognition. Proceedings of the 17th International Society for Music Information Retrieval Conference (ISMIR 2016), New York, pp. 157-163. doi:10.5281/zenodo.1418160.
- Dorien Herremans, Ching-Hua Chuan and Elaine Chew (2017). A Functional Taxonomy of Music Generation Systems. ACM Computing Surveys 50(5):69:1-69:30. doi:10.1145/3108242; arXiv:1812.04186.
- Dorien Herremans and Elaine Chew (2019). MorpheuS: Generating Structured Music with Constrained Patterns and Tension. IEEE Transactions on Affective Computing 10(4):510-523. doi:10.1109/TAFFC.2017.2737984; arXiv:1812.04832.
- Jie Huang, Xinyun Chen, Swaroop Mishra, Huaixiu Steven Zheng, Adams Wei Yu, Xinying Song, et al. (2024). Large Language Models Cannot Self-Correct Reasoning Yet. ICLR 2024 (per PDF header). arXiv:2310.01798.
- Natasha Jaques, Shixiang Gu, Dzmitry Bahdanau, Jose Miguel Hernandez-Lobato, Richard E. Turner and Douglas Eck (2017). Sequence Tutor: Conservative Fine-Tuning of Sequence Generation Models with KL-control. ICML 2017, PMLR 70 (per arXiv v9 footer). arXiv:1611.02796.
- Sayash Kapoor, Benedikt Stroebl, Zachary S. Siegel, Nitya Nadgir and Arvind Narayanan (2025). AI Agents That Matter. Transactions on Machine Learning Research (per OpenAlex locations). arXiv:2407.01502.
- Karystinaios (2025). WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation. ISMIR 2025 / LLM4MA. arXiv:2509.11183v1. **Preprint.** (identity from novelty-matrix.md)
- Arpandeep Khatua, Hao Zhu, Peter Tran, Arya Prabhudesai, Frederic Sadrieh, et al. (2026). CooperBench: Why Coding Agents Cannot be Your Teammates Yet. arXiv preprint; publication venue not verified. arXiv:2601.13295. **Preprint.**
- Kim, Gandhi, Chung, Neubig and Donahue (2026). Decomposer: Learning to Decompile Symbolic Music to Programs. arXiv preprint. arXiv:2607.01849v1. **Preprint.** (identity from novelty-matrix.md)
- Martin Kleppmann, Adam Wiggins, Peter van Hardenberg and Mark McGranaghan (2019). Local-first software: you own your data, in spite of the cloud. Proceedings of the 2019 ACM SIGPLAN International Symposium on New Ideas, New Paradigms, and Reflections on Programming and Software (Onward! 2019), pp. 154-178. doi:10.1145/3359591.3359737.
- H. T. Kung and John T. Robinson (1981). On optimistic methods for concurrency control. ACM Transactions on Database Systems 6(2):213-226. doi:10.1145/319566.319567.
- Alexander Lerch, Claire Arthur, Nick Bryan-Kinns, Corey Ford, Qianyi Sun and Ashvala Vinay (2025). Survey on the Evaluation of Generative Models in Music. ACM Computing Surveys 58(4):1-36. doi:10.1145/3769106; arXiv:2506.05104.
- Percy Liang, Rishi Bommasani, Tony Lee, Dimitris Tsipras, Dilara Soylu, Michihiro Yasunaga, et al. (2023). Holistic Evaluation of Language Models. Transactions on Machine Learning Research (08/2023). arXiv:2211.09110.
- Liang et al. (2024). ByteComposer: a Human-like Melody Composition Method based on Language Model Agent. arXiv preprint. arXiv:2402.17785v2. **Preprint.** (identity from novelty-matrix.md)
- Haoyue Liu and Xiaoying Tang (2026). Do Language Models Need Music Supervision? Verifiable Rewards for Multi-Constraint Symbolic Music Generation (MusicConstraintBench). arXiv preprint (v3 read). doi:10.48550/arxiv.2609.23665; arXiv:2609.23665. **Preprint.**
- Peiling Lu, Xin Xu, Chenfei Kang, Botao Yu, Chengyi Xing, Xu Tan, et al. (2023). MuseCoco: Generating Symbolic Music from Text. arXiv preprint. arXiv:2306.00110. **Preprint.**
- Lu et al. (2026). IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW. arXiv preprint (AAAI demo format). arXiv:2611.29225v1. **Preprint.** (identity from novelty-matrix.md)
- Michael Maddox, David Goehring, Aaron J. Elmore, Samuel Madden, Aditya Parameswaran and Amol Deshpande (2016). Decibel: The Relational Dataset Branching System. Proceedings of the VLDB Endowment 9(9):624-635. doi:10.14778/2947618.2947619.
- Delfina Malandrino, Roberto De Prisco, Mario Ianulardo and Rocco Zaccagnino (2022). An adaptive meta-heuristic for music plagiarism detection based on text similarity and clustering. Data Mining and Knowledge Discovery 36:1301-1334. doi:10.1007/s10618-022-00835-2.
- Jiri Mayer, Milan Straka, Jan Hajic jr. and Pavel Pecina (2024). Practical End-to-End Optical Music Recognition for Pianoform Music. Document Analysis and Recognition - ICDAR 2024, Lecture Notes in Computer Science, pp. 55-73 (read: arXiv 2403.13763v1). doi:10.1007/978-3-031-70552-6_4; arXiv:2403.13763.
- Gabor Melis, Chris Dyer and Phil Blunsom (2018). On the State of the Art of Evaluation in Neural Language Models. 6th International Conference on Learning Representations (ICLR 2018), OpenReview forum ByJHuTgA- (read: arXiv v2). arXiv:1707.05589.
- Kevin Musgrave, Serge Belongie and Ser-Nam Lim (2020). A Metric Learning Reality Check. ECCV 2020, Lecture Notes in Computer Science, pp. 681-699. doi:10.1007/978-3-030-58595-2_41; arXiv:2003.08505.
- Daiki Naruse, Tomoyuki Takahata, Yusuke Mukuta and Tatsuya Harada (2022). Pop Music Generation with Controllable Phrase Lengths. Proceedings of the 23rd International Society for Music Information Retrieval Conference (ISMIR 2022), Bengaluru, pp.125-131. doi:10.5281/zenodo.7316611.
- Okuda and Jo (2023). Investigation of Live Coding Using a Combination of ChatGPT and Fine-Tuned GPT-3. Proceedings of the 4th Conference on AI Music Creativity (AIMC 2023). doi:10.5281/zenodo.8329764. (identity from novelty-matrix.md)
- Theo X. Olausson, Jeevana Priya Inala, Chenglong Wang, Jianfeng Gao and Armando Solar-Lezama (2024). Is Self-Repair a Silver Bullet for Code Generation? ICLR 2024 (per arXiv comment). arXiv:2306.09896.
- Sageev Oore, Ian Simon, Sander Dieleman, Douglas Eck and Karen Simonyan (2020). This time with feeling: learning expressive musical performance. Neural Computing and Applications 32:955-967 (online 2018). doi:10.1007/s00521-018-3758-9; arXiv:1808.03715.
- Shuyin Ouyang, Jie M. Zhang, Mark Harman and Meng Wang (2025). An Empirical Study of the Non-Determinism of ChatGPT in Code Generation. ACM Transactions on Software Engineering and Methodology 34(2):1-28. doi:10.1145/3697010; arXiv:2308.02828.
- Thanumalayan Sankaranarayana Pillai, Vijay Chidambaram, Ramnatthan Alagappan, Samer Al-Kiswany, Andrea C.
  Arpaci-Dusseau and Remzi H. Arpaci-Dusseau (2014). All File Systems Are Not Created Equal: On the Complexity of
  Crafting Crash-Consistent Applications. 11th USENIX Symposium on Operating Systems Design and Implementation (OSDI
  2014). https://research.cs.wisc.edu/adsl/Publications/alice-osdi14.pdf.
- Joao Felipe Pimentel, Leonardo Murta, Vanessa Braganholo and Juliana Freire (2021). Understanding and improving the quality and reproducibility of Jupyter notebooks. Empirical Software Engineering 26(4), article 65. doi:10.1007/s10664-021-09961-9.
- Joelle Pineau, Philippe Vincent-Lamarre, Koustuv Sinha, Vincent Lariviere, Alina Beygelzimer, Florence d'Alche-Buc, et al. (2021). Improving Reproducibility in Machine Learning Research (A Report from the NeurIPS 2019 Reproducibility Program). Journal of Machine Learning Research 22(164):1-20 (read: arXiv 2003.12206). arXiv:2003.12206.
- Poćwiardowski, Modrzejewski and Tatara (2025). M6(GPT)3: Generating Multitrack Modifiable Multi-Minute MIDI Music from Text using Genetic Algorithms, Probabilistic Methods and GPT Models in any Progression and Time Signature. IEEE ICME Workshops (ICMEW) 2025, pp. 1-6. doi:10.1109/ICMEW68306.2025.11152218; arXiv:2409.12638v3 (arXiv v3 read; the IEEE version was not read). (identity from novelty-matrix.md)
- Gabriel Poesia, Oleksandr Polozov, Vu Le, Ashish Tiwari, Gustavo Soares, Christopher Meek, et al. (2022). Synchromesh: Reliable code generation from pre-trained language models. ICLR 2022 (per OpenAlex location). arXiv:2201.11227.
- Chen Qian, Wei Liu, Hongzhang Liu, Nuo Chen, Yufan Dang, Jiahao Li, et al. (2024). ChatDev: Communicative Agents for Software Development. Proceedings of the 62nd Annual Meeting of the ACL (Volume 1: Long Papers), pp. 15174-15186. doi:10.18653/v1/2024.acl-long.810; arXiv:2307.07924.
- Inioluwa Deborah Raji, Andrew Smart, Rebecca N. White, Margaret Mitchell, Timnit Gebru, Ben Hutchinson, et al. (2020). Closing the AI accountability gap: defining an end-to-end framework for internal algorithmic auditing. Proceedings of the 2020 Conference on Fairness, Accountability, and Transparency (FAT*), pp. 33-44. doi:10.1145/3351095.3372873; arXiv:2001.00973.
- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Generating Symbolic Music with Fine-Grained Artistic Control. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.
- Sheeba Samuel and Daniel Mietchen (2024). Computational reproducibility of Jupyter notebooks from biomedical publications. GigaScience 13, giad113. doi:10.1093/gigascience/giad113; arXiv:2209.04308.
- Timo Schick, Jane Dwivedi-Yu, Roberto Dessì, Roberta Raileanu, Maria Lomeli, Luke Zettlemoyer, et al. (2023). Toolformer: Language Models Can Teach Themselves to Use Tools. NeurIPS 2023 (per OpenAlex locations). arXiv:2302.04761.
- Torsten Scholak, Nathan Schucher and Dzmitry Bahdanau (2021). PICARD: Parsing Incrementally for Constrained Auto-Regressive Decoding from Language Models. Proceedings of the 2021 Conference on Empirical Methods in Natural Language Processing (EMNLP). doi:10.18653/v1/2021.emnlp-main.779; arXiv:2109.05093.
- Yi-Jen Shih, Shih-Lun Wu, Frank Zalkow, Meinard Müller and Yi-Hsuan Yang (2023). Theme Transformer: Symbolic Music Generation With Theme-Conditioned Transformer. IEEE Transactions on Multimedia. doi:10.1109/tmm.2022.3161851; arXiv:2111.04093.
- Robin Staab, Mark Vero, Mislav Balunovic and Martin Vechev (2024). Beyond Memorization: Violating Privacy via Inference with Large Language Models. ICLR 2024 (conference paper, per arXiv v2 header). arXiv:2310.07298.
- Kaya Stechly, Karthik Valmeekam and Subbarao Kambhampati (2024). On the Self-Verification Limitations of Large Language Models on Reasoning and Planning Tasks. arXiv preprint (v2, 3 Aug 2024; arXiv notes text overlap with arXiv:2310.12397). arXiv:2402.08115. **Preprint.**
- J. A. C. Sterne, I. R. White, J. B. Carlin, M. Spratt, P. Royston, M. G. Kenward, et al. (2009). Multiple imputation for missing data in epidemiological and clinical research: potential and pitfalls. BMJ 338:b2393. doi:10.1136/bmj.b2393.
- Zhi Rui Tam, Cheng-Kuang Wu, Yi-Lin Tsai, Chieh-Yen Lin, Hung-yi Lee and Yun-Nung Chen (2024). Let Me Speak Freely? A Study On The Impact Of Format Restrictions On Large Language Model Performance. Proceedings of EMNLP 2024: Industry Track, pp. 1218-1236. doi:10.18653/v1/2024.emnlp-industry.91; arXiv:2408.02442.
- Ana Trisovic, Matthew K. Lau, Thomas Pasquier and Merce Crosas (2022). A large-scale study on research code quality and execution. Scientific Data 9:60. doi:10.1038/s41597-022-01143-6.
- Valerio Velardo, Mauro Vallati and Steven Jan (2016). Symbolic Melodic Similarity: State of the Art and Future Challenges. Computer Music Journal 40(2):70-83. doi:10.1162/comj_a_00359.
- Isaac Wallis, Todd Ingalls, Ellen Campana and Janel Goodman (2011). A Rule-based Generative Music System Controlled by Desired Valence and Arousal. Proceedings of the 8th Sound and Music Computing Conference (SMC 2011), Padova, Italy. doi:10.5281/zenodo.849860.
- Ziyu Wang, Lejun Min and Gus Xia (2024). Whole-Song Hierarchical Generation of Symbolic Music Using Cascaded Diffusion Models. ICLR 2024 (per PDF header and OpenAlex). arXiv:2405.09901.
- Xing, Plaat and van Stein (2025). CoComposer: LLM Multi-agent Collaborative Music Composition. arXiv preprint. arXiv:2509.00132v1. **Preprint.** (identity from novelty-matrix.md)
- Xu (2026). Libretto: Giving LLM Agents a Sense of Musical Structure. arXiv preprint. arXiv:2606.22708v1. **Preprint.** (identity from novelty-matrix.md)
- Li-Chia Yang and Alexander Lerch (2020). On the evaluation of generative models in music. Neural Computing and Applications 32(9):4773-4784 (online 2018). doi:10.1007/s00521-018-3849-7.
- Shunyu Yao, Jeffrey Zhao, Dian Yu, Nan Du, Izhak Shafran, Karthik Narasimhan, et al. (2023). ReAct: Synergizing Reasoning and Acting in Language Models. ICLR 2023 (per PDF header). arXiv:2210.03629.
- Yin-Cheng Yeh, Wen-Yi Hsiao, Satoru Fukayama, Tetsuro Kitahara, Benjamin Genchel, Hao-Min Liu, et al. (2021). Automatic melody harmonization with triad chords: A comparative study. Journal of New Music Research 50(1):37-51. doi:10.1080/09298215.2021.1873392; arXiv:2001.02360.
- Zongyu Yin, Federico Reuben, Susan Stepney and Tom Collins (2022). Measuring When a Music Generation Algorithm Copies Too Much: The Originality Report, Cardinality Score, and Symbolic Fingerprinting by Geometric Hashing. SN Computer Science 3:340. doi:10.1007/s42979-022-01220-y.
- Yu et al. (2023). MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models. Proceedings of EMNLP 2023: System Demonstrations. arXiv:2310.11954v2 (full text read). (identity from novelty-matrix.md)
- Ruibin Yuan, Hanfeng Lin, Yi Wang, Zeyue Tian, Shangda Wu, Tianhao Shen, et al. (2024). ChatMusician: Understanding and Generating Music Intrinsically with LLM. Findings of the Association for Computational Linguistics: ACL 2024, pages 6252-6271 (Bangkok, Thailand). doi:10.18653/v1/2024.findings-acl.373; arXiv:2402.16153.
- Shaokun Zhang, Ming Yin, Jieyu Zhang, Jiale Liu, Zhiguang Han, Jingyang Zhang, et al. (2025). Which Agent Causes Task Failures and When? On Automated Failure Attribution of LLM Multi-Agent Systems. Proceedings of the 42nd ICML (per arXiv camera-ready PDF). arXiv:2505.00212.
- Yi Zou, Pei Zou, Yi Zhao, Kaixiang Zhang, Ran Zhang and Xiaorui Wang (2022). MELONS: Generating Melody With Long-Term Structure Using Transformers And Structure Graph. ICASSP 2022 - 2022 IEEE International Conference on Acoustics, Speech and Signal Processing, pp.191-195. doi:10.1109/ICASSP43922.2022.9747802; arXiv:2110.05020.
