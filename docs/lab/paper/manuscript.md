# MidiGenesis: LLM Plans Compiled by Deterministic Engines, a Transactional Song Workspace, and Seven Preregistered Offline Tests

Status: RP-034 draft with integrated citations, 2026-12-03. Not submitted. Every literature citation is author-year
and is taken only from the counted (independently verified) links of the matching reason in
`claim-evidence-matrix.csv`; "but see" marks contrary evidence from `counterarguments.md`. Sentences that rest on the
literature follow the revised reason wording in `lit/C01.json`..`lit/C20.json`.
Authors, affiliations, repository URL and the venue-required statement on AI assistance are left as placeholders.

Authors: [AUTHORS]. Repository: [URL withheld for review]. Licence: MIT.

---

## Abstract

We describe MidiGenesis, an open-source Windows system for symbolic (MIDI) composition. In its AI path, a
general-purpose language model (Claude through its API, or a local Qwen model) writes a plan in a typed plan
language (MGL). Seeded, deterministic C++ engines compile the plan to multitrack MIDI. A registry of 110 symbolic
metrics measures the result. All of this runs behind a revisioned song workspace with track and note locks,
stale-revision refusal and atomic commits, and behind a provider layer with consent, budget reservation and an
offline default.

We report seven preregistered computational experiments (X1-X7). All of them ran offline, on one machine, against a
build pinned to one commit, with no language model in the loop.
- **X1, determinism:** repeated generation was byte-identical in 72 of 72 (brief, seed) pairs, and repeated MGL
  compilation in 60 of 60.
- **X2, brief adherence:** prose and structured inputs both satisfied every scored constraint on all 24 briefs. This
  is a ceiling result. Our template briefs could not separate the arms.
- **X3, parameter control:** the `density` parameter was monotone in 6 of 6 strategies, but as a three-step function.
  The exploratory `energy` parameter was a weak density control and did not control velocity.
- **X4, edit safety:** 240 of 240 injected stale, locked-track and invalid edits were refused with state unchanged,
  and 80 of 80 valid controls were accepted. Only sequential, single-process commands were tested.
- **X5, roundtrip:** compile, decompile and compile was identical for 19 of 20 MGL-authored fixtures but for only 2
  of 24 engine-generated projects. The losses were reported by the decompiler.
- **X6, metric validity:** five of eight metrics passed a pitch-shuffle known-groups test. Interval entropy rose,
  which shows a design error in our preregistration. Accent alignment failed velocity invariance (11 of 24 within
  tolerance). Gap fill could not be measured through the command line.
- **X7, Pareto vs one score:** a mean 0.68 of non-dominated candidates fell outside the composite score's top three,
  and the composite ranking depended strongly on its weights (median Kendall τ 0.42).

We also report two earlier negative results: an offline benchmark that went against its own preregistered
hypothesis, and a metric-validity study with 11 failures. We report exploratory provider runs, one run per cell.
There was no human listening and no user study, and we make no claim about musical quality. No matched comparison
between language models, or between LLM-written notes and LLM-written plans, was run: those arms are blocked without
an approved provider budget.

---

## 1. Introduction

Large language models (LLMs) can write music in text notations. They can also call tools and coordinate as several
"agents". Several recent systems combine these abilities for symbolic composition (Section 2). These systems differ
in what the LLM writes. Some write the notes directly in ABC notation. Some write musical attributes that a trained
model turns into notes. Some call editing tools on a project. These choices affect validity, control, reproducibility
and safety of edits. They are rarely tested apart from listening quality.

MidiGenesis takes one position in this design space. The LLM writes a *plan* in a typed language. Deterministic,
seeded engines write the notes. A transactional workspace guards every change, whether it comes from a person, a
script or a model. The design rests on reasons we take from the literature, such as explicit intermediate attributes giving the
generator checkable targets (Lu et al. 2023; von Rütte et al. 2023; Dai et al. 2021), grammar or parse checks exposing
malformed output (Yuan et al. 2024; Scholak et al. 2021), and commit-time revision checks detecting edits invalidated
by intervening commits (Kung and Robinson 1981; Berenson et al. 1995). These reasons motivate the design. They are not evidence that the design works. This paper tests
only what can be tested offline and without people.

The paper has a narrow scope by choice:
- It is computational only. No listening test, survey, rating or usability study was run.
- It makes no claim about musical quality, creativity, coherence or legal originality.
- It spends no provider budget. Every arm that needs a language model call is reported as blocked.

### Contributions

1. **A system description** of an architecture in which an LLM writes a typed plan (MGL), seeded engines compile it
   to multitrack MIDI, and a revisioned workspace guards edits from any source. Each component is labelled as
   implemented, tested in the repository, tested in this paper, observed in exploratory logs, or planned.
2. **Seven preregistered offline experiments** (X1-X7) on determinism, brief adherence, parameter control, edit
   safety, roundtrip loss, metric validity and Pareto vs scalar ranking. We report the actual numbers. These include
   a ceiling result (X2), a step-function control (X3), lossy roundtrips (X5) and metric failures (X6).
3. **Reported negative results** from earlier protocols (MG-286, MG-287) and exploratory provider runs, kept separate
   from the confirmatory results.
4. **A closest-work comparison** with eleven systems. Among these eleven systems we did not find:
   - an LLM-authored typed plan compiled by deterministic seeded engines to multitrack MIDI, with a tested
     byte-identical reproduction of the generation path;
   - track and note locks plus stale-revision refusal for AI-proposed music edits, measured with injected faults and a
     positive control (one system, read as abstract only, may cover the stale case);
   - construct-validity tests of the system's own metrics (invariance, known groups, gaming) with failures reported.

   These are statements about the eleven works we examined, listed in Section 2. They are not claims to be first.
   Any novelty lies in the combination and its tests, not in any single part.

Section 2 reviews the closest work. Section 3 describes the system. Section 4 gives the method. Section 5 reports
X1-X7, the earlier negative results and the exploratory observations. Section 6 lists the blocked arms. Sections 7
to 9 cover threats to validity, limitations and claims we do not make. Section 10 concludes.

---

## 2. Related work

We compared MidiGenesis with eleven systems. Seven were the closest works we started from. Four (IteraSong,
Text2Score, WeaveMuse, DAWZY) were added during the comparison because they are close on the editing, planning,
local-model or tool-use side. We read ten of them in full text. We read SeraEdit (Gao 2026) as **abstract only**: its
full text was not accessible to us. Every statement about SeraEdit below is therefore abstract-level. No matched
comparison with any of these systems was run.

### 2.1 What the language model writes

**Notes directly.** ComposerX (Deng et al. 2024) has role agents write ABC notation. ABC is parsed but not compiled
from a plan. CoComposer (Xing, Plaat and van Stein 2025) also writes ABC directly. ChatMusician (Yuan et al. 2024) is a
fine-tuned LLaMA2-7B that writes ABC. Libretto (Xu 2026) defines an LLM-native note grammar (bar blocks, chord labels,
pitch at onset slot with duration). The grammar renders to MIDI by direct encoding, so the notes still come from the
model.

**A plan or attributes, executed by another stage.** ByteComposer (Liang et al. 2024) has an expert LLM choose
musical attributes; the generator is GPT-4 writing ABC or a trained TunesFormer-Plus sampler. MuseCoco (Lu et al.
2023) maps text to attributes with a fine-tuned BERT classifier, not a generative LLM, and a trained transformer
samples the notes. Text2Score (Bhandari et al. 2026) is the closest work on the plan side. An LLM writes a structured
bar-wise plan (instruments, range, density, tempo, metre, key, pitch-class harmony, dynamics). A trained decoder
with a plan encoder generates ABC. Text2Score also reports a matched comparison of its plan-then-execute approach
against direct LLM composition (ComposerX re-run with a newer model), in its favour, and tests open-weight planners.
Any general statement that plans beat direct notes is therefore Text2Score's result, about trained executors, and not
ours.

**Tool calls.** IteraSong (Lu et al. 2026) is the closest work on the editing side. A single LLM agent (hosted
Qwen-Max) calls MCP editing primitives at global, track, section and bar or note level on a persistent multitrack
project. A rule-based pop generator produces drafts and generative edits. WeaveMuse (Karystinaios 2025) has a manager
agent route tool graphs to neural generators. DAWZY (Elkins et al. 2025) generates Lua scripts and MCP calls for a
digital audio workstation, mainly for audio, effects and track operations.

MidiGenesis differs in what the LLM writes. It writes a typed plan language with sections, arrangement, engine
choices and optional explicit theme notes. Seeded engines compile that plan. A direct-notes path also exists in the
product, but this paper does not compare the two (Section 6).

### 2.2 Roles and multiple agents

ComposerX, CoComposer and WeaveMuse use several role or specialist agents. ByteComposer uses staged modules rather
than peer roles. The evidence on benefit is mixed. In CoComposer's own comparison, a single GPT-4o agent scored at or
above ComposerX on all four axes of an automatic audio-aesthetics predictor and close to CoComposer. In Text2Score's
comparison, ComposerX's multi-agent output was valid for only half of the prompts. In the wider literature, role
prompts partition a task into subproblems that a single prompt handles less completely, but the evidence comes from
code and symbolic-music agents and is not budget-matched (Deng et al. 2024; Qian et al. 2024; Dong et al. 2024). A
separate critic exposes errors mainly when it brings information or capability the generator lacks (Olausson et al.
2024; Du et al. 2024; Stechly et al. 2024); but see Huang et al. (2024), where multi-agent debate did worse than
self-consistency with an equal number of responses, so reported multi-agent gains may come from larger inference
budgets. For the reason that explicit staged workflows make failures attributable to a stage or role, no supporting
study was found. MidiGenesis has 20
role profiles, but only 9 run in its AI song flow, and we did not test roles against a single agent (Section 6).

### 2.3 Edits, transactions and safety

IteraSong commits edits as revisions, validates targets and arguments before mutation, leaves state unchanged on
failure, and supports undo, redo and rollback. It reports 40 of 40 safe rejections and 200 of 200 state-consistency
checks over 20 ten-turn sessions. It does not describe locks or a stale-base check. DAWZY uses atomic scripts with
undo and refreshes state before mutation; it does not describe locks or revision checks either. SeraEdit's abstract
describes scoped, source-bound patch transactions on MusicXML with deterministic validation, rollback and user
review. The abstract reports that 180 of 180 constructed invalid patches were rejected (after a detector fix), 3 of
20 valid controls were rejected, and 34 executable tasks were wrongly refused. That is, SeraEdit reports the
trade-off between protection and completion. We have no such completion measure (Section 8). Whether
"source-bound" covers a stale revision is unconfirmed until we can read SeraEdit's full text.

### 2.4 Objective evaluation

Most systems report listening tests or expert ratings: ComposerX, ByteComposer, MuseCoco, ChatMusician, Text2Score
and DAWZY. Several also report objective measures. ByteComposer reports error rates. ChatMusician reports parse
success and structure proxies. Text2Score labels its playability and readability metrics as diagnostic proxies.
CoComposer uses an automatic audio-aesthetics predictor. Libretto is the closest on objective evaluation. It uses 29
corpus-percentile structural axes, calibrated gates, a copy-risk check and a revise loop, and it checks its axes for
redundancy and genre signal. It does not report perturbation (invariance or known-groups) or gaming tests. IteraSong
reports functional task success and no perceptual evaluation. WeaveMuse reports no evaluation; it is a
work-in-progress description.

### 2.5 Local models and availability

WeaveMuse runs local quantized models. ChatMusician is an open 7B model. ByteComposer uses a LLaMA2-70B variant.
Text2Score tests open-weight planners. SeraEdit's abstract states that local processing supports offline use. Most
systems release code, though several repositories have no licence file. MidiGenesis is offline by default, can use a
local Qwen model through LM Studio on the loopback interface, and is MIT-licensed.

### 2.6 Works considered but not compared

MusicAgent (Yu et al., EMNLP 2023 demo) routes requests to music tools, mostly for understanding and audio; we only
skimmed its first four pages. NotaGen, MIDI-LLM, Text2midi and MetaScore are trained end-to-end generators and are
further from our design. M6(GPT)3, which uses an LLM plan to seed a genetic algorithm, is cited by Text2Score. We have
not read it, and it must be checked before submission, because it may be close to an LLM-plan-plus-procedural design.
Rule-based and procedural algorithmic composition, in which rules encode known musical constraints, is decades old
(Fernández and Vico 2013; Herremans et al. 2017); but see Hadjeres et al. (2017) on the effort such rule bases take
and their limited stylistic fidelity. We do not review it here.

### 2.7 Summary

Table 1 condenses the comparison. "Partly" and "abstract only" are explained above.

**Table 1.** Closest-work comparison (from our novelty matrix; evidence locations are in the matrix).

| System | LLM writes | Deterministic compile of LLM output | Roles | Tool use | Edit transactions / locks | Evaluation | Local model |
|---|---|---|---|---|---|---|---|
| MidiGenesis | Typed plan (MGL); direct-notes path also exists | Yes; byte-identical for fixed build, input, seed (X1) | 20 profiles, 9 run | Curated propose-only per role; MCP | Revisions, locks, stale refusal (X4) | Objective only; no listening | Optional (Qwen via LM Studio) |
| ComposerX | ABC | No | Yes | None | None | Objective + listening | No |
| ByteComposer | Attributes + ABC | No (trained sampler) | Staged modules | Evaluation tools | Memory tree, no transactions | Objective + expert ratings | Open-weight 70B |
| CoComposer | ABC | No | Yes | None | None | Audio-aesthetics predictor | No |
| Libretto | Note grammar | Partly (direct encoding) | Single agent | Loop with retrieval | Best-candidate, no transactions | 29 axes, gates; no listening | No |
| SeraEdit (abstract only) | Patch transactions on MusicXML | Validation of patches | Not stated | Not stated | Yes (source-bound, rollback) | Editing success, false refusals | Offline local processing |
| MuseCoco | Attributes (BERT, not an LLM) | No (trained model) | No | No | None | Attribute accuracy + user study | Trained models |
| ChatMusician | ABC (fine-tuned 7B) | No | No | No | None | Objective + listening | Open 7B |
| IteraSong | MCP edit calls | Partly (rule-based generator) | Single agent | Yes, MCP | Revisions, rollback; no locks or stale check | Functional task success | No (hosted) |
| Text2Score | Bar-wise plan | No (trained decoder) | No | No | None (plan editable) | Objective + experts; matched baseline | Open-weight planners tested |
| WeaveMuse | Tool graphs | No (neural tools) | Yes | Yes | None | None reported | Yes |
| DAWZY | Lua scripts, MCP calls | Partly | No | Yes, MCP | Atomic scripts, undo; no locks | Task success + MOS | Partly |

---

## 3. System

This section describes only what exists in the code at the pinned commit (`6e97dd06`). We use five status words:
- **implemented:** code exists and was read;
- **tested-repo:** a named repository test exists; this paper did not re-run the suite;
- **tested-X*n*:** measured in this paper's experiment X*n*;
- **observed:** seen in exploratory provider logs, not confirmatory;
- **planned:** does not exist in the product.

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
parameters, patches and explicit notes. The pinned build lists 126 constructs (`mgl coverage`). Of these, 101 change the compiled
notes, 9 are validated only, and 16 are recorded only. Recorded constructs, such as energy ramps, variation,
development, voicing and cadence goals, are kept in the plan but do not change notes. A validator checks semantics,
and the compiler takes a seed. A decompiler turns a project back into MGL. Material the plan cannot carry is written
as explicit notes, and the decompiler reports it. The repository has 78 MGL-named tests.

Explicit attributes and typed checks are the main reasons for this layer. Explicit intermediate attributes give a
generator checkable targets; the one comparison with direct LLM note writing is a preprint on 21 prompts (Lu et al.
2023; von Rütte et al. 2023). Direct LLM symbolic output contains malformed content that a grammar or parse check
detects, and constraining output to a typed language removes whole classes of such errors (Yuan et al. 2024; Poesia et
al. 2022; Scholak et al. 2021); but see Tam et al. (2024), where strict output formats lowered LLM accuracy on
reasoning tasks. Hierarchy (sections, named motifs, timelines) is meant to expose form and recurrence. Hierarchical or
cascaded generation conditioned on a whole-song form layer is associated with better whole-song structure than flat
generation, although form labels alone, given to a flat generator, did not produce it (Wang et al. 2024; Zou et al.
2022). Explicitly given themes make their recurrence controllable and measurable (Shih et al. 2023; Herremans and Chew
2019). A generator given an explicit timeline of boundary positions marks phrase boundaries more often than its
ablations, though still less clearly than real songs (Dai et al. 2020; Naruse et al. 2022; Dai et al. 2022).
We do not test whether LLM-written MGL is better than LLM-written notes.

### 3.3 Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators. The pinned catalog lists 292 strategies (`strategies`) and 52 genre profiles
(`presets`). The baseline inventory (unpinned binary, see above) also lists 66 mutation operators, 5 crossover kinds
and 108 arrangement templates. Strategies expose typed parameters with declared ranges. An exploratory lab sweep found
that 5 of 7 lead engines largely ignore the chord under each note, and that fractional values for integer parameters
are truncated without warning. The engines need no model training. Rules encode known constraints (Fernández and Vico
2013; Herremans et al. 2017), and explicit parameters of training-free procedural generators, such as affect settings
or target tension profiles, have been followed with measured correspondence between setting and output (Herremans and
Chew 2019; Wallis et al. 2011; Agres et al. 2023). Section 5.3 shows how far this holds for two of our parameters.

### 3.4 Provider layer (implemented, tested-repo, observed)

A provider-neutral factory serves Claude through its official API and a local Qwen model through LM Studio on the
loopback interface. The logs we cite used one model version each: `claude-opus-5-5` and `qwen/qwen3.8-27b`.
The layer is designed to enforce the following project requirements:
- an offline default, with no outbound connection until the person accepts;
- recorded consent for cloud use;
- a host allowlist;
- minimized payloads and redacted logs;
- budget reservation with a worst-case preflight before each request, and hard caps;
- no automatic resend of a request whose outcome is uncertain;
- no silent switch between remote providers.

These parts are tested in the repository. There is no traffic capture, so we claim no privacy guarantee. The design
reasons come from the literature. Work processed locally sends no data to a remote operator, while network-centric
designs give the operator access to the client's data (Kleppmann et al. 2019; Spiekermann and Cranor 2009). Data
minimization limits what a recipient can learn, and free text sent to an LLM can carry inferable personal information
(Hoepman 2014; Staab et al. 2024; Zhang et al. 2024). Default-deny destinations block exfiltration paths that
LLM-integrated applications otherwise expose (Saltzer and Schroeder 1975; Greshake et al. 2023; Debenedetti et al.
2025). LLM call costs are large, heterogeneous and not reliably bounded by the model itself, so the caller must account
and cap spend before dispatch (Chen et al. 2024; Kapoor et al. 2025; Han et al. 2025). After an uncertain failure the
caller cannot know whether a remote call executed, so recording the request before dispatch and refusing automatic
resend prevents silent duplicate, billable execution (Birrell and Nelson 1984; Elnozahy et al. 2002; Ramalingam and
Vaswani 2013). The provider layer itself is design rationale, not an evaluated result; no study we found evaluates
such a layer. Standardized scenarios, prompts and evaluation code remove implementation differences that otherwise
change scores and rankings, although a single fixed format can still bias comparisons (Liang et al. 2023; Biderman
et al. 2024).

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
The workspace also has a request journal, periodic checkpoints, startup recovery and portable archives. These are
covered by 13 recovery and archive tests in the repository, but not by experiments in this paper. The design
reasons come, by analogy, from transaction, recovery and groupware work. Commit-time validation against the state a
proposal was based on detects proposals invalidated by intervening commits, but only at the granularity of what is
checked (Kung and Robinson 1981; Berenson et al. 1995; Gray 1981). Atomic commit avoids partial changes when it is
correctly implemented on the actual storage stack (Gray 1981; Haerder and Reuter 1983; Pillai et al. 2014). Locks on
hierarchical units, such as a track over its notes, keep other actors from modifying the locked unit, and lock
granularity sets the trade-off between protection and permitted edits (Gray et al. 1976; Greenberg and Marwood 1994;
Ellis and Gibbs 1989). A refused proposal is never applied to the committed store, so rejection leaves accepted state
unchanged; this follows from the two previous mechanisms and is not independent evidence of benefit (Kung and
Robinson 1981; Bernstein et al. 1987). Logged transactions with crash recovery return storage to the last
transaction-consistent state, provided the storage stack honours the protocol's persistence assumptions (Haerder and
Reuter 1983; Gray 1981; Pillai et al. 2014), and revision history supports reconstruction of earlier states (Gray
1981; Maddox et al. 2016).

### 3.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

The metric registry lists 110 metrics with directions and validity tooling (baseline inventory, unpinned binary; the
pinned CLI has no metric-listing command). The command line `analyze` of the pinned build reports 39 of them
(Section 4.5). A ranking module provides non-dominated sorting and crowding distance. A composite score is also
reported. Two analyzer limits matter for interpretation: the analyzer reads only the first lead track, and the theme
recurrence metric reads 0 for MGL songs because their themes are not tagged. Metrics capture selected constructs
only (Yang and Lerch 2020; Lerch et al. 2025), so we treat all metrics as diagnostics, not as quality measures.

### 3.8 Reproduction and export (implemented, tested-repo, observed, tested-X1)

An export bundle can be replayed with `reproduce`. During the baseline inventory, `generate --preset
progressive_trance --seed 2026` matched the README's stated result exactly (160 bars, 7 tracks, 6,970 notes), and
`reproduce` reported identical canonical MIDI. MusicXML 4.0 export exists; it drops percussion tracks and says so.

### 3.9 Not implemented

There is no album, setlist or collection layer (planned). There is no command-line entry point to the originality
screening and diversity fingerprints, which exist in the core.

**Table 2.** Status summary.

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
| Album layer | planned |

---

## 4. Method

### 4.1 Preregistration

The analysis plan (`preregistration.json`) was frozen on 2026-12-03, before any experiment ran. It fixes the
experiments, units, endpoints, tests, multiple-comparison policy, interval methods and missing-data rules. The rule
on tuning is strict: no brief, seed, parameter level or threshold may change after the first run. Every departure is
recorded in an append-only deviations file with its reason and timing (Section 4.5).

### 4.2 Source, build and environment

The source was pinned at commit `6e97dd06f563ef370748d0d44026196355d76552`. The paper worktree carried only
paper-document commits on top of the pin. A diff of all source, test and build paths against the pin was empty, so the
built source equals the pin. We built the Release configuration with the `windows-msvc` preset (MSVC, Qt 6.11.1
msvc2022_64) on Windows 11 x64 (10.0.26300). Analysis scripts ran on Python 3.12.10. The executables were:
- `midigenesis.exe`, sha256 `d5590d71cc7a0a892859617780ce7884d2b655ed5f3c4d27b0dcfc7dbe5f67b7`;
- `midigenesis_ws.exe`, sha256 `69333a7542cf4e28f24ae5fbb7b989f1f5e6beee280eb569f89e361be0e83371`.

The artifact manifest records hashes of the briefs, the preregistration, every script, every MGL fixture and every
output file. No experiment used the network or a language model.

### 4.3 Briefs and fixtures

We wrote 24 new briefs with a deterministic generator (seed 20261203) before any run. Each brief samples one of the
52 genre presets without replacement. It also samples a key (12 tonics, major or minor), a tempo (the preset default
scaled by a factor in [0.8, 1.2], rounded and clamped to 40-200 BPM), the preset's metre, and a target duration of 60,
90, 120 or 180 seconds. The prose comes from a fixed template, for example "Jig instrumental in F# major at 111 BPM,
6/8 time, about 180 seconds long." We did not reuse the sealed holdout set of an earlier protocol, which is reserved
for a separate evaluation.

The MGL fixtures are 20 files written for earlier lab studies (four EP pilot songs and 16 song-trial plans), hashed in
the manifest. They were written in earlier lab studies by the research session (the EP pilot plans by Claude Code),
not by the product's in-app provider.

In X1 and X2, `generate --prompt` reads the prose with the product's **offline** parser. No language model is
involved. The experiments therefore test the deterministic path, not LLM planning.

### 4.4 Units and statistics

The independent unit is the brief. Seeds 1, 2 and 3 are nested within the brief and averaged per brief before
paired tests. X3 uses the strategy as its unit, a deviation from the brief unit declared in the preregistration.
- **Paired tests:** Wilcoxon signed-rank, exact when n ≤ 25. Zero differences are dropped and their count is
  reported. Effect size is the median difference and the matched-pairs rank-biserial r.
- **Single constraints on seed 1:** exact McNemar test.
- **Proportions:** Wilson 95% intervals. Differences of proportions get Newcombe intervals.
- **Monotonicity (X3):** Spearman ρ between level and measure over 12 runs per strategy.
- **Ranking agreement (X7):** Kendall τ against 200 random weight vectors drawn from Dirichlet(1).
- **Multiple comparisons:** Holm-Bonferroni within each experiment family, α = 0.05, two-sided.
- **Intervals for means:** 95% percentile cluster bootstrap over briefs (seeds stay inside their brief), 10,000
  resamples, RNG seed 20261203.
- **Missing data:** a failed generation, refused input or unknown metric value counts as a failure in the primary
  analysis and is excluded in a sensitivity analysis. All counts are reported.

### 4.5 Deviations

The deviations file has seven entries. In summary:
1. **Key spelling check (before the runs).** The `--key NOTE:scale` flag was checked on a non-paper preset for F#,
   Eb, Bb, C# and Ab. All were stored correctly. Nothing was tuned.
2. **X3 parameters.** The pinned catalog has 6 strategies with `density`, 6 with `energy` and none with `velocity`. The
   preregistered "velocity or dynamics parameter where exposed" was not available under that name. We ran `energy`
   as an exploratory secondary on notes per bar and mean velocity. Levels 0.2-0.8 were mapped onto each parameter's
   own range.
3. **X4 deferred.** The workspace command line was not in the first build. It was built later from the same pin.
4. **Pinning.** The paper commits on top of the pin touch no source path (see 4.2).
5. **X6 gap fill (found after the run).** `analyze` reports 39 of the 110 registered metrics, and `interval.gap_fill`
   is not among them. All 120 of its X6 values are missing. We record this as "not measurable through the command
   line", neither a pass nor a metric failure.
6. **X2 ceiling (found after the run).** Both arms met every scored constraint, so the paired test has no non-zero
   differences. We report a ceiling result and name the template prose as the cause.
7. **X4 procedure.** Because an edit replaces the whole score, a dangling
   reference to a nonexistent track or note cannot be expressed. The invalid-edit faults were instead an unallocated
   note id, a duplicate note id and a duplicate track id, across 10 invalid types fixed from the validator code
   before the run. Refusals with exit code 4 (`ws.command.param`) count as refused under the preregistered rule
   (an explicit refusal with `ok: false`); the stricter exit-5/7-only rate is reported beside it. The log stores full
   command output, because a short tail can cut off the refusal code. A harness smoke test ran once on a brief
   outside the X4 set before the recorded run, and no case was changed after it. Locked-track cases lock the target
   track first if needed (41 setup commits, all accepted).

### 4.6 Execution

The X1, X2, X3 and X5-X7 runs issued 1,096 commands (336 for X1/X2, 144 for X3 and 616 for X5-X7). All exited with
code 0. Each command is logged with its arguments and wall time. Total command wall time was about 27 seconds. X4
was scripted through the shipped `midigenesis_ws command` interface.

---

## 5. Results

All numbers in this section come from the run outputs listed in the artifact manifest. Metrics are diagnostics. None
of these results says anything about how the music sounds.

### 5.1 X1: Determinism (RQ20, RQ01, RQ03)

- `generate --prompt` repeated in a second process gave byte-identical MIDI in **72 of 72** (brief, seed) pairs
  (Wilson 95% interval 0.95-1.00).
- `mgl compile` of the 20 MGL fixtures at seeds 1-3 was byte-identical in **60 of 60** pairs (0.94-1.00).
- Canonical note events were identical in all of these pairs.
- Seed sensitivity: every one of the 24 briefs gave 3 distinct outputs for seeds 1-3.

This is determinism for one build, one input and one seed on one machine. It says nothing about other machines or
compilers, where missing dependencies and environment drift are measured leading causes of failed re-execution
(Trisovic et al. 2022; Pimentel et al. 2021), nor about LLM-dependent outputs, which are not deterministic even at
"deterministic" settings (Atil et al. 2024; Ouyang et al. 2025).

### 5.2 X2: Brief-constraint adherence, prose vs structured (RQ01, RQ17; offline path)

**Table 3.** X2 constraint satisfaction.

| Constraint | Prose arm | Structured arm |
|---|---|---|
| Tempo, key, metre (seed 1) | 24 of 24 (Wilson 0.86-1.00) | 24 of 24 (Wilson 0.86-1.00) |
| Metre, all seeds | 72 of 72 | fixed by the preset |
| Duration within ±10%, all seeds | 72 of 72 | not scored (no flag; preregistered) |
| Paired difference per brief | 0 for every brief | |
| Wilcoxon | no non-zero differences, p = 1 | |

Every scored constraint was met in both arms on all 24 briefs and 3 seeds. This is a **ceiling result**
(deviation 6). The offline parser fully reads the template prose, so X2 cannot tell explicit attributes from prose.
In the structured arm the durations are the preset defaults (for example 77.8 s for a 180 s request), and duration
was not scored there, as preregistered.

X2 does not show adherence for free-form prose or for LLM-written plans. The exploratory P1a pilot (Section 5.9)
found the opposite failure in the LLM plan path: a default `Tempo: 120 BPM` line overrode the tempo stated in the
prose. That defect has since been fixed in commit `115ed397`, after the pin.

### 5.3 X3: Parameter control (RQ16, RQ03)

**`density`** is exposed by 6 strategies, all `contour_*` lead engines. All 6 had Spearman ρ ≥ 0.8 between level and
notes per bar (ρ 0.88-0.89; Wilson 0.61-1.00). The response is a **step function**. Levels 0.4 and 0.6 gave identical
output in every strategy and seed, at about 3.3, then about 6.3, then about 9.4 notes per bar. In the tested range the
parameter therefore has 3 effective levels, not a continuous control.

**`energy`** (6 drum strategies; exploratory, deviation 2):
- Notes per bar: ρ ≥ 0.8 in only 1 of 6 (ρ 0.26-0.89). The changes are small; `drums_rock`, for example, went from 13.6
  to 14.6 notes per bar.
- Mean velocity: ρ ≥ 0.8 in 0 of 6.

Measured in isolated 8-bar previews, `energy` is a weak control of density and does not control velocity. Velocity
and timing carry performance variation (Gillick et al. 2019; Cancino-Chacón et al. 2018; Oore et al. 2020), so this
dimension is left uncontrolled by `energy`. A monotone response, where it exists, is not evidence that the change is
musically useful.

### 5.4 X4: Transactional edit safety (RQ07)

X4 used 8 workspaces (briefs B01-B08, prose arm, seed 1) and 10 cases per class per workspace. Every edit in every
class was the same velocity change to one note, so the classes differ only in their fault.

**Table 4.** X4 results.

| Class | n | Refused, state unchanged | Wilson 95% | Refusal |
|---|---|---|---|---|
| Stale base revision | 80 | 80 | 0.95-1.00 | exit 7 `ws.service.stale` (80) |
| Locked track | 80 | 80 | 0.95-1.00 | exit 7 `ws.service.locked` (80) |
| Invalid content | 80 | 80 | 0.95-1.00 | exit 4 `ws.command.param` (56), exit 5 `ws.envelope.ids` (24) |
| Control (valid edit) | 80 | 80 accepted, state changed | 0.95-1.00 | - |

All 41 lock-setup steps succeeded, and `validate` returned 0 for every workspace at the end. If only exit codes 5 and
7 counted as refusals, the invalid class would be 24 of 80. The 56 exit-4 cases return `ok: false` with an explicit
code, which meets the preregistered rule.

Scope: single process, sequential commands, one machine, command-line path only. Concurrent writers, crash recovery,
and the studio and MCP paths were not tested. Valid edits that a realistic user might make were not tested for false
refusals; the controls were all one kind of edit.

### 5.5 X5: Roundtrip compile → decompile → compile (RQ08)

**Table 5.** X5 results.

| Material | Identical canonical note events | Preserved fraction (median; minimum) |
|---|---|---|
| MGL-authored fixtures | 19 of 20 | 1.0; 0.993 |
| Projects made by `generate` | 2 of 24 | 0.954; 0.938 |
| All | 21 of 44 (Wilson 0.34-0.62) | |

In the one MGL exception (`02_long_watch`), 4 recorded engine tracks are kept as explicit notes, as the decompiler
reports. For `generate` projects, which were not written in MGL, the decompiler reports two kinds of loss: metadata
entries that the plan does not carry, and chords that span bar lines, which are split per bar. The roundtrip is near
lossless for plans the system writes and measurably lossy for engine-generated projects. In both cases the losses are
reported, not silent. Measuring loss after canonicalization follows score-diff and optical music recognition work,
where normalizing encodings to a canonical form makes differences countable (Foscarin et al. 2019; Hajic et al. 2016;
Mayer et al. 2024). Such counts only moderately track human-judged severity, and that work does not concern generator
roundtrips.

### 5.6 X6: Metric behaviour under predeclared perturbations (RQ13)

X6 replicates the tests of the earlier MG-287 study on new material: the 24 prose-arm pieces at seed 1. The
perturbations were tempo ×1.3, velocity ×0.82, transposition +5 semitones, and a within-track pitch shuffle (seed
20261203). A metric passes invariance if at least 90% of pieces change by at most 0.05. It passes known groups if at
least 70% of pieces are lower after the shuffle, with Wilcoxon p ≤ 0.05 (Holm over metrics) and r < 0.

**Table 6.** X6 results.

| metric | invariant to tempo / velocity / transpose (≥ 90% within 0.05) | shuffle: lower / n | mean change | r | Holm p | known-groups pass |
|---|---|---|---|---|---|---|
| melody.phrase_development | yes / yes / yes | 19/24 | -0.105 | -1.00 | < 0.001 | yes |
| melody.leap_recovery | yes / yes / yes | 22/24 | -0.128 | -0.93 | < 0.001 | yes |
| harmony.chord_tone_ratio | yes / yes / yes | 24/24 | -0.442 | -1.00 | < 0.001 | yes |
| melody.stepwise_ratio | yes / yes / yes | 24/24 | -0.256 | -1.00 | < 0.001 | yes |
| melody.motif_recurrence | yes / yes / yes | 24/24 | -0.223 | -1.00 | < 0.001 | yes |
| melody.interval_entropy | yes / yes / yes | 3/24 | **+0.078** | +0.83 | < 0.001 | no (rises) |
| rhythm.accent_alignment | yes / **no (11/24)** / yes | 0/24 | 0 | - | 1 | no (pitch-independent) |
| interval.gap_fill | not measurable through the CLI (39 of 110 metrics reported; deviation 5) | - | - | - | - | missing |

Readings:
- **Interval entropy** rises when pitches are shuffled, as an entropy measure should. Listing it among the metrics
  that "should drop" was a design error in our preregistration. We report it as it is.
- **Accent alignment** cannot change under a pitch shuffle, because it is a rhythm metric. It is not invariant to
  velocity scaling: 13 of 24 pieces moved by more than 0.05. In MG-287, its 36 pieces stayed within tolerance (maximum
  change 0.046). This replication is a partial failure for velocity invariance.
- **Agreement with MG-287:** leap recovery passes here but failed in MG-287 (19% lower). Phrase development passes
  here (79% lower) but narrowly failed there (69%). The material differs: here 24 genre presets, there 36 pieces in 3
  styles. This is consistent with metric distributions differing markedly across genres and corpora (Yang and Lerch
2020; Dong et al. 2020).

These are construct checks only. No metric here is a quality measure.

### 5.7 X7: Pareto vs a single score (RQ14)

For each brief, the pool was 10 prose-arm generations (seeds 1-10), scored on five objectives: chord-tone ratio,
motif recurrence, groove consistency, role separation, and the negative of register collisions.

- Non-dominated candidates per brief: median 8 of 10 (range 5-10).
- **Of the non-dominated candidates, a mean 0.68 lay outside the composite score's top 3** (cluster-bootstrap 95%
  interval 0.64-0.71).
- Against 200 random weightings per brief, the composite ranking had median Kendall τ 0.42. In 62% of draws τ was
  below 0.5.
- Pairwise objective correlations within a brief were near zero (median |ρ| ≤ 0.22). Mild conflict appeared only
  between chord-tone ratio and groove consistency (median ρ -0.22).

With weakly correlated objectives and only 10 seeds, nearly every candidate is non-dominated. The scalar top 3 keeps
a minority of the trade-off set, and the scalar ranking depends strongly on its weights. That supports reporting
trade-offs instead of one score. Musically relevant objectives can conflict (Freitas and Guimaraes 2011; Jaques et al.
2017), though here the conflict was mild, and nondominated selection returns a set of trade-off alternatives where a
weighted sum returns one point per weighting (Akhter et al. 2024; Freitas and Guimaraes 2011). It does not show that
Pareto search finds better music. Because most candidates are non-dominated, Pareto filtering is also of limited use
on pools this small; but see Allmendinger et al. (2022): with many objectives, dominance stops discriminating.

### 5.8 Earlier negative results

Two earlier computational studies in the repository ran under their own protocols, not under this paper's
preregistration. We report them because they are negative, and negative findings delimit hypotheses (Dacrema et al.
2019; Melis et al. 2018; Musgrave et al. 2020).

**MG-286 offline benchmark (tuning set, 0 USD).** Arm A1 (MGL with algorithmic critique) was compared with arm A0
(the earlier procedural generator) on the primary objective O3 (`longform.energy_arc_fit`). The mean difference was
-0.152 with r = -0.920, and the Holm-corrected test rejected the null. The direction was **opposite to the
preregistered hypothesis H2**. Removing critique (A2 vs A1) gave an O3 difference not distinguishable from zero.
Objectives O1 and O2 were unknown for the MGL arms because they had no chord map. The sealed holdout evaluation of
that protocol was never run.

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
optimization pressure, a proxy can rise while the target falls (Gao et al. 2023; Jaques et al. 2017), and the unknown
values above change how the remaining results can be read (Agarwal et al. 2021; Sterne et al. 2009).

### 5.9 Exploratory provider observations

The runs in this subsection are **exploratory**. They were not preregistered by this paper. Each used a single model
version, mostly **one run per cell**, and none is a matched comparison. They can show feasibility, failure modes,
cost and tool-use rates. They cannot support comparisons between models, between plan and notes, or between tools and
no tools.

**P1a pilot.** The product's AI song flow ran on four briefs from the earlier lab EP pilot.
- *Qwen 3.8-27b (local, 0 USD; before engineering proposal EP-25):*
  - 2 of 4 plans were refused after one repair turn. One had seven duplicate-name errors; the other ran out of MIDI
    channels.
  - 0 of 2 accepted songs used the briefed tempo; both used 120 BPM. The plan prompt added a default
    `Tempo: 120 BPM` line when no structured tempo was given, and the model followed it over the prose.
  - There were 0 role tool calls, and reasoning was 94% of output tokens.
  - Both songs hit their target length at the tempo they used.
- *Claude Opus 5.5 (effort medium; after EP-25):* 2 of 2 plans were accepted on the first attempt, at the briefed
  tempo and length. The two songs used 31 and 36 role tool calls and cost 1.21 USD together.

The two arms differ in model, in the prompt fix (before or after EP-25) and in settings. They must not be read as a
Claude-vs-Qwen comparison.

**Earlier engineering runs** (owner-approved, read from logs; total Claude spend about 62.24 USD):
- *MG-286 real arms (one sample per cell, matched subset of tuning prompts):* Claude direct MGL 54 accepted and 2
  failed; Claude with 2 MGL tools 55 accepted and 0 failed, with 86 tool calls; Qwen direct 46 and 13; Qwen with tools
  28 and 30.
- *MG-375 (140 full-song windows):* at effort low, Claude made **0 tool calls** in the tool-use variant (132 merged,
  2 quarantined, 6 failed). Qwen merged 104 of 140 plan-only windows and 70 of 140 tool-use windows (391 tool calls),
  with failures mostly from output cut off by reasoning. At effort medium with 10 curated tools, Claude merged 140 of
  140 in both variants; tool use made 520 calls and cost 2.3 times as much (21.72 vs 9.46 USD). One run per variant.
- *MG-607 (connect plus one AI song each):* Claude made 22 role calls and 35 tool calls, applied 1 proposal, and
  produced **20 bars for a 60-second brief**. Qwen made 10 requests and 0 tool calls, applied 2 proposals and produced
  30 bars; 7,524 of its 8,208 output tokens were reasoning.

Two failure modes recur in these logs: plans refused by deterministic checks, and brief attributes lost between brief
and plan. Tool use depends strongly on settings. An exploratory MCP trial also found the diagnosis tool misleading on
2 of 4 songs. Tool observations can ground a model's reasoning in computed facts and reduce hallucinated claims, but
this was shown for search, calculators and interpreters, not for note inspection (Yao et al. 2023; Gou et al. 2024;
Schick et al. 2023). Recorded action-observation traces let failures like these be classified by inspection, although
automated attribution to a specific step is still unreliable (Cemri et al. 2025; Zhang et al. 2025). None of this
tests whether tools help.

---

## 6. Blocked and deferred arms

The preregistration lists eight arms that this paper could not run. Five need provider calls or a product feature.
Three are deferred.

**Table 7.** Blocked and deferred arms.

| Arm | Status | What is needed to run it |
|---|---|---|
| RQ01: direct-notation LLM vs MGL plus engines vs engines only | Blocked (provider) | An owner-approved provider cap; matched briefs, model versions, token budgets and repair turns per arm; the existing direct-notes path (8-bar windows) as the comparison arm; brief adherence scored as in X2 but on free-form prose |
| RQ04: role agents vs a single generalist | Blocked (provider) | A cap; budget-matched single-agent and uncoordinated-role baselines (published role gains were not budget-matched: Deng et al. 2024; Qian et al. 2024); ideally the coordinator running more than 9 of the 20 roles |
| RQ05: LLM tool-grounded diagnosis | Blocked (provider) | A cap; offline seeded faults (constructible now); three arms: no tools, precomputed facts, tool calls; scoring of supported vs unsupported diagnoses |
| RQ11: matched Claude vs Qwen | Blocked (provider and LM Studio time) | A cap and local compute time; pinned model versions; one prompt contract with multiple prompt variants (Liang et al. 2023; Biderman et al. 2024); several runs per cell |
| RQ18: album-level shared plan | Blocked (product) | An album layer in the product (none exists), then a provider cap for the shared-plan arm; lab-script checks on authored plans are possible offline |
| RQ09: persistence under crash injection | Deferred | A paper harness for crash injection and archive roundtrip beyond the existing repository tests, which we cite as tests, not as paper experiments |
| RQ10: network boundary | Deferred | A traffic-capture setup around the command line and MCP server, with canary payloads; even then, no privacy guarantee |
| RQ19: originality screening error rates | Deferred | A command-line or harness entry point to the core screening (a product change), synthetic positive and negative controls, and lawful reference material |

In the existing logs, any comparison across these arms is confounded by model, settings, prompt version and run
count. We therefore report them only as exploratory observations (Section 5.9).

---

## 7. Threats to validity

### 7.1 Construct validity

- **Metrics are proxies.** Every outcome in X3, X6 and X7 is a symbolic metric. MG-287 and X6 show that several of
  them fail construct checks, and two are gameable. Metrics capture selected constructs only (Yang and Lerch 2020;
  Lerch et al. 2025), and no metric was validated against listeners.
- **The preregistration contained a construct error.** We expected interval entropy to drop under pitch shuffle; it
  rises, as an entropy measure should.
- **Circularity.** Chord context defines measurable pitch relations (Yeh et al. 2021; Choi et al. 2021), but measures
  such as chord-tone ratio and motif recurrence can rise because a plan or engine hard-codes them, not because the
  music has the property a listener would recognize.
- **Brief adherence was scored on stated attributes only** (tempo, key, metre, duration). Sections, requested chords
  and structure were in scope but were not scored in X2.

### 7.2 Internal validity

- **X2 ceiling.** Template prose made the offline parser's task trivial. The equal result says nothing about
  structured vs prose input in general.
- **X4 refusal codes.** The primary refusal rate counts exit-4 parameter errors, which the preregistered rule allows.
  The stricter exit-5/7 rate for invalid content is 24 of 80.
- **X4 fault substitution.** Dangling references could not be expressed, so we used unallocated and duplicate ids.
  These are a narrower fault set than preregistered.
- **Analyzer limits.** The analyzer reads only the first lead track, and theme recurrence reads 0 for MGL songs.
  Metrics on multi-lead pieces may miss material.

### 7.3 External validity

- **One machine, one build, one compiler.** X1 says nothing about other platforms; missing dependencies and
  environment drift are measured leading causes of failed re-execution (Trisovic et al. 2022; Samuel and Mietchen
  2024).
- **Offline path only.** No X experiment involved a language model. The LLM-planning part of the architecture is
  covered only by exploratory logs.
- **Material.** The briefs sample 24 of 52 presets with template prose. The MGL fixtures were written by one research
  session. Neither set represents real users' requests.
- **Small pools.** X7 used 10 candidates per brief.

### 7.4 Conclusion validity

- Several endpoints are descriptive with Wilson intervals and no test, as preregistered.
- X3 has only 6 strategies per parameter, so its Wilson intervals are wide (0.61-1.00).
- Exploratory provider runs have one run per cell and cannot support inference.

---

## 8. Limitations

1. **Single machine.** All runs used one Windows 11 machine, one MSVC build and Qt 6.11.1.
2. **Template briefs caused the X2 ceiling.** A paraphrase or free-form follow-up would be exploratory and is not
   reported here.
3. **Metric construct issues.** Interval entropy was misclassified in the preregistration. Accent alignment failed
   velocity invariance. Earlier, leap recovery and accent alignment were gameable.
4. **Gap fill not exposed.** The command line reports 39 of the 110 registered metrics, so `interval.gap_fill` (and 70
   others) could not be measured without an in-process harness, which this paper does not add.
5. **X4 scope.** Single process, sequential commands, command-line path only. No concurrent writers, crash
   recovery, studio or MCP path.
6. **No false-refusal measure.** We measured protection, not completion. SeraEdit's abstract and IteraSong both report
   a completion or safe-task measure; our lack of one is a gap, not a strength. That refused proposals leave accepted
   state unchanged follows from deferred-update designs (Kung and Robinson 1981; Bernstein et al. 1987); it says
   nothing about how often valid work is refused.
7. **Literature is mostly indirect.** The reasons for transactional edits (C07) and persistence (C09) rest on
   transaction, recovery and groupware literature by analogy. The provider layer (C11) is design rationale. For role
   specialization (C04), the only in-domain comparison found is contrary (Xing, Plaat and van Stein 2025), and no
   supporting study was found for the reason that staged workflows make failures attributable to a stage or role.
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

---

## 9. Claims this paper does not make

- **No better music, quality, coherence or creativity,** in absolute terms or against any system in Table 1. No
  listening test was run. No matched comparison with ComposerX, CoComposer, ByteComposer, Libretto, Text2Score or
  IteraSong was run.
- **Not that a plan language beats direct LLM notes.** The RQ01 arm is blocked. X2 hit a ceiling and had no LLM arm.
  Published evidence for plan-then-execute (Text2Score, MuseCoco) concerns trained executors and other
  representations.
- **Not that roles help.** RQ04 is blocked, only 9 of 20 roles run, and the in-domain contrary result (CoComposer,
  Table 2) stands.
- **Not "first" anything:** not the first MCP music system (IteraSong and DAWZY predate us), the first transactional
  music editor (IteraSong, SeraEdit), the first LLM-plan-plus-generator design (ByteComposer, Text2Score), the first
  local-model music agent (WeaveMuse), or the first open multitrack LLM composer. Our statements are limited to the
  eleven works in Section 2.
- **Not that tools improve outcomes.** Tool use ranged from 0 to 520 calls with settings, LLM tool-grounded diagnosis
  is blocked, and the diagnosis tool misled on 2 of 4 songs in an exploratory trial.
- **Not that metrics measure quality.** X6 and MG-287 are construct checks with failures. X7 shows that trade-offs
  exist, not that Pareto selection picks better pieces.
- **Not cross-machine or LLM-level determinism.** X1 covers one build, one machine and fixed inputs.
- **Not a privacy guarantee.** There is no traffic capture; RQ10 is deferred.
- **Not edit safety beyond X4.** X4 covered single-process, sequential command-line edits, with no false-refusal
  measure.
- **Not originality or legal non-infringement.** Similarity measures can flag possible overlap (Yin et al. 2022;
  Malandrino et al. 2022; Velardo et al. 2016). Screening exists in the core but was not tested here.

---

## 10. Conclusion

MidiGenesis separates what a language model writes (a typed plan) from what produces the notes (seeded engines), and
it puts every change through one revisioned workspace. On its offline path, at one pinned build on one machine, this
separation gave byte-identical reproduction (X1), refused every injected stale, locked and invalid edit while
accepting valid controls (X4), and roundtripped system-written plans almost without loss (X5). The same experiments
also show the limits. Our briefs were too regular to test adherence (X2). A density parameter was a three-step
switch and an energy parameter barely acted (X3). Engine-generated projects lost material on roundtrip (X5). Several
metrics failed construct checks (X6, MG-287). A single composite score hid most of the trade-off set and depended on
its weights (X7). An earlier benchmark went against its own hypothesis (MG-286).

The paper does not test the questions that matter most for an LLM-first composition tool: whether plans beat notes,
whether roles or tools help, and how models compare. Those arms are specified and blocked. The system's
deterministic offline path makes them cheaper to run cleanly when a budget exists, because everything after the
model's output can be replayed exactly. Pinning and archiving a complete environment addresses a leading cause of
failed re-execution, though not data, path or nondeterminism failures (Trisovic et al. 2022; Pimentel et al. 2021),
and available code, documented settings and recorded derivation trails let reviewers inspect how results were
produced (Pineau et al. 2021; Raji et al. 2020).

### Future work

1. Run the blocked provider arms (RQ01, RQ04, RQ05, RQ11) under an approved cap, with matched budgets, several runs
   per cell and pinned model versions.
2. Replace template briefs with paraphrased and free-form briefs, scoring sections and requested chords as well.
3. Add an in-process metric harness so all 110 metrics, including gap fill, can be measured; fix the interval-entropy
   direction in future preregistrations.
4. Extend X4 to concurrent writers, crash injection, the MCP and studio paths, and a false-refusal measure on
   realistic valid edits.
5. Run the deferred tests: traffic capture (RQ10), crash injection and archive roundtrip (RQ09), and originality
   screening error rates (RQ19).
6. Repeat X1 across machines and compilers.
7. Read SeraEdit in full and M6(GPT)3 and MusicAgent in full, and update the comparison.

---

## Artifact availability

Source, scripts, briefs, preregistration, deviations, manifest and run logs: [repository URL withheld for review],
pinned commit `6e97dd06`. Run outputs are stored outside version control and identified by the hashes in
`artifact-manifest.json`. The repository is MIT-licensed. The release tag is on hold.

## Statement on AI assistance

[To be written by the authors to the target venue's policy.]

## References

Literature entries come from `bibliography.bib` (generated from the verified evidence register); a citation in the
text is used only for a reason where that work is a counted link, except where marked "but see" (contrary evidence).
Entries marked "(identity from novelty-matrix.md)" or "(identity from counterarguments.md)" are not in
`bibliography.bib`; their identifiers come from those files. **Preprint** marks works whose recorded venue is an arXiv
preprint. Venue notes in parentheses are the provenance notes recorded in the bibliography.

- Rishabh Agarwal, Max Schwarzer, Pablo Samuel Castro, Aaron Courville and Marc G. Bellemare (2021). Deep Reinforcement Learning at the Edge of the Statistical Precipice. NeurIPS 2021 (arXiv v4 read). arXiv:2108.13264.
- Kat R. Agres, Adyasha Dash and Phoebe Chua (2023). AffectMachine-Classical: a novel system for generating affective classical music. Frontiers in Psychology 14:1158172. doi:10.3389/fpsyg.2023.1158172.
- Junaid Akhter, Paul David Faehrmann, Konstantin Sonntag, Sebastian Peitz and Daniel Schwietert (2024). Common pitfalls to avoid while using multiobjective optimization in machine learning. arXiv preprint v2 (2025). arXiv:2405.01480. **Preprint.**
- Allmendinger, Jaszkiewicz, Liefooghe and Tammer (2022). What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization. Computers & Operations Research 145, 105857. arXiv:2106.03275 (v1 read). Contrary evidence, not a counted link. (identity from counterarguments.md)
- Berk Atil, Sarp Aykent, Alexa Chittams, Lisheng Fu, Rebecca J. Passonneau, Evan Radcliffe, et al. (2024). Non-Determinism of "Deterministic" LLM Settings. arXiv preprint (v5); publication venue not verified. arXiv:2408.04667. **Preprint.**
- Hal Berenson, Phil Bernstein, Jim Gray, Jim Melton, Elizabeth O'Neil and Patrick O'Neil (1995). A critique of ANSI SQL isolation levels. Proceedings of the 1995 ACM SIGMOD International Conference on Management of Data, pp. 1-10. doi:10.1145/223784.223785; arXiv:cs/0701157.
- Philip A. Bernstein, Vassos Hadzilacos and Nathan Goodman (1987). Concurrency Control and Recovery in Database Systems (Chapter 6, Centralized Recovery). Addison-Wesley, Reading MA (book; author-hosted free copy at Microsoft Research). https://www.microsoft.com/en-us/research/people/philbe/book/.
- Bhandari et al. (2026). Text2Score: Generating Sheet Music From Textual Prompts. arXiv preprint. arXiv:2605.13431v2. **Preprint.** (identity from novelty-matrix.md)
- Stella Biderman, Hailey Schoelkopf, Lintang Sutawika, Leo Gao, Jonathan Tow, Baber Abbasi, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint (v3, 31 May 2026). arXiv:2405.14782. **Preprint.**
- Andrew D. Birrell and Bruce Jay Nelson (1984). Implementing remote procedure calls. ACM Transactions on Computer Systems 2(1):39-59. doi:10.1145/2080.357392.
- Carlos E. Cancino-Chacón, Maarten Grachten, Werner Goebl and Gerhard Widmer (2018). Computational Models of Expressive Music Performance: A Comprehensive and Critical Review. Frontiers in Digital Humanities 5:25. doi:10.3389/fdigh.2018.00025.
- Mert Cemri, Melissa Z. Pan, Shuyi Yang, Lakshya A. Agrawal, Bhavya Chopra, Rishabh Tiwari, et al. (2025). Why Do Multi-Agent LLM Systems Fail? NeurIPS 2025 Datasets and Benchmarks Track (per arXiv v3 PDF footer). arXiv:2503.13657.
- Lingjiao Chen, Matei Zaharia and James Zou (2024). FrugalGPT: How to Use Large Language Models While Reducing Cost and Improving Performance. Transactions on Machine Learning Research (per OpenAlex locations). arXiv:2305.05176.
- Kyoyun Choi, Jonggwon Park, Wan Heo, Sungwook Jeon and Jonghun Park (2021). Chord Conditioned Melody Generation With Transformer Based Decoders. IEEE Access 9:42071-42080. doi:10.1109/access.2021.3065831.
- Maurizio Ferrari Dacrema, Paolo Cremonesi and Dietmar Jannach (2019). Are we really making much progress? A worrying analysis of recent neural recommendation approaches. Proceedings of the 13th ACM Conference on Recommender Systems, pp. 101-109. doi:10.1145/3298689.3347058; arXiv:1907.06902.
- Shuqi Dai, Huan Zhang and Roger B. Dannenberg (2020). Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music. arXiv preprint (venue not verified; an extended journal article by the same authors, Music & Science 7, 2024, doi:10.1177/20592043241234758, could not be read: publisher bot check). arXiv:2010.07518. **Preprint.**
- Shuqi Dai, Zeyu Jin, Celso Gomes and Roger B. Dannenberg (2021). Controllable deep melody generation via hierarchical music structure representation. Proceedings of the 22nd International Society for Music Information Retrieval Conference (ISMIR 2021). doi:10.5281/zenodo.5574609; arXiv:2109.00663.
- Shuqi Dai, Huiran Yu and Roger B. Dannenberg (2022). What is missing in deep music generation? A study of repetition and structure in popular music. Proceedings of the 23rd International Society for Music Information Retrieval Conference (ISMIR 2022), per arXiv comment. arXiv:2209.00182.
- Edoardo Debenedetti, Ilia Shumailov, Tianqi Fan, Jamie Hayes, Nicholas Carlini, Daniel Fabian, et al. (2025). Defeating Prompt Injections by Design. arXiv preprint (cs.CR), v2. arXiv:2503.18813. **Preprint.**
- Qixin Deng, Qikai Yang, Ruibin Yuan, Yipeng Huang, Yi Wang, Xubo Liu, et al. (2024). ComposerX: Multi-Agent Symbolic Music Composition with LLMs. Proceedings of the 25th International Society for Music Information Retrieval Conference (ISMIR 2024), San Francisco, p. 670 (Zenodo record 14877425). doi:10.5281/zenodo.14877425; arXiv:2404.18081.
- Hao-Wen Dong, Ke Chen, Julian McAuley and Taylor Berg-Kirkpatrick (2020). MusPy: A Toolkit for Symbolic Music Generation. Proceedings of the 21st International Society for Music Information Retrieval Conference (ISMIR 2020), Montreal, pp. 101-108. doi:10.5281/zenodo.4245380; arXiv:2008.01951.
- Yihong Dong, Xue Jiang, Zhi Jin and Ge Li (2024). Self-collaboration Code Generation via ChatGPT. ACM Transactions on Software Engineering and Methodology 33(7), pp. 1-38. doi:10.1145/3672459; arXiv:2304.07590.
- Yilun Du, Shuang Li, Antonio Torralba, Joshua B. Tenenbaum and Igor Mordatch (2024). Improving Factuality and Reasoning in Language Models through Multiagent Debate. ICML 2024 (per OpenAlex locations). arXiv:2305.14325.
- Elkins et al. (2025). DAWZY: A New Addition to AI powered "Human in the Loop" Music Co-creation. NeurIPS 2025 AI for Music workshop. arXiv:2512.03289v1. **Preprint.** (identity from novelty-matrix.md)
- C. A. Ellis and S. J. Gibbs (1989). Concurrency control in groupware systems. Proceedings of the 1989 ACM SIGMOD International Conference on Management of Data, pp. 399-407. doi:10.1145/67544.66963.
- E. N. (Mootaz) Elnozahy, Lorenzo Alvisi, Yi-Min Wang and David B. Johnson (2002). A survey of rollback-recovery protocols in message-passing systems. ACM Computing Surveys 34(3):375-408. doi:10.1145/568522.568525.
- Jose David Fernández and Francisco Vico (2013). AI Methods in Algorithmic Composition: A Comprehensive Survey. Journal of Artificial Intelligence Research 48:513-582. doi:10.1613/jair.3908; arXiv:1402.0585.
- Francesco Foscarin, Florent Jacquemard and Raphael Fournier-S'niehotta (2019). A diff procedure for music score files. 6th International Conference on Digital Libraries for Musicology (DLfM 2019), pp. 58-64. doi:10.1145/3358664.3358671.
- A. R. R. Freitas and F. G. Guimaraes (2011). Melody Harmonization in Evolutionary Music Using Multiobjective Genetic Algorithms. Proceedings of the Sound and Music Computing Conference (SMC 2011); Zenodo record 849964. doi:10.5281/zenodo.849964.
- Leo Gao, John Schulman and Jacob Hilton (2023). Scaling Laws for Reward Model Overoptimization. ICML 2023 (per OpenAlex W4307001524; arXiv v1 read). arXiv:2210.10760.
- Gao (2026). SeraEdit: Scoped and validated language-guided MusicXML editing. SoftwareX 36, 103158. doi:10.1016/j.softx.2026.103158. Read as abstract only. (identity from novelty-matrix.md)
- Jon Gillick, Adam Roberts, Jesse Engel, Douglas Eck and David Bamman (2019). Learning to Groove with Inverse Sequence Transformations. Proceedings of the 36th International Conference on Machine Learning (ICML), PMLR 97. arXiv:1905.06118.
- Zhibin Gou, Zhihong Shao, Yeyun Gong, Yelong Shen, Yujiu Yang, Nan Duan, et al. (2024). CRITIC: Large Language Models Can Self-Correct with Tool-Interactive Critiquing. ICLR 2024 (per arXiv comment). arXiv:2305.11738.
- J. N. Gray, R. A. Lorie, G. R. Putzolu and I. L. Traiger (1976). Granularity of Locks and Degrees of Consistency in a Shared Data Base. Modelling in Data Base Management Systems (G. M. Nijssen, ed.), North-Holland, pp. 365ff. https://www.cs.purdue.edu/homes/bb/cs542-20Spr/readings/cc/granularity-locks.pdf.
- Jim Gray (1981). The Transaction Concept: Virtues and Limitations. Proceedings of the 7th International Conference on Very Large Data Bases (VLDB 1981); author copy Tandem TR 81.3. https://jimgray.azurewebsites.net/papers/thetransactionconcept.pdf.
- Saul Greenberg and David Marwood (1994). Real time groupware as a distributed system: concurrency control and its effect on the interface. Proceedings of the 1994 ACM Conference on Computer Supported Cooperative Work (CSCW), pp. 207-217. doi:10.1145/192844.193011.
- Kai Greshake, Sahar Abdelnabi, Shailesh Mishra, Christoph Endres, Thorsten Holz and Mario Fritz (2023). Not What You've Signed Up For: Compromising Real-World LLM-Integrated Applications with Indirect Prompt Injection. Proceedings of the 16th ACM Workshop on Artificial Intelligence and Security (AISec 2023), pp. 79-90. doi:10.1145/3605764.3623985; arXiv:2302.12173.
- Gaëtan Hadjeres, François Pachet and Frank Nielsen (2017). DeepBach: a Steerable Model for Bach Chorales Generation. Proceedings of the 34th International Conference on Machine Learning (ICML), PMLR 70:1362-1371. arXiv:1612.01010.
- Theo Haerder and Andreas Reuter (1983). Principles of transaction-oriented database recovery. ACM Computing Surveys 15(4):287-317. doi:10.1145/289.291.
- Jan Hajic jr., Jiri Novotny, Pavel Pecina and Jaroslav Pokorny (2016). Further Steps Towards a Standard Testbed for Optical Music Recognition. Proceedings of the 17th International Society for Music Information Retrieval Conference (ISMIR 2016), New York, pp. 157-163. doi:10.5281/zenodo.1418160.
- Tingxu Han, Zhenting Wang, Chunrong Fang, Shiyu Zhao, Shiqing Ma and Zhenyu Chen (2025). Token-Budget-Aware LLM Reasoning. Findings of ACL 2025 (per OpenAlex; arXiv v6 read). doi:10.18653/v1/2025.findings-acl.1274; arXiv:2412.18547.
- Dorien Herremans, Ching-Hua Chuan and Elaine Chew (2017). A Functional Taxonomy of Music Generation Systems. ACM Computing Surveys 50(5):69:1-69:30. doi:10.1145/3108242; arXiv:1812.04186.
- Dorien Herremans and Elaine Chew (2019). MorpheuS: Generating Structured Music with Constrained Patterns and Tension. IEEE Transactions on Affective Computing 10(4):510-523. doi:10.1109/TAFFC.2017.2737984; arXiv:1812.04832.
- Jaap-Henk Hoepman (2014). Privacy Design Strategies. IFIP Advances in Information and Communication Technology (IFIP SEC 2014), pp. 446-459. doi:10.1007/978-3-642-55415-5_38; arXiv:1210.6621.
- Jie Huang, Xinyun Chen, Swaroop Mishra, Huaixiu Steven Zheng, Adams Wei Yu, Xinying Song, et al. (2024). Large Language Models Cannot Self-Correct Reasoning Yet. ICLR 2024 (per PDF header). arXiv:2310.01798.
- Natasha Jaques, Shixiang Gu, Dzmitry Bahdanau, Jose Miguel Hernandez-Lobato, Richard E. Turner and Douglas Eck (2017). Sequence Tutor: Conservative Fine-Tuning of Sequence Generation Models with KL-control. ICML 2017, PMLR 70 (per arXiv v9 footer). arXiv:1611.02796.
- Sayash Kapoor, Benedikt Stroebl, Zachary S. Siegel, Nitya Nadgir and Arvind Narayanan (2025). AI Agents That Matter. Transactions on Machine Learning Research (per OpenAlex locations). arXiv:2407.01502.
- Karystinaios (2025). WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation. ISMIR 2025 / LLM4MA. arXiv:2509.11183v1. **Preprint.** (identity from novelty-matrix.md)
- Martin Kleppmann, Adam Wiggins, Peter van Hardenberg and Mark McGranaghan (2019). Local-first software: you own your data, in spite of the cloud. Proceedings of the 2019 ACM SIGPLAN International Symposium on New Ideas, New Paradigms, and Reflections on Programming and Software (Onward! 2019), pp. 154-178. doi:10.1145/3359591.3359737.
- H. T. Kung and John T. Robinson (1981). On optimistic methods for concurrency control. ACM Transactions on Database Systems 6(2):213-226. doi:10.1145/319566.319567.
- Alexander Lerch, Claire Arthur, Nick Bryan-Kinns, Corey Ford, Qianyi Sun and Ashvala Vinay (2025). Survey on the Evaluation of Generative Models in Music. ACM Computing Surveys 58(4):1-36. doi:10.1145/3769106; arXiv:2506.05104.
- Percy Liang, Rishi Bommasani, Tony Lee, Dimitris Tsipras, Dilara Soylu, Michihiro Yasunaga, et al. (2023). Holistic Evaluation of Language Models. Transactions on Machine Learning Research (08/2023). arXiv:2211.09110.
- Liang et al. (2024). ByteComposer: a Human-like Melody Composition Method based on Language Model Agent. arXiv preprint. arXiv:2402.17785v2. **Preprint.** (identity from novelty-matrix.md)
- Peiling Lu, Xin Xu, Chenfei Kang, Botao Yu, Chengyi Xing, Xu Tan, et al. (2023). MuseCoco: Generating Symbolic Music from Text. arXiv preprint. arXiv:2306.00110. **Preprint.**
- Lu et al. (2026). IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW. arXiv preprint (AAAI demo format). arXiv:2611.29225v1. **Preprint.** (identity from novelty-matrix.md)
- Michael Maddox, David Goehring, Aaron J. Elmore, Samuel Madden, Aditya Parameswaran and Amol Deshpande (2016). Decibel: The Relational Dataset Branching System. Proceedings of the VLDB Endowment 9(9):624-635. doi:10.14778/2947618.2947619.
- Delfina Malandrino, Roberto De Prisco, Mario Ianulardo and Rocco Zaccagnino (2022). An adaptive meta-heuristic for music plagiarism detection based on text similarity and clustering. Data Mining and Knowledge Discovery 36:1301-1334. doi:10.1007/s10618-022-00835-2.
- Jiri Mayer, Milan Straka, Jan Hajic jr. and Pavel Pecina (2024). Practical End-to-End Optical Music Recognition for Pianoform Music. Document Analysis and Recognition - ICDAR 2024, Lecture Notes in Computer Science, pp. 55-73 (read: arXiv 2403.13763v1). doi:10.1007/978-3-031-70552-6_4; arXiv:2403.13763.
- Gabor Melis, Chris Dyer and Phil Blunsom (2018). On the State of the Art of Evaluation in Neural Language Models. 6th International Conference on Learning Representations (ICLR 2018), OpenReview forum ByJHuTgA- (read: arXiv v2). arXiv:1707.05589.
- Kevin Musgrave, Serge Belongie and Ser-Nam Lim (2020). A Metric Learning Reality Check. ECCV 2020, Lecture Notes in Computer Science, pp. 681-699. doi:10.1007/978-3-030-58595-2_41; arXiv:2003.08505.
- Daiki Naruse, Tomoyuki Takahata, Yusuke Mukuta and Tatsuya Harada (2022). Pop Music Generation with Controllable Phrase Lengths. Proceedings of the 23rd International Society for Music Information Retrieval Conference (ISMIR 2022), Bengaluru, pp.125-131. doi:10.5281/zenodo.7316611.
- Theo X. Olausson, Jeevana Priya Inala, Chenglong Wang, Jianfeng Gao and Armando Solar-Lezama (2024). Is Self-Repair a Silver Bullet for Code Generation? ICLR 2024 (per arXiv comment). arXiv:2306.09896.
- Sageev Oore, Ian Simon, Sander Dieleman, Douglas Eck and Karen Simonyan (2020). This time with feeling: learning expressive musical performance. Neural Computing and Applications 32:955-967 (online 2018). doi:10.1007/s00521-018-3758-9; arXiv:1808.03715.
- Shuyin Ouyang, Jie M. Zhang, Mark Harman and Meng Wang (2025). An Empirical Study of the Non-Determinism of ChatGPT in Code Generation. ACM Transactions on Software Engineering and Methodology 34(2):1-28. doi:10.1145/3697010; arXiv:2308.02828.
- Thanumalayan Sankaranarayana Pillai, Vijay Chidambaram, Ramnatthan Alagappan, Samer Al-Kiswany, Andrea C. Arpaci-Dusseau and Remzi H. Arpaci-Dusseau (2014). All File Systems Are Not Created Equal: On the Complexity of Crafting Crash-Consistent Applications. 11th USENIX Symposium on Operating Systems Design and Implementation (OSDI 2014). https://research.cs.wisc.edu/adsl/Publications/alice-osdi14.pdf.
- Joao Felipe Pimentel, Leonardo Murta, Vanessa Braganholo and Juliana Freire (2021). Understanding and improving the quality and reproducibility of Jupyter notebooks. Empirical Software Engineering 26(4), article 65. doi:10.1007/s10664-021-09961-9.
- Joelle Pineau, Philippe Vincent-Lamarre, Koustuv Sinha, Vincent Lariviere, Alina Beygelzimer, Florence d'Alche-Buc, et al. (2021). Improving Reproducibility in Machine Learning Research (A Report from the NeurIPS 2019 Reproducibility Program). Journal of Machine Learning Research 22(164):1-20 (read: arXiv 2003.12206). arXiv:2003.12206.
- Gabriel Poesia, Oleksandr Polozov, Vu Le, Ashish Tiwari, Gustavo Soares, Christopher Meek, et al. (2022). Synchromesh: Reliable code generation from pre-trained language models. ICLR 2022 (per OpenAlex location). arXiv:2201.11227.
- Chen Qian, Wei Liu, Hongzhang Liu, Nuo Chen, Yufan Dang, Jiahao Li, et al. (2024). ChatDev: Communicative Agents for Software Development. Proceedings of the 62nd Annual Meeting of the ACL (Volume 1: Long Papers), pp. 15174-15186. doi:10.18653/v1/2024.acl-long.810; arXiv:2307.07924.
- Inioluwa Deborah Raji, Andrew Smart, Rebecca N. White, Margaret Mitchell, Timnit Gebru, Ben Hutchinson, et al. (2020). Closing the AI accountability gap: defining an end-to-end framework for internal algorithmic auditing. Proceedings of the 2020 Conference on Fairness, Accountability, and Transparency (FAT*), pp. 33-44. doi:10.1145/3351095.3372873; arXiv:2001.00973.
- Ganesan Ramalingam and Kapil Vaswani (2013). Fault tolerance via idempotence. Proceedings of the 40th ACM SIGPLAN-SIGACT Symposium on Principles of Programming Languages (POPL 2013), pp. 249-262. doi:10.1145/2429069.2429100.
- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Generating Symbolic Music with Fine-Grained Artistic Control. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.
- J.H. Saltzer and M.D. Schroeder (1975). The protection of information in computer systems. Proceedings of the IEEE 63(9):1278-1308. doi:10.1109/PROC.1975.9939.
- Sheeba Samuel and Daniel Mietchen (2024). Computational reproducibility of Jupyter notebooks from biomedical publications. GigaScience 13, giad113. doi:10.1093/gigascience/giad113; arXiv:2209.04308.
- Timo Schick, Jane Dwivedi-Yu, Roberto Dessì, Roberta Raileanu, Maria Lomeli, Luke Zettlemoyer, et al. (2023). Toolformer: Language Models Can Teach Themselves to Use Tools. NeurIPS 2023 (per OpenAlex locations). arXiv:2302.04761.
- Torsten Scholak, Nathan Schucher and Dzmitry Bahdanau (2021). PICARD: Parsing Incrementally for Constrained Auto-Regressive Decoding from Language Models. Proceedings of the 2021 Conference on Empirical Methods in Natural Language Processing (EMNLP). doi:10.18653/v1/2021.emnlp-main.779; arXiv:2109.05093.
- Yi-Jen Shih, Shih-Lun Wu, Frank Zalkow, Meinard Müller and Yi-Hsuan Yang (2023). Theme Transformer: Symbolic Music Generation With Theme-Conditioned Transformer. IEEE Transactions on Multimedia. doi:10.1109/tmm.2022.3161851; arXiv:2111.04093.
- Sarah Spiekermann and Lorrie Faith Cranor (2009). Engineering Privacy. IEEE Transactions on Software Engineering 35(1):67-82. doi:10.1109/TSE.2008.88.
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
- Yu et al. (2023). MusicAgent. EMNLP 2023 system demonstrations. arXiv:2310.11954. Only pp. 1-4 skimmed. (identity from novelty-matrix.md)
- Ruibin Yuan, Hanfeng Lin, Yi Wang, Zeyue Tian, Shangda Wu, Tianhao Shen, et al. (2024). ChatMusician: Understanding and Generating Music Intrinsically with LLM. Findings of the Association for Computational Linguistics: ACL 2024, pages 6252-6271 (Bangkok, Thailand). doi:10.18653/v1/2024.findings-acl.373; arXiv:2402.16153.
- Zhiping Zhang, Michelle Jia, Hao-Ping (Hank) Lee, Bingsheng Yao, Sauvik Das, Ada Lerner, et al. (2024). 'It's a Fair Game', or Is It? Examining How Users Navigate Disclosure Risks and Benefits When Using LLM-Based Conversational Agents. Proceedings of the CHI Conference on Human Factors in Computing Systems (CHI 2024), pp. 1-26. doi:10.1145/3613904.3642385; arXiv:2309.11653.
- Shaokun Zhang, Ming Yin, Jieyu Zhang, Jiale Liu, Zhiguang Han, Jingyang Zhang, et al. (2025). Which Agent Causes Task Failures and When? On Automated Failure Attribution of LLM Multi-Agent Systems. Proceedings of the 42nd ICML (per arXiv camera-ready PDF). arXiv:2505.00212.
- Yi Zou, Pei Zou, Yi Zhao, Kaixiang Zhang, Ran Zhang and Xiaorui Wang (2022). MELONS: Generating Melody With Long-Term Structure Using Transformers And Structure Graph. ICASSP 2022 - 2022 IEEE International Conference on Acoustics, Speech and Signal Processing, pp.191-195. doi:10.1109/ICASSP43922.2022.9747802; arXiv:2110.05020.
