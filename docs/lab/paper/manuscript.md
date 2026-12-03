# MidiGenesis: LLM Plans Compiled by Deterministic Engines, a Transactional Song Workspace, and Seven Preregistered Offline Tests

Status: RP-034 first-pass draft, 2026-12-03. Not submitted. Literature support is still under review; every
`[CITE Cxx-Ry]` marks a place where verified evidence for reason Ry of claim Cxx will be cited after evidence
integration. Claim wording follows the current revised claims in `lit/C01.json`..`lit/C20.json` and is provisional.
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
script or a model. The design rests on reasons we take from the literature, such as explicit attributes reducing
ambiguity [CITE C01-R1], typed constraints exposing invalid output [CITE C01-R2], and revision checks detecting stale
edits [CITE C07-R1]. These reasons motivate the design. They are not evidence that the design works. This paper tests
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
comparison, ComposerX's multi-agent output was valid for only half of the prompts. The wider literature suggests that
reported multi-agent gains often come with larger inference budgets [CITE C04-R1] [CITE C04-R3]. MidiGenesis has 20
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
Rule-based and procedural algorithmic composition is decades old [CITE C03-R1]; we do not review it here.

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
that follows that gate. The counts in this section were taken from a Release binary of the main checkout that had uncommitted
engineering edits. They must be re-checked on the clean pinned build before submission (Section 8).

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
parameters, patches and explicit notes. The pinned build lists 126 constructs. Of these, 101 change the compiled
notes, 9 are validated only, and 16 are recorded only. Recorded constructs, such as energy ramps, variation,
development, voicing and cadence goals, are kept in the plan but do not change notes. A validator checks semantics,
and the compiler takes a seed. A decompiler turns a project back into MGL. Material the plan cannot carry is written
as explicit notes, and the decompiler reports it. The repository has 78 MGL-named tests.

Explicit attributes and typed checks are the main reasons for this layer [CITE C01-R1] [CITE C01-R2]. Hierarchy
(sections, named motifs, timelines) is meant to expose form and recurrence [CITE C02-R1] [CITE C02-R2] [CITE C02-R3].
We do not test whether LLM-written MGL is better than LLM-written notes.

### 3.3 Procedural engines (implemented, tested-X1, tested-X3)

The engines are seeded C++ generators. The catalog lists 292 strategies and 52 genre profiles. It also lists 66 mutation operators, 5 crossover kinds and
108 arrangement templates. Strategies expose typed parameters with declared ranges. An exploratory lab sweep found
that 5 of 7 lead engines largely ignore the chord under each note, and that fractional values for integer parameters
are truncated without warning. The engines need no model training [CITE C03-R1] [CITE C03-R2].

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
reasons are cited at [CITE C10-R1] [CITE C10-R2] [CITE C10-R3] [CITE C12-R1] [CITE C12-R3]. The provider layer
itself is design rationale, not an evaluated result [CITE C11-R1].

### 3.5 Roles and tools (implemented, tested-repo, observed)

There are 20 role profiles. The coordinator's runnable list has 9 of them, so the melody, bass, rhythm, percussion,
orchestrator, counterpoint, expression, form and genre specialists never run in the AI song flow. Each role gets a
curated subset of at most 20 strict tools from the MCP registry. The tools only read, analyze or propose. Tool
changes are staged as proposals. No role gets shell, network, file or code tools. The MCP server listed 70 tool
contracts (65 distinct operations and 5 variants). The README states 69. This count must be re-checked on the clean
pinned build. In exploratory logs, tool use ranged from 0 to 520 calls depending on settings (Section 5.9).

### 3.6 Song workspace (implemented, tested-repo, tested-X4)

The workspace holds the score with persistent revisions and branches. Commits are atomic and validated. A commit
that names an older base revision is refused (`ws.service.stale`). A commit that changes a locked track is refused
(`ws.service.locked`). The workspace command line returns exit code 7 for these refusals. An edit through
`change.commit` supplies a whole replacement score; there is no operation that names a track or note by reference.
The workspace also has a request journal, periodic checkpoints, startup recovery and portable archives. These are
covered by 13 recovery and archive tests in the repository, but not by experiments in this paper. The design
reasons are cited at [CITE C07-R1] [CITE C07-R2] [CITE C07-R3] [CITE C07-R4] [CITE C09-R1] [CITE C09-R2].

### 3.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7)

The metric registry lists 110 metrics with directions and validity tooling. The command line `analyze` reports 39 of
them (Section 4.6). A ranking module provides non-dominated sorting and crowding distance. A composite score is also
reported. Two analyzer limits matter for interpretation: the analyzer reads only the first lead track, and the theme
recurrence metric reads 0 for MGL songs because their themes are not tagged. We treat all metrics as diagnostics, not
as quality measures [CITE C13-R1].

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

This is determinism for one build, one input and one seed on one machine. It says nothing about other machines,
compilers or LLM-dependent outputs, which are not deterministic [CITE C20-R1].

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

Measured in isolated 8-bar previews, `energy` is a weak control of density and does not control velocity. Monotone
response is a property we can measure [CITE C16-R3]; it is not evidence that the change is musically useful.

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
reported, not silent. Measuring loss after canonicalization follows [CITE C08-R4].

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
  styles. This is consistent with the view that metric distributions depend on material [CITE C13-R2].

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
trade-offs instead of one score [CITE C14-R1] [CITE C14-R2]. It does not show that Pareto search finds better music.
Because most candidates are non-dominated, Pareto filtering is also of limited use on pools this small; with many
objectives, dominance stops discriminating [CITE C14-R2].

### 5.8 Earlier negative results

Two earlier computational studies in the repository ran under their own protocols, not under this paper's
preregistration. We report them because they are negative and they bound our claims [CITE C20-R3].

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

Its conclusion was that every studied metric remains a diagnostic and none is a quality proxy [CITE C13-R3]
[CITE C13-R4].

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
2 of 4 songs. None of this tests whether tools help [CITE C05-R1] [CITE C05-R4].

---

## 6. Blocked and deferred arms

The preregistration lists eight arms that this paper could not run. Five need provider calls or a product feature.
Three are deferred.

**Table 7.** Blocked and deferred arms.

| Arm | Status | What is needed to run it |
|---|---|---|
| RQ01: direct-notation LLM vs MGL plus engines vs engines only | Blocked (provider) | An owner-approved provider cap; matched briefs, model versions, token budgets and repair turns per arm; the existing direct-notes path (8-bar windows) as the comparison arm; brief adherence scored as in X2 but on free-form prose |
| RQ04: role agents vs a single generalist | Blocked (provider) | A cap; budget-matched single-agent and uncoordinated-role baselines [CITE C04-R1]; ideally the coordinator running more than 9 of the 20 roles |
| RQ05: LLM tool-grounded diagnosis | Blocked (provider) | A cap; offline seeded faults (constructible now); three arms: no tools, precomputed facts, tool calls; scoring of supported vs unsupported diagnoses |
| RQ11: matched Claude vs Qwen | Blocked (provider and LM Studio time) | A cap and local compute time; pinned model versions; one prompt contract with multiple prompt variants [CITE C11-R1]; several runs per cell |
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
  them fail construct checks, and two are gameable. No metric was validated against listeners [CITE C13-R1].
- **The preregistration contained a construct error.** We expected interval entropy to drop under pitch shuffle; it
  rises, as an entropy measure should.
- **Circularity.** Measures such as chord-tone ratio and motif recurrence can rise because a plan or engine hard-codes
  them, not because the music has the property a listener would recognize [CITE C15-R1].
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

- **One machine, one build, one compiler.** X1 says nothing about other platforms [CITE C20-R1].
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
   a completion or safe-task measure; our lack of one is a gap, not a strength [CITE C07-R4].
7. **Literature is mostly indirect.** The reasons for transactional edits (C07) and persistence (C09) rest on
   transaction, recovery and groupware literature by analogy. The provider layer (C11) is design rationale. For role
   specialization (C04), the only in-domain comparison found is contrary. The literature integration is still under
   review.
8. **No human evaluation.** No listening, rating or usability data exist for this paper. Owner listening notes in
   lab files are excluded.
9. **Counts measured on an unpinned binary.** The component counts in Section 3 (strategies, presets, constructs,
   metrics, MCP tools) were taken from a main-checkout binary with uncommitted edits. The MCP count (70 live vs 69 in
   the README) is unresolved. All counts must be re-taken on the pinned build.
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
- **Not originality or legal non-infringement.** Screening exists in the core but was not tested here [CITE C19-R2].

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
model's output can be replayed exactly [CITE C20-R1] [CITE C20-R4].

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

[Bibliography to be generated from the verified evidence register after evidence integration. The eleven compared
systems are cited above by author and year as identified in the novelty matrix: Deng et al. 2024 (ComposerX); Liang
et al. 2024 (ByteComposer); Xing, Plaat and van Stein 2025 (CoComposer); Xu 2026 (Libretto); Gao 2026 (SeraEdit,
abstract only); Lu et al. 2023 (MuseCoco); Yuan et al. 2024 (ChatMusician); Lu et al. 2026 (IteraSong); Bhandari et al.
2026 (Text2Score); Karystinaios 2025 (WeaveMuse); Elkins et al. 2025 (DAWZY). Also mentioned: Yu et al. 2023
(MusicAgent).]
