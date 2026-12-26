# RP-025 Closest-work novelty matrix

Research lead, 2026-12-03 (second pass the same day, after the adversarial review). Literature is used for comparison
only. No efficacy claim for MidiGenesis is drawn from other systems' papers, and no matched comparison with any of these
systems was run (scope.md).

Second-pass changes (adversarial-review.md M6, M7 and Contribution 4):
- SeraEdit is now read from the author's R1 manuscript and source code (Zenodo deposit), not from the abstract alone.
- M6(GPT)3 and MusicAgent are read in full and added as rows.
- The category "an LLM writes code in a music DSL or live-coding language that a deterministic interpreter renders" was
  searched; three works were read in full and added as rows (StruSpec, Decomposer, Okuda and Jo).
- The column "Deterministic compilation of LLM output" is replaced: ABC → MIDI conversion is deterministic too, so the
  column now records the *level* of the LLM output and *who writes the notes* (§3a).
- ComposerX page numbers now refer to the ISMIR 2024 camera-ready (printed pages 669-679).
- §4 is rewritten. Three of the four earlier "not found" combinations are narrowed, with parts withdrawn; N is now 16.

Update 2026-12-03 (later, node alignment): statements in §4 about what MidiGenesis does or what prior work shows are
held to the argument nodes (`argument-nodes/C##.md`, Claim (final) and Qualifiers) and marked `<!-- node: C## -->`.
The §1 table and the §3 cells are unchanged.

## 1. Sources and how they were read

Identity was checked against the arXiv API (all arXiv items), Crossref and OpenAlex (SeraEdit, M6(GPT)3, StruSpec), the
ACL Anthology record (ChatMusician) and the Zenodo API (ComposerX ISMIR version, SeraEdit deposit, Okuda and Jo). Crossref
has no published record for the other arXiv items (searched by title, 2026-12-03). PDFs and deposits are cached in
`out/paper-cache/` (gitignored). Code and licence status comes from the GitHub API (2026-12-03); "no licence file" means
the API reported none. The model licences on Hugging Face were not checked on that date;
on 2026-12-22 they were checked for ChatMusician and MusicAgent (`../research-review-audit/rp260-novelty-matrix.md` section 2).

| Key | Work | Identity | Read |
|---|---|---|---|
| ComposerX | Deng et al., *ComposerX: Multi-Agent Symbolic Music Composition with LLMs*, Proc. ISMIR 2024, pp. 669-679, Zenodo doi:10.5281/zenodo.14877425 (CC BY 4.0); also arXiv:2404.18081v2 | Zenodo API; arXiv API | **Full text, ISMIR camera-ready (pp. 669-679, with appendix prompts)**. Page numbers below are the ISMIR printed pages. The camera-ready reorders the tables (mapping below) |
| ByteComposer | Liang et al., *ByteComposer: a Human-like Melody Composition Method based on Language Model Agent*, arXiv:2402.17785v2 | arXiv API | **Full text (pp. 1-8)** |
| CoComposer | Xing, Plaat, van Stein, *CoComposer: LLM Multi-agent Collaborative Music Composition*, arXiv:2509.00132v1 | arXiv API | **Full text (pp. 1-9, with appendix prompts)** |
| Libretto | Xu, *Libretto: Giving LLM Agents a Sense of Musical Structure*, arXiv:2606.22708v1 | arXiv API | **Full text (pp. 1-22, with appendix)** |
| SeraEdit | Gao, *SeraEdit: Scoped and validated language-guided MusicXML editing*, SoftwareX 36 (2026) 103158, doi:10.1016/j.softx.2026.103158, CC BY 4.0. Read via Zenodo doi:10.5281/zenodo.23117392 ("SoftwareX R1 source and evidence", 2026-10-03, code MIT) | Crossref, OpenAlex, DOAJ, Zenodo API | **Author R1 manuscript in full (§1-5, code and software metadata) plus source code.** Not the journal version of record (see access log below). The deposit says its manuscript snapshot is the tested preparation stage, so wording may differ from the published version. The published abstract (DOAJ record) matches the R1 abstract word for word. Citations below are R1 section numbers and source paths |
| MuseCoco | Lu et al., *MuseCoco: Generating Symbolic Music from Text*, arXiv:2306.00110v1 | arXiv API | **Full text (main body, pp. 1-10)**. The appendices were not read in full |
| ChatMusician | Yuan et al., *ChatMusician: Understanding and Generating Music Intrinsically with LLMs*, Findings of ACL 2024, pp. 6252-6271, doi:10.18653/v1/2024.findings-acl.373 | ACL Anthology; arXiv:2402.16153 | **Full text (main body, ACL pp. 6252-6260)**. The appendices were not read in full; page numbers are the ACL printed pages |
| IteraSong | Lu et al., *IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW*, arXiv:2611.29225v1 (AAAI demo format) | arXiv API | **Full text (pp. 1-5)** |
| Text2Score | Bhandari et al., *Text2Score: Generating Sheet Music From Textual Prompts*, arXiv:2605.13431v2 | arXiv API | **Full text (pp. 1-7)** |
| WeaveMuse | Karystinaios, *WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation*, arXiv:2509.11183v1 (ISMIR 2025 / LLM4MA) | arXiv API | **Full text (pp. 1-2, 3 pages in total)** |
| DAWZY | Elkins et al., *DAWZY: A New Addition to AI powered "Human in the Loop" Music Co-creation*, arXiv:2512.03289v1 (NeurIPS 2025 AI for Music workshop) | arXiv API | **Full text (pp. 1-4)** |
| M6(GPT)3 (added, pass 2) | Poćwiardowski, Modrzejewski, Tatara, *M6(GPT)3: Generating Multitrack Modifiable Multi-Minute MIDI Music from Text using Genetic Algorithms, Probabilistic Methods and GPT Models in any Progression and Time Signature*, arXiv:2409.12638v3; IEEE ICMEW 2025, pp. 1-6, doi:10.1109/ICMEW68306.2025.11152218 | arXiv API; DOI from the arXiv v3 citation line | **Full text, arXiv v3 (pp. 1-9)**. The IEEE version was not read; page numbers are arXiv v3. Released code (GitHub jpocwiar/M6-GPT3-Composer-Demo, no licence file) was searched for seeding |
| MusicAgent (added, pass 2) | Yu et al., *MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models*, arXiv:2310.11954v2 (EMNLP 2023 System Demonstrations, doi:10.18653/v1/2023.emnlp-demo.21) | arXiv API | **Full text (pp. 1-10, including figures)** |
| StruSpec (added, pass 2) | Ding, *Executable but Wrong: Verifier-Grounded Contracts and Counterexamples for LLM-Generated Music Programs*, engrXiv preprint, August 2026, doi:10.31224/7995 | OpenAlex; engrXiv | **Full text (pp. 1-17; references skimmed)**. A preprint, not peer reviewed. No repository URL found in the text |
| Decomposer (added, pass 2) | Kim, Gandhi, Chung, Neubig, Donahue, *Decomposer: Learning to Decompile Symbolic Music to Programs*, arXiv:2607.01849v1 | arXiv API | **Full text of the main body (pp. 1-10)**; appendices A.2 (runtime) and E (data generation) read; other appendices not read |
| Okuda and Jo (added, pass 2) | Okuda, Jo, *Investigation of Live Coding Using a Combination of ChatGPT and Fine-Tuned GPT-3*, AIMC 2023, doi:10.5281/zenodo.8329764, CC BY 4.0 | OpenAlex; Zenodo | **Full text (pp. 1-8)** |

ComposerX page mapping (arXiv v2 → ISMIR 2024 printed page), used for every ComposerX cell below:

| Item | arXiv v2 | ISMIR 2024 |
|---|---|---|
| §1 contributions ("without the need for external tools"); code link footnote 3; GPT-4-Turbo in intro | pp. 1-2 | p. 670 |
| §2.3.1 Agent Role Assignment; §2.3.2 Agent Communication Pattern | pp. 3-4 | p. 671 |
| §3.1 Setup (AutoGen GroupChatManager, at most twelve rounds) | pp. 4-5 | pp. 672-673 |
| §3.2.1 evaluation (arXiv "Automatic", ISMIR "Quantitative"); §3.2.2 listening tests | p. 6 | p. 673 |
| Generation success rate; average ABC length | Tables 5-6, p. 7 | Tables 1-2, p. 673 |
| Turing test | Table 7, p. 8 | Table 3, p. 673 |
| §3.3 Results | pp. 7-8 | pp. 673-674 |
| Melody Agent prompt (ABC template) | Table 4, p. 7 | Table 7, p. 678 (appendix) |

SeraEdit access log (lawful routes only, 2026-12-03):
- First pass: ScienceDirect full text returned HTTP 403; the Elsevier text-mining API returned a rate-limit error.
- Second pass:
  - Crossref: version of record CC BY 4.0; text-mining links point to the Elsevier API.
  - OpenAlex: gold OA; `oa_url` is the ScienceDirect PDF; `any_repository_has_fulltext` false.
  - Europe PMC: 0 records for the DOI.
  - DOAJ: record with abstract and a ScienceDirect link only.
  - A new ScienceDirect or Elsevier API request was not sent: the local tool permission policy blocked it.
  - GitHub repository search for "SeraEdit" and "ScorePatch": no match. The manuscript's code metadata names
    GitHub Selancee/Sera (MIT, GitHub API).
  - Zenodo search found deposit 23117392 (code MIT, benchmark CC0). It holds the R1 manuscript (Markdown) and the full
    source; both were read.
  - Earlier deposit doi:10.5281/zenodo.22128976 (v1.0.0) is named in the manuscript; it was not opened.
- The source archive was read as text only; nothing from it was executed.

Why the rows added in the first pass were added:
- **IteraSong** is the closest prior work on the editing side. It has MCP tools over a persistent multitrack project,
  transactional revisions, rejection before mutation, a rule-based generator and a Qwen model.
- **Text2Score** is close on the plan side. An LLM writes a structured bar-wise plan that a separate trained executor
  turns into notes, and the paper includes open-weight planners.
- **WeaveMuse** is a local, open-model music agent with tool orchestration.
- **DAWZY** is an MCP music-production assistant with atomic, undoable edits.

Why the rows added in the second pass were added:
- **M6(GPT)3** is now the closest prior work on the plan side. An LLM writes a JSON song plan, and non-neural engines
  (genetic algorithm, Markov chains, rules) write a multitrack, multi-minute MIDI song from it.
- **StruSpec** is the closest prior work in the "LLM writes music-DSL code" category. The LLM writes Strudel programs;
  a deterministic, bounded subset is executed and checked against typed contracts.
- **Decomposer** tests frontier LLMs and fine-tuned Qwen3 models writing Strudel programs that a deterministic headless
  runtime renders to MIDI.
- **Okuda and Jo** is an early report of LLMs writing and modifying TidalCycles live-coding code.
- **MusicAgent** is an LLM task planner over music tools; it was read in full because the review flagged it.

Search for the DSL and live-coding category (2026-12-03):
- arXiv API, field searches combining LLM or language model with: live coding; Strudel, TidalCycles, Sonic Pi,
  SuperCollider; music21 code; music programming; DSL or domain-specific language; LilyPond, MusicXML, Csound, ChucK,
  Faust.
- OpenAlex `search` (2022-06 onward) with: LLM live coding music; LLM TidalCycles; LLM Strudel; Sonic Pi; SuperCollider
  code generation; music21 code generation; LLM-generated music programs; Csound; MusicLang; text to MIDI via code.
- Read in full and added: StruSpec, Decomposer, Okuda and Jo.
- Considered, not added:
  - *Agentic Live-Coding Companion for Immersive Music Learning* (SVR 2026, doi:10.5753/svr_estendido.2026.33767).
    Abstract only: an agent writes Strudel layers and hot-swaps them into a playing loop.
  - *EvoLiveDJ* (LNCS 2026, doi:10.1007/978-3-032-24350-8_12). Closed access; title only.
  - *JAMMIN-GPT* (arXiv:2312.03479). Abstract only: ChatGPT replies in ABC, chord symbols or drum tablature for
    Ableton clips. Notation-level, like ComposerX.
  - *Tidal MerzA* (AIMC 2024, arXiv:2409.07918). Opening pages read: reinforcement-learning agents generate
    TidalCycles mini-notation; no LLM.
  - *Agentic Max/MSP Programming with LLMs and MCP* (UAL late-breaking demo, 2025). Title only.
- No peer-reviewed or preprint work was found in which an LLM writes music21, LilyPond, Csound, ChucK, Faust or
  SuperCollider code as its composition output. Absence from these two indexes is not proof of absence. (Found later: LilyBench, Spanio et al. 2026, arXiv:2606.08722: four open-weight LLMs write LilyPond scores from 200 prompts.)

Considered but not added as rows (first pass, unchanged):
- NotaGen, MIDI-LLM, Text2midi and MetaScore are trained end-to-end generators, cited in the full texts above. They are
  further from an LLM-plan-plus-engine design.

## 2. MidiGenesis row: status of each feature (from baseline.md and experiments.md only)

Status words:
- **implemented**: code exists.
- **tested-repo**: a named repository test exists; this paper did not re-run it.
- **tested-X*n***: measured in this paper's preregistered offline experiments.
- **observed**: seen in exploratory provider logs; not confirmatory.
- **planned**: does not exist in the product.

| Feature | Status | Evidence |
|---|---|---|
| LLM writes an MGL plan; seeded engines compile it to multitrack MIDI | MGL compile: implemented, tested-repo, **tested-X1** (60/60 byte-identical compiles of research-authored fixtures). LLM-authored MGL: observed only (MG-286, MG-375, P1a) | baseline.md §3 C01-C03, §4.3; experiments.md X1, §4 |
| Direct-notes path (an LLM writes notes per 8-bar window) also exists; MGL can carry explicit THEME notes | implemented, observed | baseline.md §3 C01; §4.1 song trial |
| Deterministic compilation for a fixed build, input and seed | **tested-X1** (72/72 `generate`, 60/60 `mgl compile`, one machine) | experiments.md X1 |
| 20 role profiles | implemented, tested-repo. Only 9 roles run in the AI song flow; roles vs generalist is **blocked** (needs provider) | baseline.md §3 C04; preregistration.json blocked_arms |
| Curated propose-only per-role tools (at most 20) and an MCP registry (70 contracts, count to re-check) | implemented, tested-repo, observed (0 to 520 tool calls depending on settings). LLM tool-grounded diagnosis is **blocked** | baseline.md §2, §3 C05, §4.3 |
| Workspace revisions, track/note locks, stale-revision refusal, transactional commits | implemented, tested-repo, **tested-X4** (240/240 fault edits refused with state unchanged; 80/80 controls accepted; single process, sequential, one CLI principal, no AI actor; see adversarial-review.md §4.1) | baseline.md §3 C07; experiments.md X4 |
| About 110 symbolic metrics, gates and Pareto ranking | Metrics: implemented, tested-repo, **tested-X6** (construct checks; 39 of 110 reachable via CLI). Pareto: tested-repo, **tested-X7** (descriptive). MG-287 negative results | baseline.md §3 C13-C14, §4.2; experiments.md X6, X7; deviations.md 5 |
| Offline by default; local Qwen; consent and budget | Network policy: tested-repo, no traffic capture (**deferred**). Local Qwen: observed. Budget: tested-repo, observed. All X1-X7 runs were offline | baseline.md §3 C10-C12; experiments.md §2 |
| Album layer | **not in the pinned build**; merged on main since (MG-629/630, pass at the batch gate on main ef73eb90, 2026-12-03), not evaluated | baseline.md §3 C18 |
| Evaluation by listening or human study | **none** (excluded by scope) | scope.md |
| Availability | Public GitHub repository, MIT licence (GitHub API 2026-12-03). The release tag is held (OD-4) | baseline.md §3 (Release HOLD) |

## 3. Matrix

Cells give the finding, then the evidence as "paper, section/page".

### 3a. Generation side

Column definitions (replacing the first-pass column "Deterministic compilation of LLM output"):
- **Level of the LLM output**:
  - *notation*: the LLM writes every note in a score or text notation (ABC, MusicXML, a note grammar).
  - *pattern code*: the LLM writes a program in a music language whose expressions denote the notes and their
    repetitions.
  - *plan*: the LLM writes parameters or directives (sections, chords, tempo, engine or mode choices, emotion values);
    an engine writes notes the LLM did not write.
  - *tool calls*: the LLM selects tools and arguments.
- **Who writes the notes**:
  - deterministic *transcription* or *interpretation* of what the LLM wrote (ABC → MIDI, a pattern interpreter); or
  - a *generative engine* that adds notes. The engine is either trained and neural, or non-neural (rules, search,
    stochastic processes).
- **Seeded expansion and reproducibility test**: whether the generative step is seeded, and whether the paper reports a
  test that repeated runs with the same input reproduce the output. For notation-level and pattern-code rows the
  conversion is deterministic by construction, so the question does not arise ("n/a").

| Work | Level of the LLM output | Who writes the notes | Seeded expansion; reproducibility test | Multi-agent / roles | Tool use |
|---|---|---|---|---|---|
| **MidiGenesis** | **Plan** in a typed DSL (MGL: sections, arrangement, engine choices), which may also carry explicit THEME notes. A direct-notes path also exists [baseline.md §3 C01-C02] | Non-neural generative engines (seeded C++ generators) [baseline.md §3 C01-C03] | **Seeded; tested**: byte-identical for a fixed build, input and seed, on research-authored MGL only [experiments.md X1]. LLM-authored MGL was not replayed | 20 role profiles; 9 run in the AI song flow [baseline.md §3 C04] | Curated propose-only per-role subset of an MCP registry; tool loop [baseline.md §3 C05] |
| ComposerX | Notation: ABC written by role agents [ISMIR §2.3.1 p. 671; Table 7 p. 678] | The LLM; ABC is parsed or converted [§2.3.2 p. 671] | n/a | Yes: leader, melody, harmony, instrument, reviewer and arrangement agents (AutoGen group chat, at most 12 rounds) [§2.3.1 p. 671; §3.1 pp. 672-673] | None; it states it works without external tools [§1, p. 670] |
| ByteComposer | Plan (musical attributes) plus notation: the Expert LLM selects attributes; the Generator is GPT-4 (ABC) or a trained TunesFormer-Plus [§3 p. 3; §3.3 pp. 4-5; Fig. 4 p. 6] | The LLM (GPT-4 path) or a trained GPT-2 sampler (TunesFormer-Plus) [§3.3 p. 5; §4.2 p. 6] | Sampling; no reproducibility test reported | Staged single agent with Expert, Generator, Voter and Memory modules; not role-playing peers [§3 p. 3] | Yes: an "Eval Tools-box" (music21 plus an ABC parser); a generator invoked through control codes [Fig. 2 p. 5; §5.2 p. 7; Table 1 p. 7] |
| CoComposer | Notation: ABC [§2 pp. 2-3; Tables 4-5 pp. 7-8] | The LLM [§2 p. 3] | n/a | Yes: leader, melody, accompaniment, revision and review agents (AutoGen) [Table 1 p. 2; §2 pp. 2-3] | None described; a revision agent fixes ABC timing and format [§2 p. 3; Table 6 p. 8] |
| Libretto | Notation: an LLM-native note grammar (bar blocks, chord label, pitch@onset-slot>duration per voice) [§3 "Grammar" p. 4; App. A pp. 15-17] | The LLM; the grammar renders to MIDI by direct encoding [§1 contributions p. 2; §3 p. 4] | n/a | Single agent (Claude Code, Opus 4.8) [§3 p. 4] | A system-driven generate-measure-revise loop with retrieval from two knowledge bases; tool-call mechanics not described [§3 "Agent loop", "Knowledge bases" p. 5] |
| SeraEdit | **Edits**: JSON "ScorePatch" operations on an existing MusicXML score (pitch, duration, insert/delete, dynamics, ties, chord replacement and others) [R1 §2.2]. **Code only, not in the paper:** a "Composer" path in which an LLM fills a schema-constrained JSON plan (mode, style, Roman-numeral progression, texture, motif strategy, tension and dynamics curves) [`sera_edit/composer/planner.py`; README "Sera Composer V0.2/V0.3"] | Edits: the LLM, applied by deterministic operations [R1 §2.2]. Composer path (code): a local `deterministic_realizer_v1` writes pitches for existing notes of a selection, as `set_pitch` patches [`sera_edit/composer/candidate_generator.py`] | Composer path (code): a seed is recorded in each candidate's provenance; no reproducibility test of that path in the paper. The paper reports identical patch and result fingerprints across 240 repeated task-language groups of the *local rule* editing path, not of an LLM path [R1 §3] | Not described in the paper | Not described in the paper; a MuseScore plugin bridge passes selections [R1 §3] |
| MuseCoco | Attributes predicted by a fine-tuned BERT-large classifier, not a generative LLM. ChatGPT only synthesizes training text [§3.3 p. 5; §3.4 p. 6] | Trained 203M/1.2B Linear Transformer sampling REMI-like tokens [§4.1 p. 7; Table 8 p. 10] | Sampling; no reproducibility test reported | No [Fig. 1 p. 4] | No |
| ChatMusician | Notation: ABC from a fine-tuned LLaMA2-7B [§2.2 p. 6253; §4.1 p. 6257] | The LLM | n/a | No | No |
| IteraSong | Tool calls to editing primitives (MCP) at global, track, section and bar/note level; no plan DSL [System Design pp. 1-2; Table 1 p. 2] | Deterministic primitives, plus a rule-based pop generator for drafts and generative edits [p. 2 "Hierarchical Editing Primitives", "Implementation"] | Seeding not described; no reproducibility test reported | Single LLM agent (Qwen-Max) [p. 2] | **Yes, MCP** (stdio client-server), including observation and DAW-control tools [p. 2; App. A p. 4] |
| Text2Score | Plan: a structured bar-wise plan (instruments, range, density, tempo, metre, key, pitch-class harmony, dynamics) [§"The Structural Plan" p. 3, eq. 1] | Trained NotaGen-style decoder with a ModernBERT plan encoder, generating ABC [§"Model Architecture" p. 3] | Sampling; no reproducibility test reported | No (one orchestrator LLM) [p. 3 "LLM Guided Generation"] | No |
| WeaveMuse | Tool calls and tool arguments [§2.1-2.2 p. 1; §3 p. 2] | Trained neural tools (NotaGen, ChatMusician) [§2.2 p. 1] | Not reported | Yes: a manager agent plus specialist agents (smolagents) [§2.1 p. 1] | Yes: tool router with constraint schemas and structured decoding [Abstract; §2.1 p. 1; §3 p. 2] |
| DAWZY | Pattern code and tool calls: Lua ReaScript and MCP calls for REAPER; mainly audio, effects and track operations [§2.2 p. 2; §2.3 p. 3] | Scripts and tools; beat generation by MusicGen-small (trained) [§2.2 pp. 2-3] | Not reported | No | **Yes, MCP**: state query, effect parameters, beat generation [§2.2 p. 2] |
| **M6(GPT)3** | **Plan**: a JSON template with song sections (BPM, metre, scale, tracks with instrument and technique, chord progressions, repeats), section order with valence-arousal points, and a composer's note [§3.1 pp. 2-3]. The user can ask the LLM to modify the plan iteratively [§3.1 p. 3] | **Non-neural generative engines**: a genetic algorithm for melody, bass and motif tracks (11 modes) [§4 pp. 3-5]; rules plus Markov chains for drums in any metre [§5 pp. 5-6]; a rule-based chord voicing generator [§6 p. 7]. Multitrack, multi-minute MIDI [Abstract p. 1; Fig. 1 p. 3] | Random initialization, mutation and Markov sampling [§4.1 p. 4; §5.3 p. 6]; no seed or reproducibility test is reported. The released code does not set a seed (GitHub code search, 2026-12-03). LLM temperature 0 [§7.1 p. 7] | No: one LLM plus engines | No tool use; the plan is passed to a fixed MIDI generator [Fig. 1 p. 3] |
| MusicAgent | Tool calls: an LLM task planner decomposes a request into a dependency graph of subtasks, then selects tools [§3.2 pp. 5-6; Fig. 4 p. 5] | Trained neural tools, for example MuseCoco (text-to-symbolic), ROC (lyric-to-melody), GetMusic (accompaniment) [Table 1 p. 4] | Not reported | Task planner, tool selector and response generator (one LLM) [§3.2 p. 5] | **Yes**: tools from Hugging Face, GitHub and web APIs; a unified I/O format [§1 p. 2; §3.1 p. 4; §3.3 p. 6] |
| **StruSpec** | **Pattern code**: Strudel programs (a JavaScript-embedded live-coding language) for multi-track loops [§2 p. 3; §5.2 p. 8] | Deterministic interpretation: a bounded "Core Strudel" subset executed by the pinned official runtime with exact rational time [§3.2 pp. 4-5]. Unseeded randomness is rejected before runtime [§3.2 p. 5] | n/a (deterministic subset). Runtime differential: 99,999 of 100,000 generated programs matched an independent semantics exactly, one unknown [§4.1 p. 7; Table 3 p. 7] | No: one generator model per condition; a repair model in a verifier-terminated loop [§3.5 p. 6] | No tools. Typed contracts ("MusicSpec": tempo, onset grid, pitch range, event count), a three-valued checker and counterexample-guided repair [§3.1-3.5 pp. 4-6] |
| **Decomposer** | **Pattern code**: Strudel programs that reconstruct an input MIDI (decompilation). Frontier LLMs (Claude-Opus-4.6, Gemini-3.5-Flash, GPT-5.5) and fine-tuned Qwen3-4B/8B [§1 p. 2; §3 p. 6; Table 2 p. 7]. The training corpus was written by Claude-Opus-4.6 from musical attribute seeds [§2.3 p. 5] | Deterministic interpretation by a headless Strudel runtime [§2.3 pp. 5-6; App. A.2 p. 19] | n/a. Random modifiers are forbidden to keep rendering deterministic [App. E p. 26] | No | No; execution-based reinforcement learning with an onset-F1 reward and an LLM-judged readability rubric [§2.1-2.2 pp. 3-5] |
| Okuda and Jo | Pattern code: TidalCycles code from Japanese prompts (fine-tuned GPT-3 Davinci, 998 code-text pairs); ChatGPT (GPT-4) modifies the code and writes the next prompt [§2 pp. 3-4; §3 pp. 4-6] | Deterministic interpretation by TidalCycles in a live performance [§1.1 p. 3] | n/a; not discussed | Two models in a loop (GPT-3 writes code, ChatGPT edits it and writes prompts) [§3.3 pp. 5-6] | No |

### 3b. Edits, evaluation, deployment, availability

| Work | Edit transactions / locks | Evaluation | Offline / local model | Availability |
|---|---|---|---|---|
| **MidiGenesis** | Revisioned workspace; stale-base and lock refusal; invalid edits refused [tested-X4; baseline.md §3 C07, C09]. X4 had no AI actor, and the lock was a flag in the submitted score (adversarial-review.md §4.1) | Objective only: about 110 metrics with construct checks (X6), Pareto (X7), determinism (X1), roundtrip (X5). No listening test (excluded). Prior negative results in MG-286 and MG-287 [experiments.md; baseline.md §4.2] | Offline default; local Qwen through LM Studio (observed); Claude through API with consent and budget [baseline.md §3 C10-C12, §4.3] | Public repository, MIT licence (GitHub API 2026-12-03); release held |
| ComposerX | None. The reviewer loop revises whole parts [§2.3.2 p. 671] | Generation success rate and ABC length [Tables 1-2 p. 673]. Three listening tests: A/B against single-agent baselines, a Turing test and comparison with other models [§3.2.2 p. 673; §3.3 pp. 673-674; Table 3 p. 673] | No: GPT-4-Turbo, GPT-4-0314 and GPT-3.5 through the API [§3.2.2 p. 673; §1 p. 670] | Code link [footnote 3, p. 670]; repository has no licence file; paper CC BY 4.0 |
| ByteComposer | No transactions. A "State Memory Tree" allows return to earlier nodes [§3.4 p. 5] | Objective error and accuracy rates (TSER, IRER, SICR, AAA, VA) [§5.1-5.2, Table 2 p. 7]. Ratings by 15 professionals [§5.3 pp. 7-8; Tables 4-5 p. 8] | Open-weight LLaMA2-70B SFT variant [§3.2 p. 4; §4.2-4.3 p. 6]; running locally is not discussed | No code link found in the paper |
| CoComposer | None | AudioBox-Aesthetics predictor on rendered audio (20 prompts), including a single-agent GPT-4o baseline; generation success [§3 p. 3; Table 2 p. 4]. No listening test | No: GPT-4o, DeepSeek-V3 and Gemini; deployment not stated [§3 p. 3] | Code [§1 footnote 1, p. 1]; repository has no licence file |
| Libretto | No transactions. Keeps the best candidate; the grammar is designed for local edits [§3 "Agent loop" p. 5; Table 1 p. 6] | Objective: 29 corpus-percentile structural axes, calibrated gates, copy risk; validity checks of representation and axes [§3 p. 5; §4.1 Tables 1-2 pp. 6-8; App. B]. Pass rates [Table 3 p. 9]. No listening test reported | No: Claude Code (Opus, Sonnet, Haiku compared) [§3 p. 4; Table 3 p. 9] | Code and site [§"Code and Website" p. 11]; MIT LICENSE file in the repository (GitHub API reports NOASSERTION) |
| SeraEdit | **Yes, including the stale case.** Each patch is bound to the score id and a SHA-256 fingerprint of the canonical source; a mismatch is refused before any change (code E05) [R1 §2.1-2.2, §3; `sera_edit/execution/transaction.py`]. Each patch declares a target scope, a **protected scope** and exclusions; protected content is compared event by event after the preview, and a difference rolls back the whole patch [R1 §2.2, §3]. Atomic commit, rollback, undo/redo by revision, user review before apply [R1 §2.2, §3]. Protected scopes are per patch; no persistent lock state was found in the code (text search for lock terms, 2026-12-03). The notation bridge also refuses export from a stale bridge revision [`backend/services/notation_bridge_service.py`] | Constructed errors: 9 families × 20 scores, including **stale_source 20/20** and **protected_edit 20/20**; all 180 invalid patches rejected after one detector fix; **3/20 valid controls rejected** (round-trip limitation); all inputs unchanged [R1 §3.2; VALIDATOR_DETECTION_REPORT.md]. One DeepSeek alias on 120 development tasks: strict success 72/110 (Full Rewrite), 65/110 (Patch Only), 63/110 (Sera Full); Sera Full 0/73 scores with non-target changes but **34/110 erroneous refusals** [R1 §3.1]. Clustered bootstrap reported. Same-reviewer human task review; no listening test [R1 §3] | Local processing supports offline use; optional remote models receive score context [R1 Abstract, §2.3]. Mock and fixture providers; no local LLM described | Code MIT (Zenodo 23117392; GitHub Selancee/Sera, MIT per GitHub API); synthetic benchmark CC0; Windows desktop package [R1 code and software metadata] |
| MuseCoco | None | Objective attribute accuracy (ASA) [§4.1 p. 7; Table 4 p. 8]. User study with musicians (21 prompts against GPT-4 via the web UI and BART) [§4.2 p. 8] | Trained models; no cloud LLM at inference [§3 p. 4; §4.1 p. 7] | Code in microsoft/muzic [p. 1]; MIT licence; repository archived (GitHub API) |
| ChatMusician | None | Objective: parse success, repeat-sign rate, task percentile scores, MusicTheoryBench, MMLU [Tables 4-6 pp. 6259-6260; Fig. 5 p. 6258]. Listening study [Fig. 6, §5.2.1 p. 6259] | Open 7B model and code [Abstract p. 6252; §6 p. 6260] | Code, model and data released [Abstract p. 6252]; code repository has no licence file; model licence not checked |
| IteraSong | **Yes**: transactional commits create revisions; failed operations leave state unchanged; undo, redo and rollback; pre-mutation target and argument validation [p. 2 "Safety Control", "State Control"]. No locks or stale-base check described | Functional: 20 ten-turn sessions; 145/160 tasks (20/20 observations plus 125/140 mutations), 40/40 safe rejections, 200/200 state consistency [p. 2; App. A Table 2 p. 4]. No perceptual evaluation [App. C p. 4] | No: Qwen-Max (hosted) [p. 2] | Video link only; no code link found |
| Text2Score | None. The plan can be inspected and overridden before generation [p. 7] | Objective playability, readability, adherence and CLaMP3 [Table 2 p. 5]. 24 expert musicians [Table 3 p. 6]. A matched comparison against ComposerX re-run with GPT-5.1 [§Baselines p. 5] | Open-weight planners (Gemma 4 31B/12B, Qwen2.5 14B, GLM-4.1V 9B) tested as an ablation; local deployment not stated [Table 4 p. 6; p. 7] | Code, data and prompts released [p. 1 footnote 1]; dataset non-commercial [p. 1]; repository has no licence file |
| WeaveMuse | None described | None reported: a work-in-progress system description [§3.3 p. 2] | **Yes**: local quantized tiers (Qwen3-Coder-30B on one A40) or hosted HF API [§3.1-3.2 p. 2] | Code [p. 2 footnote 1]; repository has no licence file; paper CC BY 4.0 |
| DAWZY | **Partly**: atomic scripts plus undo; refreshes state before mutation [Abstract p. 1; §2.3 p. 3]. No locks or revision check described | Task success (4 tasks × 3 trials × 4 LLMs) [§3.1 p. 3]; comparison with Ableton-MCP [Table 1 p. 4]; MOS from 21 participants [§3.3 p. 4] | Partly: BasicPitch and MusicGen-small run locally; the LLM is GPT-5 (open-weight baselines did worse) [§2.2 pp. 2-3; §3.1 p. 3] | "Code (anonymous)" link [p. 1 footnote 2] |
| M6(GPT)3 | None. Editing is by re-prompting the LLM to change the plan, then regenerating [§3.1 p. 3] | Listening test, 23 participants: 15 pieces from M6(GPT)3, ComposerX and MMT (each system's 5 best examples), 5 criteria [§7.2 p. 7; Table 5 p. 7]. Description match against MIDICaps [Table 6 p. 8]. MusPy pitch-class entropy, scale and groove consistency [§7.3 p. 8; Table 7 p. 8]. Genetic-algorithm settings reported [§7.1 p. 7] | No: GPT through the OpenAI API (gpt-4-1106-preview in the experiments); the LLM component is described as interchangeable [§3.1 pp. 2-3; §7.1 p. 7] | Python code and demo released [§1 p. 2]; GitHub repository has no licence file |
| MusicAgent | None | None reported (system demonstration) | No: ChatGPT through the OpenAI API; tools load to GPU on demand [§3.3 p. 6; §4.2 p. 6] | Code in microsoft/muzic (MIT licence; repository archived, GitHub API) [p. 1 footnote 1] |
| StruSpec | Not an editing workspace. A **preservation set**: a repair is accepted only if every previously satisfied obligation stays satisfied; the model cannot end the loop [§3.5 p. 6] | Objective and large: 4,000 generations from four models (DeepSeek V4 Pro, GLM-5.2, GPT-5.6-terra, Claude Sonnet 4.6): 81.03% compiled, 15.98% met every hard constraint [§5.2 p. 8; §6.1 pp. 10-11]. Paired repair study with clustered bootstrap CIs, a replication and a negative result for showing the contract before generation [§6.2-6.4 pp. 11-13]. Oracle validated by runtime differential, metamorphic tests and blind review [§4 pp. 6-8]. No listening outcome analysed [§9 p. 15] | No: provider APIs [§5.2 p. 8] | Repository described (schema, checker, runtime lock, analysis); no URL found [Data Availability p. 17]; preprint |
| Decomposer | None | Objective: onset F1, instrument F1, LLM-judged readability rubric, self-BLEU diversity, on synthetic and Lakh MIDI; generalization to four datasets [§3 pp. 6-8; Tables 2-3 pp. 7-8]. No listening test | Open-weight Qwen3-4B/8B trained by the authors; frontier models through APIs [§3 p. 6] | Strudel-Synth corpus released [§1 p. 3]; project page; no code repository found by GitHub search |
| Okuda and Jo | None | Qualitative performance report; no quantitative evaluation [§3-4 pp. 4-7] | No: OpenAI GPT-3 fine-tuning and ChatGPT [§2-3 pp. 3-5] | Paper CC BY 4.0; no code |

## 4. What is and is not novel

The comparison set is the **16 works in §1**: the 11 from the first pass (SeraEdit now read from its R1 manuscript and
code) and the 5 added here. Earlier text said "eleven works"; every statement below uses N = 16. N counts works whose
full text (or, for SeraEdit, author manuscript and code) was read; abstract-only and title-only works in §1 are not
counted.

### 4.1 Not novel on its own (prior work already has it)

| Feature | Prior work that has it |
|---|---|
| **An LLM writes a song-level plan and non-neural engines write a multitrack MIDI song from it** | **M6(GPT)3**: the LLM writes a JSON plan of sections, tempo, metre, scales, tracks, chord progressions and valence-arousal; a genetic algorithm, Markov chains and rules write melody, bass, motif, chord and drum tracks of a multi-minute song [§3-6 pp. 2-7]. The plan can be modified by further prompts [§3.1 p. 3]. This is the same architecture class as MGL plus engines. Sera's code (not its paper) has a smaller version: an LLM fills a JSON composition plan and a seeded local realizer writes pitches for a selection [`sera_edit/composer/`] |
| **An LLM plans and a trained model writes the notes** | ByteComposer: LLM attributes into a trained generator [§3.3 pp. 4-5]. MuseCoco: text, then attributes, then music, with a BERT classifier rather than an LLM [§3.1 p. 4]. Text2Score: an LLM bar-wise plan executed by a trained decoder, including open-weight planners [p. 3; Table 4 p. 6]. Text2Score already reports a matched comparison of plan-then-execute against direct LLM composition (ComposerX), in its favour; ComposerX was valid for only half the prompts but matched the requested key and time signature on every valid output (the key significantly more often than the plan route), and the mechanism is not isolated. Any "plan beats direct notes" statement would be *their* result, about trained executors and mainly validity and bar bookkeeping, not ours <!-- node: C01 --> |
| **An LLM writes code in a music language that a deterministic engine renders to notes** | StruSpec: LLM-written Strudel programs, a bounded deterministic subset, exact traces, typed contracts and verified repair, 4,000 generations from four models [§3-6 pp. 4-13]. Decomposer: frontier LLMs and fine-tuned Qwen3 write Strudel rendered by a deterministic headless runtime [§2-3 pp. 3-8; App. E p. 26]. Okuda and Jo: GPT-3 and ChatGPT write and modify TidalCycles code [§2-3 pp. 3-6]. A typed, validated language between the LLM and the MIDI output is therefore not new. StruSpec also shows that executable or compilable output overstates correctness (81.03% compiled, 15.98% met every hard constraint) [§6.1 pp. 10-11]; the same caution applies to MGL validation |
| **Deterministic replay of the non-LLM path** | Byte-identical replay of a seeded procedural generator is a generic property (adversarial-review.md, Contribution 4). SeraEdit reports identical patch and result fingerprints across 240 repeated task-language groups of its local rule path [R1 §3]. StruSpec reports exact agreement between two independent semantics on 99,999 of 100,000 programs [§4.1 p. 7] |
| **Role-specialized multi-agent composition** | ComposerX [§2.3.1 p. 671]; CoComposer [Table 1 p. 2]; WeaveMuse [§2.1 p. 1]. **Counterevidence on benefit:** in CoComposer's Table 2 (p. 4), a single GPT-4o agent scored above ComposerX on all four AudioBox-Aesthetics axes and close to CoComposer on all except PC (production complexity), where CoComposer is ahead (reading verified against the cached paper; agrees with counterarguments.md C04 and the manuscript §2.2; adversarial-review.md C12 resolved). ComposerX's multi-agent output was valid in only 50% of Text2Score's prompts at 4,484 calls [Text2Score Table 2 p. 5; p. 6] |
| **MCP or tool use for music** | IteraSong: MCP editing primitives over a persistent multitrack project [pp. 1-2]. DAWZY: MCP tools for a DAW [§2.2 p. 2]. WeaveMuse: tool routing with constraint schemas [§2.1 p. 1]. MusicAgent: LLM task planning and tool selection over music tools [§3.2 pp. 5-6]. ByteComposer: evaluation tools [§5.2 p. 7] |
| **Transactional or validated edits with rollback** | IteraSong: transactional revisions, pre-mutation validation, 40/40 safe rejections [p. 2; App. A p. 4]. SeraEdit: validated patch transactions, atomic commit, rollback and undo by revision [R1 §2.2, §3]. DAWZY: atomic scripts, undo, state refresh before mutation [§2.3 p. 3] |
| **Stale-base refusal for LLM-proposed music edits** | **SeraEdit**: each patch carries a SHA-256 fingerprint of the source score, and a mismatch is refused before any change (E05) [R1 §2.1-2.2, §3; `sera_edit/execution/transaction.py`]. Its constructed-error study rejected 20/20 stale-source patches with the input unchanged [R1 §3.2; VALIDATOR_DETECTION_REPORT.md]. Like X4, it has no stale-but-non-conflicting case: any change to the source refuses the patch. The earlier "unconfirmed" note is resolved: SeraEdit covers the stale case |
| **Protected regions that an LLM edit may not change** | SeraEdit: a declared protected scope per patch, compared event by event after preview; a difference rolls back the patch; 20/20 constructed protected-scope edits rejected [R1 §2.2, §3, §3.2]. StruSpec: a preservation set of already satisfied obligations [§3.5 p. 6] |
| **Measured false refusals of a protective edit pipeline** | SeraEdit: 34/110 erroneous refusals with a live model and 3/20 valid controls rejected [R1 §3.1-3.2]. IteraSong reports completion (145/160) [App. A Table 2 p. 4]. MidiGenesis has no comparable measure (X4 controls ran before any lock existed) |
| **Deterministic, rule-based note generation behind an LLM** | M6(GPT)3 [§4-6 pp. 3-7]. IteraSong's rule-based pop generator serves drafts and generative edits [p. 2]. Rule-based and procedural algorithmic composition in general is decades old (not reviewed here) |
| **Objective symbolic metrics, gates and revision against them** | Libretto: 29 calibrated axes, extreme-axis and copy-risk gates, revise loop, axis-validity checks [§3-4 pp. 4-9]. ByteComposer: error-rate metrics [Table 2 p. 7]. Text2Score: playability and readability metrics labelled as diagnostic proxies [p. 4]. ChatMusician: parse success and structure proxies [Tables 4-5]. M6(GPT)3: MusPy metrics [Table 7 p. 8]. StruSpec: typed obligation checks with counterexamples [§3 pp. 4-6] |
| **Validation of the checker itself** | StruSpec validates its oracle with a runtime differential, metamorphic relations, generated oracle cases, blind review and a provenance ablation, and reports the first imperfect blind pass [§4 pp. 6-8]. Libretto validates axes for redundancy and genre signal [§4.1] |
| **Local or open models** | WeaveMuse: local quantized deployment [§3.2 p. 2]. ChatMusician: open 7B [p. 6252]. ByteComposer: LLaMA2-70B SFT [§4.2 p. 6]. Text2Score: open-weight planners [Table 4 p. 6]. Decomposer: fine-tuned Qwen3-4B/8B [§3 p. 6]. SeraEdit: local processing for offline use [R1 §2.3] |
| **Open code** | Most rows have released code. Licences vary, and several repositories have no licence file |

### 4.2 What still appears new among the 16 works examined (stated as "not found among N = 16 examined", not "first")

The first-pass list had four items. Three are narrowed, and parts of item 2 are withdrawn, because M6(GPT)3, the DSL
works and SeraEdit's full text cover most of them.

1. **Narrowed: a typed plan language between the LLM and *seeded generative* engines, with a tested seeded replay of
   the generative expansion.**
   - Not new: an LLM plan expanded by non-neural engines into a multitrack song (M6(GPT)3); an LLM writing code in a
     typed, validated music language rendered deterministically (StruSpec, Decomposer, Okuda and Jo).
   - Not found among the 16: the two together, that is a *language* (grammar, validation, formatting) at the *plan*
     level, whose compiler runs seeded generative engines that write notes the LLM did not write.
     - M6(GPT)3's plan is a JSON template, and its engines are unseeded with no replay test.
     - In the Strudel and Tidal works the LLM still writes the patterns that become notes; Decomposer even forbids
       random modifiers.
     - Sera's seeded realizer (code only) re-pitches existing notes of a selection.
   - Tested in this paper: seeded replay on research-authored MGL (X1), offline. LLM authorship of MGL is observed
     only, so the claim must be split as the review asks (M6): "design (untested with LLM authorship)" and "tested:
     seeded replay of the offline path".
   - The increment over M6(GPT)3 is reproducibility of the offline path and a typed interface, not the plan-plus-engines
     idea. Seeded replay itself is generic, so this item is a design difference, not a capability no one has. LLM
     outputs are recorded, not reproducible. <!-- node: C01, C20 -->
2. **Narrowed: persistent track and note locks held by the workspace across commits, combined with stale-revision
   refusal, in one store shared by manual, MGL, agent, CLI and MCP edits.**
   - Withdrawn: "stale-base-revision refusal on AI-proposed music edits". SeraEdit has it, with constructed stale tests.
   - Withdrawn: "protected regions for AI edits". SeraEdit has per-patch protected scopes with constructed tests.
   - Not found among the 16: locks that persist in workspace state and bind every later commit from every actor
     (SeraEdit's scopes are declared per patch; IteraSong and DAWZY describe neither).
   - X4 did not test this property. Its lock was a flag inside the submitted whole score, from one CLI principal, with
     no AI actor (adversarial-review.md §4.1). Until the M5 cases are run, this item is design only, and the X4 claim
     must be worded as the review proposes.
   - SeraEdit measures false refusals; MidiGenesis does not. On edit safety, SeraEdit's evidence is stronger than ours.
     Any refusal guarantee holds only at the granularity checked and costs refused valid proposals (unmeasured).
     <!-- node: C07 -->
   - Checked leads (RP-592, 2026-12-12). Fernandes et al. 2026 (arXiv:2609.34994, incremental ABC editing) was read in
     full. It is a counted link for C07-R4, but it measures preservation offline and has no enforced lock, so it does not
     change the gap above
     (evidence/literature/C07.json). For section plans, M6(GPT)3 and Guo and Herremans 2025 were read in full and
     recorded as partial, not counted (C17.json). For plan realisers, Text2Score and the rule-aligned
     lyric-to-melody study (arXiv:2604.18489) were read in full and stand as contrary evidence (C03.json). The C07
     search covered arXiv as well as Crossref. "Not found" still means only: not found in these searches.
3. **One system that joins these pieces** (unchanged in substance):
   - a typed plan language and seeded engines;
   - a curated *propose-only* per-role tool subset;
   - a durable revisioned workspace;
   - provider budget governance;
   - offline by default, with an optional local Qwen or Claude.

   The novelty, if any, is in the integration and its computational tests, not in any single part. No single work among
   the 16 combines plan-level generation, a persistent edit workspace and propose-only tools. SeraEdit (editing),
   IteraSong (editing and MCP) and M6(GPT)3 (plan plus engines) each cover one side.
4. **Narrowed: perturbation, known-groups and gaming tests of the system's own symbolic metrics (diagnostics of
   selected constructs, not quality measures), with failures reported** (MG-287, X6). <!-- node: C13 (open) -->
   - Libretto validates its axes for redundancy and genre signal.
   - StruSpec validates its constraint *checker* with differential and metamorphic tests.
   - Not found among the 16: gaming or invariance tests aimed at symbolic metrics used as quality diagnostics.
   - Perturbation testing of evaluation metrics exists in the wider evaluation literature (Yang and Lerch 2020; Lerch et
     al. 2025), so this is a methodological difference, not a new method.

### 4.3 Claims we must NOT make

- **No better music, quality, coherence or creativity**, in absolute terms or against any system in this matrix.
  - No listening test was run, and none is in scope.
  - No matched comparison was run with ComposerX, CoComposer, ByteComposer, Libretto, Text2Score, IteraSong, M6(GPT)3,
    SeraEdit or StruSpec.
  - M6(GPT)3 reports a listening test against ComposerX and MMT; we have nothing comparable.
- **Not "plan DSL beats direct LLM notes".**
  - The direct-notes vs MGL arm (RQ01) is blocked.
  - X2 hit a ceiling and has no LLM arm.
  - The published evidence for plan-then-execute (Text2Score, MuseCoco) concerns trained executors and other
    representations.
  - StruSpec found that showing a correct structured contract *before* generation lowered first-attempt success
    (23.17% direct vs 18.67% with the gold contract) [§6.4 p. 13]. A typed intermediate language is not automatically a
    better generation interface.
- **Not that "compiles" or "validates" means correct.** StruSpec: 81.03% of generations compiled, but only 15.98% met
  every hard constraint [§6.1 pp. 10-11]. MGL validation is an admission check, not evidence that a plan meets the
  request.
- **Not that roles help.**
  - The roles-vs-generalist arm (RQ04) is blocked, and only 9 of 20 roles run.
  - The in-domain contrary result (CoComposer Table 2) must be cited.
  - In the wider literature separate specialized agents gained only conditionally: at matched budgets or workloads
    most comparisons found parity or loss. <!-- node: C04 -->
- **Not "first" anything**:
  - first MCP music system (IteraSong and DAWZY predate us);
  - first transactional, stale-checked or scope-protected music editing (SeraEdit, IteraSong);
  - first LLM-plan-plus-generator, including non-neural generators (M6(GPT)3, ByteComposer, Text2Score);
  - first LLM-written music-language code with deterministic rendering (StruSpec, Decomposer, Okuda and Jo);
  - first local-model music agent (WeaveMuse);
  - first open multitrack LLM composer.
  Say "not found among the 16 works we examined" and list them.
- **Not that the tools improve outcomes.**
  - Tool use varied from 0 to 520 calls with settings.
  - LLM tool-grounded diagnosis is blocked.
  - The diagnosis tool misled on 2 of 4 songs in the MCP trial (baseline.md §3 C05).
- **Not that metrics measure quality.** X6 and MG-287 are construct checks with failures. <!-- node: C13 (open) -->
  Pareto (X7) does not show that the composite discards trade-offs (its top 3 keeps non-dominated candidates at the
  rate of a random ranking), nor better selections. <!-- node: C14 -->
- **Not cross-machine or LLM-level determinism.** X1 covers one build, one machine and fixed research-authored inputs.
- **Not a privacy guarantee.** There is no traffic capture; RQ10 is deferred. The offline and remote boundaries are
  design rationale for reducing unnecessary disclosure; minimization does not bound inference, and after consent the
  provider receives the plan under its retention. <!-- node: C10 -->
- **Not edit safety beyond what X4 covered.**
  - X4 used a single process, sequential commands, the CLI path only, no AI actor, and a lock flag in the submitted
    score.
  - We have no false-refusal (completion) measure for realistic edits. SeraEdit and IteraSong both report one, so ours
    is a gap, not a strength.
  - Do not call X4 a test of "AI-proposed" edits (adversarial-review.md M5).

### 4.4 Open items before citing

Closed in this pass:
- SeraEdit read (R1 manuscript and code); the stale case is covered.
- ComposerX pages mapped to the ISMIR camera-ready.
- M6(GPT)3 and MusicAgent read in full.
- The DSL and live-coding category searched (§1).
- CoComposer Table 2 per-axis reading aligned with counterarguments.md and the manuscript (above ComposerX on all four
  axes, close to CoComposer except PC; adversarial-review.md C12).

Still open:
- If the SoftwareX version of record becomes reachable, check that the cited R1 sections and numbers are unchanged
  (the abstract already matches).
- M6(GPT)3: the IEEE ICMEW version (pp. 1-6) was not read. Check that the plan schema and evaluation match arXiv v3
  before citing page numbers.
- The two closed or abstract-only live-coding works (EvoLiveDJ, Agentic Live-Coding Companion) were not read. The
  companion's abstract (an agent writes Strudel layers) fits the category already covered by StruSpec and Decomposer.
- Check the model licences for ChatMusician and Text2Score on Hugging Face if availability is compared in the paper.
