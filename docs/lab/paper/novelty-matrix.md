# RP-025 Closest-work novelty matrix

Research lead, 2026-12-03. Literature is used for comparison only. No efficacy claim for MidiGenesis is drawn from
other systems' papers, and no matched comparison with any of these systems was run (scope.md).

## 1. Sources and how they were read

Identity was checked against the arXiv API (all arXiv items), Crossref and OpenAlex (SeraEdit), the ACL Anthology record
(ChatMusician) and the Zenodo API (ComposerX ISMIR version). Crossref has no published record for the other arXiv items
(searched by title, 2026-12-03). PDFs are cached in `out/paper-cache/` (gitignored). Code and licence status comes from
the GitHub API (2026-12-03); "no licence file" means the API reported none. The model licences on Hugging Face were not
checked.

| Key | Work | Identity | Read |
|---|---|---|---|
| ComposerX | Deng et al., *ComposerX: Multi-Agent Symbolic Music Composition with LLMs*, arXiv:2404.18081v2; Proc. ISMIR 2024, Zenodo doi:10.5281/zenodo.14877425 | arXiv API; Zenodo API | **Full text (arXiv v2, pp. 1-8)**. The ISMIR camera-ready was not compared page by page; page numbers below are arXiv v2 |
| ByteComposer | Liang et al., *ByteComposer: a Human-like Melody Composition Method based on Language Model Agent*, arXiv:2402.17785v2 | arXiv API | **Full text (pp. 1-8)** |
| CoComposer | Xing, Plaat, van Stein, *CoComposer: LLM Multi-agent Collaborative Music Composition*, arXiv:2509.00132v1 | arXiv API | **Full text (pp. 1-9, with appendix prompts)** |
| Libretto | Xu, *Libretto: Giving LLM Agents a Sense of Musical Structure*, arXiv:2606.22708v1 | arXiv API | **Full text (pp. 1-22, with appendix)** |
| SeraEdit | Gao, *SeraEdit: Scoped and validated language-guided MusicXML editing*, SoftwareX 36 (2026) 103158, doi:10.1016/j.softx.2026.103158, CC BY 4.0 | Crossref, OpenAlex | **Abstract only.** The full text returned HTTP 403 at ScienceDirect, and the Elsevier text-mining API returned a rate-limit error. Every SeraEdit cell is abstract-level |
| MuseCoco | Lu et al., *MuseCoco: Generating Symbolic Music from Text*, arXiv:2306.00110v1 | arXiv API | **Full text (main body, pp. 1-10)**. The appendices were not read in full |
| ChatMusician | Yuan et al., *ChatMusician: Understanding and Generating Music Intrinsically with LLMs*, Findings of ACL 2024, pp. 6252-6271, doi:10.18653/v1/2024.findings-acl.373 | ACL Anthology; arXiv:2402.16153 | **Full text (main body, ACL pp. 6252-6260)**. The appendices were not read in full; page numbers are the ACL printed pages |
| IteraSong (added) | Lu et al., *IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW*, arXiv:2611.29225v1 (AAAI demo format) | arXiv API | **Full text (pp. 1-5)** |
| Text2Score (added) | Bhandari et al., *Text2Score: Generating Sheet Music From Textual Prompts*, arXiv:2605.13431v2 | arXiv API | **Full text (pp. 1-7)** |
| WeaveMuse (added) | Karystinaios, *WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation*, arXiv:2509.11183v1 (ISMIR 2025 / LLM4MA) | arXiv API | **Full text (pp. 1-2, 3 pages in total)** |
| DAWZY (added) | Elkins et al., *DAWZY: A New Addition to AI powered "Human in the Loop" Music Co-creation*, arXiv:2512.03289v1 (NeurIPS 2025 AI for Music workshop) | arXiv API | **Full text (pp. 1-4)** |

Why these four were added:
- **IteraSong** is the closest prior work on the editing side. It has MCP tools over a persistent multitrack project,
  transactional revisions, rejection before mutation, a rule-based generator and a Qwen model.
- **Text2Score** is the closest prior work on the plan side. An LLM writes a structured bar-wise plan that a separate
  executor turns into notes, and the paper includes open-weight planners.
- **WeaveMuse** is a local, open-model music agent with tool orchestration.
- **DAWZY** is an MCP music-production assistant with atomic, undoable edits.

Considered but not added as rows:
- MusicAgent (Yu et al., EMNLP 2023 demo, arXiv:2310.11954). Only pp. 1-4 were skimmed. It routes requests to music
  tools (for example MuseCoco), mostly for understanding and audio.
- NotaGen, MIDI-LLM, Text2midi and MetaScore are trained end-to-end generators, cited in the full texts above. They are
  further from an LLM-plan-plus-engine design.
- M6(GPT)3 (an LLM plan seeding a genetic algorithm, cited by Text2Score p. 2) is a lead that was not read and should
  be checked before submission.

## 2. MidiGenesis row: status of each feature (from baseline.md and experiments.md only)

Status words:
- **implemented**: code exists.
- **tested-repo**: a named repository test exists; this paper did not re-run it.
- **tested-X*n***: measured in this paper's preregistered offline experiments.
- **observed**: seen in exploratory provider logs; not confirmatory.
- **planned**: does not exist in the product.

| Feature | Status | Evidence |
|---|---|---|
| LLM writes an MGL plan; seeded engines compile it to multitrack MIDI | MGL compile: implemented, tested-repo, **tested-X1** (60/60 byte-identical compiles). LLM-authored MGL: observed only (MG-286, MG-375, P1a) | baseline.md §3 C01-C03, §4.3; experiments.md X1, §4 |
| Direct-notes path (an LLM writes notes per 8-bar window) also exists; MGL can carry explicit THEME notes | implemented, observed | baseline.md §3 C01; §4.1 song trial |
| Deterministic compilation for a fixed build, input and seed | **tested-X1** (72/72 `generate`, 60/60 `mgl compile`, one machine) | experiments.md X1 |
| 20 role profiles | implemented, tested-repo. Only 9 roles run in the AI song flow; roles vs generalist is **blocked** (needs provider) | baseline.md §3 C04; preregistration.json blocked_arms |
| Curated propose-only per-role tools (at most 20) and an MCP registry (70 contracts, count to re-check) | implemented, tested-repo, observed (0 to 520 tool calls depending on settings). LLM tool-grounded diagnosis is **blocked** | baseline.md §2, §3 C05, §4.3 |
| Workspace revisions, track/note locks, stale-revision refusal, transactional commits | implemented, tested-repo, **tested-X4** (240/240 fault edits refused with state unchanged; 80/80 controls accepted; single process, sequential) | baseline.md §3 C07; experiments.md X4 |
| About 110 symbolic metrics, gates and Pareto ranking | Metrics: implemented, tested-repo, **tested-X6** (construct checks; 39 of 110 reachable via CLI). Pareto: tested-repo, **tested-X7** (descriptive). MG-287 negative results | baseline.md §3 C13-C14, §4.2; experiments.md X6, X7; deviations.md 5 |
| Offline by default; local Qwen; consent and budget | Network policy: tested-repo, no traffic capture (**deferred**). Local Qwen: observed. Budget: tested-repo, observed. All X1-X7 runs were offline | baseline.md §3 C10-C12; experiments.md §2 |
| Album layer | **planned** (no product feature) | baseline.md §3 C18 |
| Evaluation by listening or human study | **none** (excluded by scope) | scope.md |
| Availability | Public GitHub repository, MIT licence (GitHub API 2026-12-03). The release tag is held (OD-4) | baseline.md §3 (Release HOLD) |

## 3. Matrix

Cells give the finding, then the evidence as "paper, section/page".

### 3a. Generation side

| Work | What the LLM produces | Deterministic compilation of LLM output | Multi-agent / roles | Tool use |
|---|---|---|---|---|
| **MidiGenesis** | Plan DSL (MGL: sections, arrangement, engine choices, optional explicit THEME notes). A direct-notes path also exists [baseline.md §3 C01-C02] | **Yes**: seeded C++ engines; byte-identical for a fixed build, input and seed [experiments.md X1] | 20 role profiles; 9 run in the AI song flow [baseline.md §3 C04] | Curated propose-only per-role subset of an MCP registry; tool loop [baseline.md §3 C05] |
| ComposerX | ABC notation written directly by role agents [ComposerX, §2.3.1 p. 3; Table 4 p. 7] | No: the LLM writes the notes; ABC is only parsed or converted [§2.3.2 p. 4] | Yes: leader, melody, harmony, instrument, reviewer and arrangement agents (AutoGen group chat, at most 12 rounds) [§2.3.1 p. 3; §3.1 pp. 4-5] | None. It states it works without external tools [§1 contributions, p. 2] |
| ByteComposer | Musical attributes plus ABC: the Expert LLM selects attributes; the Generator is GPT-4 (ABC) or a trained TunesFormer-Plus [§3 p. 3; §3.3 pp. 4-5; Fig. 4 p. 6] | No: TunesFormer-Plus is a trained GPT-2 sampler [§3.3 p. 5; §4.2 p. 6] | Staged single agent with Expert, Generator, Voter and Memory modules; not role-playing peers [§3 p. 3] | Yes: an "Eval Tools-box" (music21 plus an ABC parser); a generator invoked through control codes [Fig. 2 p. 5; §5.2 p. 7; Table 1 p. 7] |
| CoComposer | ABC notation written directly [§2 pp. 2-3; Tables 4-5 pp. 7-8] | No [§2 p. 3] | Yes: leader, melody, accompaniment, revision and review agents (AutoGen) [Table 1 p. 2; §2 pp. 2-3] | None described; a revision agent fixes ABC timing and format [§2 p. 3; Table 6 p. 8] |
| Libretto | An LLM-native note grammar: bar blocks, chord label, pitch@onset-slot>duration per voice [§3 "Grammar" p. 4; App. A pp. 15-17] | Partly: the grammar renders to MIDI by a direct encoding, not a plan compiler; the notes come from the LLM [§1 contributions p. 2; §3 p. 4] | Single agent (Claude Code, Opus 4.8) [§3 p. 4] | A system-driven generate-measure-revise loop with retrieval from two knowledge bases. Tool-call mechanics are not described [§3 "Agent loop", "Knowledge bases" p. 5] |
| SeraEdit | "ScorePatch" edit transactions on MusicXML [abstract only] | Deterministic validation of patches (abstract only); generation is not the aim | Not stated (abstract only) | Not stated (abstract only) |
| MuseCoco | Attributes, predicted by a fine-tuned BERT-large classifier, not a generative LLM. ChatGPT only synthesizes training text [§3.3 p. 5; §3.4 p. 6] | No: a trained 203M/1.2B Linear Transformer samples REMI-like tokens [§4.1 p. 7; Table 8 p. 10] | No [Fig. 1 p. 4] | No |
| ChatMusician | ABC notation written directly by a fine-tuned LLaMA2-7B [§2.2 p. 6253; §4.1 p. 6257] | No | No | No |
| IteraSong | Calls to editing primitives (MCP tools) at global, track, section and bar/note level; no plan DSL [System Design pp. 1-2; Table 1 p. 2] | Partly: deterministic primitives plus a rule-based pop generator for drafts and generative edits [p. 2 "Hierarchical Editing Primitives", "Implementation"] | Single LLM agent (Qwen-Max) [p. 2] | **Yes, MCP** (stdio client-server), including observation and DAW-control tools [p. 2; App. A p. 4] |
| Text2Score | A structured bar-wise plan (instruments, range, density, tempo, metre, key, pitch-class harmony, dynamics) [§"The Structural Plan" p. 3, eq. 1] | No: a trained NotaGen-style decoder with a ModernBERT plan encoder generates ABC [§"Model Architecture" p. 3] | No (one orchestrator LLM) [p. 3 "LLM Guided Generation"] | No |
| WeaveMuse | Tool graphs and tool arguments. Notes come from NotaGen or ChatMusician tools [§2.1-2.2 p. 1; §3 p. 2] | No: the tools are neural generators [§2.2 p. 1] | Yes: a manager agent plus specialist agents (smolagents) [§2.1 p. 1] | Yes: tool router with constraint schemas and structured decoding [Abstract; §2.1 p. 1; §3 p. 2] |
| DAWZY | Lua ReaScript code and MCP calls for REAPER; mainly audio, effects and track operations [§2.2 p. 2; §2.3 p. 3] | Partly: utility scripts are fixed; other code is generated each time [§2.3 p. 3] | No | **Yes, MCP**: state query, effect parameters, beat generation [§2.2 p. 2] |

### 3b. Edits, evaluation, deployment, availability

| Work | Edit transactions / locks | Evaluation | Offline / local model | Availability |
|---|---|---|---|---|
| **MidiGenesis** | Revisioned workspace; stale-base and lock refusal; invalid edits refused [tested-X4; baseline.md §3 C07, C09] | Objective only: about 110 metrics with construct checks (X6), Pareto (X7), determinism (X1), roundtrip (X5). No listening test (excluded). Prior negative results in MG-286 and MG-287 [experiments.md; baseline.md §4.2] | Offline default; local Qwen through LM Studio (observed); Claude through API with consent and budget [baseline.md §3 C10-C12, §4.3] | Public repository, MIT licence (GitHub API 2026-12-03); release held |
| ComposerX | None. The reviewer loop revises whole parts [§2.3.2 p. 4] | Generation success rate and ABC length [Tables 5-6 p. 7]. Three listening tests: A/B against single-agent baselines, a Turing test and comparison with other models [§3.2.2 p. 6; §3.3 pp. 7-8; Table 7 p. 8] | No: GPT-4-Turbo, GPT-4-0314 and GPT-3.5 through the API [§3.2.2 p. 6; §1 p. 1] | Code link [§1 footnote 3, p. 1]; repository has no licence file |
| ByteComposer | No transactions. A "State Memory Tree" allows return to earlier nodes [§3.4 p. 5] | Objective error and accuracy rates (TSER, IRER, SICR, AAA, VA) [§5.1-5.2, Table 2 p. 7]. Ratings by 15 professionals [§5.3 pp. 7-8; Tables 4-5 p. 8] | Open-weight LLaMA2-70B SFT variant [§3.2 p. 4; §4.2-4.3 p. 6]; running locally is not discussed | No code link found in the paper |
| CoComposer | None | AudioBox-Aesthetics predictor on rendered audio (20 prompts), including a single-agent GPT-4o baseline; generation success [§3 p. 3; Table 2 p. 4]. No listening test | No: GPT-4o, DeepSeek-V3 and Gemini; deployment not stated [§3 p. 3] | Code [§1 footnote 1, p. 1]; repository has no licence file |
| Libretto | No transactions. Keeps the best candidate; the grammar is designed for local edits [§3 "Agent loop" p. 5; Table 1 p. 6] | Objective: 29 corpus-percentile structural axes, calibrated gates, copy risk; validity checks of representation and axes [§3 p. 5; §4.1 Tables 1-2 pp. 6-8; App. B]. Pass rates [Table 3 p. 9]. No listening test reported | No: Claude Code (Opus, Sonnet, Haiku compared) [§3 p. 4; Table 3 p. 9] | Code and site [§"Code and Website" p. 11]; MIT LICENSE file in the repository (GitHub API reports NOASSERTION) |
| SeraEdit | **Yes** (abstract only): scoped, source-bound patch transactions with deterministic validation, rollback and user review. 180/180 constructed invalid patches rejected (after a detector fix); 3/20 valid controls rejected; 34 executable tasks wrongly refused | Objective editing success (for example 72/110 vs 63/110) and non-target change counts (abstract only) | Local processing supports offline use; optional remote models receive score context (abstract only) | "Reusable editing and evaluation software" (abstract only); Windows desktop package; code licence not checked |
| MuseCoco | None | Objective attribute accuracy (ASA) [§4.1 p. 7; Table 4 p. 8]. User study with musicians (21 prompts against GPT-4 via the web UI and BART) [§4.2 p. 8] | Trained models; no cloud LLM at inference [§3 p. 4; §4.1 p. 7] | Code in microsoft/muzic [p. 1]; MIT licence; repository archived (GitHub API) |
| ChatMusician | None | Objective: parse success, repeat-sign rate, task percentile scores, MusicTheoryBench, MMLU [Tables 4-6 pp. 6259-6260; Fig. 5 p. 6258]. Listening study [Fig. 6, §5.2.1 p. 6259] | Open 7B model and code [Abstract p. 6252; §6 p. 6260] | Code, model and data released [Abstract p. 6252]; code repository has no licence file; model licence not checked |
| IteraSong | **Yes**: transactional commits create revisions; failed operations leave state unchanged; undo, redo and rollback; pre-mutation target and argument validation [p. 2 "Safety Control", "State Control"]. No locks or stale-base check described | Functional: 20 ten-turn sessions; 145/160 tasks (20/20 observations plus 125/140 mutations), 40/40 safe rejections, 200/200 state consistency [p. 2; App. A Table 2 p. 4]. No perceptual evaluation [App. C p. 4] | No: Qwen-Max (hosted) [p. 2] | Video link only; no code link found |
| Text2Score | None. The plan can be inspected and overridden before generation [p. 7] | Objective playability, readability, adherence and CLaMP3 [Table 2 p. 5]. 24 expert musicians [Table 3 p. 6]. A matched comparison against ComposerX re-run with GPT-5.1 [§Baselines p. 5] | Open-weight planners (Gemma 4 31B/12B, Qwen2.5 14B, GLM-4.1V 9B) tested as an ablation; local deployment not stated [Table 4 p. 6; p. 7] | Code, data and prompts released [p. 1 footnote 1]; dataset non-commercial [p. 1]; repository has no licence file |
| WeaveMuse | None described | None reported: a work-in-progress system description [§3.3 p. 2] | **Yes**: local quantized tiers (Qwen3-Coder-30B on one A40) or hosted HF API [§3.1-3.2 p. 2] | Code [p. 2 footnote 1]; repository has no licence file; paper CC BY 4.0 |
| DAWZY | **Partly**: atomic scripts plus undo; refreshes state before mutation [Abstract p. 1; §2.3 p. 3]. No locks or revision check described | Task success (4 tasks × 3 trials × 4 LLMs) [§3.1 p. 3]; comparison with Ableton-MCP [Table 1 p. 4]; MOS from 21 participants [§3.3 p. 4] | Partly: BasicPitch and MusicGen-small run locally; the LLM is GPT-5 (open-weight baselines did worse) [§2.2 pp. 2-3; §3.1 p. 3] | "Code (anonymous)" link [p. 1 footnote 2] |

## 4. What is and is not novel

### 4.1 Not novel on its own (prior work already has it)

| Feature | Prior work that has it |
|---|---|
| **An LLM plans and a separate stage writes the notes** | ByteComposer: LLM attributes into a trained generator [§3.3 pp. 4-5]. MuseCoco: text, then attributes, then music, with a BERT classifier rather than an LLM [§3.1 p. 4]. Text2Score: an LLM bar-wise plan executed by a trained decoder, including open-weight planners [p. 3; Table 4 p. 6]. Text2Score already reports a matched comparison of plan-then-execute against direct LLM composition (ComposerX) and in its favour. Any "plan beats direct notes" statement would be *their* result, not ours |
| **Role-specialized multi-agent composition** | ComposerX [§2.3.1 p. 3]; CoComposer [Table 1 p. 2]; WeaveMuse [§2.1 p. 1]. **Counterevidence on benefit:** a single GPT-4o agent scored at or above ComposerX on all four AudioBox-Aesthetics axes and close to CoComposer [CoComposer Table 2 p. 4]. ComposerX's multi-agent output was valid in only 50% of Text2Score's prompts at 4,484 calls [Text2Score Table 2 p. 5; p. 6] |
| **MCP or tool use for music** | IteraSong: MCP editing primitives over a persistent multitrack project [pp. 1-2]. DAWZY: MCP tools for a DAW [§2.2 p. 2]. WeaveMuse: tool routing with constraint schemas [§2.1 p. 1]. ByteComposer: evaluation tools [§5.2 p. 7]. MusicAgent (skimmed) |
| **Transactional or validated edits with rollback** | IteraSong: transactional revisions, pre-mutation validation, 40/40 safe rejections [p. 2; App. A p. 4]. SeraEdit: validated patch transactions, rollback, 180/180 constructed errors rejected, plus a reported protection/completion trade-off (abstract only). DAWZY: atomic scripts, undo, state refresh before mutation [§2.3 p. 3] |
| **Deterministic, rule-based note generation behind an LLM** | IteraSong's rule-based pop generator serves both drafts and generative edits [p. 2]. Rule-based and procedural algorithmic composition in general is decades old (not reviewed here) |
| **Objective symbolic metrics, gates and revision against them** | Libretto: 29 calibrated axes, extreme-axis and copy-risk gates, revise loop, axis-validity checks [§3-4 pp. 4-9]. ByteComposer: error-rate metrics [Table 2 p. 7]. Text2Score: playability and readability metrics labelled as diagnostic proxies [p. 4]. ChatMusician: parse success and structure proxies [Tables 4-5] |
| **Local or open models** | WeaveMuse: local quantized deployment [§3.2 p. 2]. ChatMusician: open 7B [p. 6252]. ByteComposer: LLaMA2-70B SFT [§4.2 p. 6]. Text2Score: open-weight planners [Table 4 p. 6]. SeraEdit: offline local processing (abstract only) |
| **Open code** | Most rows have released code. Licences vary, and several repositories have no licence file |

### 4.2 Combinations that appear new among the eleven works read (stated as "not found", not as "first")

1. **An LLM-authored typed plan DSL, compiled by deterministic seeded engines to multitrack MIDI, with tested
   byte-identical reproduction** (X1).
   - Text2Score's plan is a fixed attribute schema executed by a stochastic trained decoder.
   - IteraSong's LLM chooses edit primitives; it does not write a compilable plan.
   - Libretto's LLM writes the notes.
   - None of the works read reports a byte-level reproducibility test of the generation path.
2. **Track and note locks plus stale-base-revision refusal on AI-proposed music edits**, measured with injected faults
   and a positive control (X4).
   - IteraSong and DAWZY validate targets and keep state on failure, but neither describes locks or optimistic
     revision checks.
   - SeraEdit's "source-bound" transactions may cover the stale-revision case. Its full text was not read, so this
     difference is **unconfirmed**.
3. **One system that joins these pieces**: a typed plan, deterministic engines, a curated *propose-only* per-role tool
   subset, a durable revisioned workspace and provider budget governance, offline by default with an optional local
   Qwen or Claude.
   - The novelty, if any, is in the integration and its computational tests, not in any single part.
4. **Construct-validity tests of the system's own metrics with reported failures.**
   - These are invariance, known-groups and gaming checks; see MG-287 and the X6 replication.
   - Libretto validates its axes for redundancy and genre signal but does not report perturbation or gaming tests.
   - This is a methodological difference, not a superior metric set.

### 4.3 Claims we must NOT make

- **No better music, quality, coherence or creativity**, in absolute terms or against any system in this matrix. No
  listening test was run, and none is in scope. No matched comparison with ComposerX, CoComposer, ByteComposer, Libretto,
  Text2Score or IteraSong was run.
- **Not "plan DSL beats direct LLM notes".**
  - The direct-notes vs MGL arm (RQ01) is blocked.
  - X2 hit a ceiling and has no LLM arm.
  - The published evidence for plan-then-execute (Text2Score, MuseCoco) concerns trained executors and other
    representations.
- **Not that roles help.** The roles-vs-generalist arm (RQ04) is blocked, only 9 of 20 roles run, and the in-domain
  contrary result (CoComposer Table 2) must be cited.
- **Not "first" anything**:
  - first MCP music system (IteraSong and DAWZY predate us);
  - first transactional music editing (IteraSong, SeraEdit);
  - first LLM-plan-plus-generator (ByteComposer, Text2Score);
  - first local-model music agent (WeaveMuse);
  - first open multitrack LLM composer.
  Say "among the works we read" and list them.
- **Not that the tools improve outcomes.**
  - Tool use varied from 0 to 520 calls with settings.
  - LLM tool-grounded diagnosis is blocked.
  - The diagnosis tool misled on 2 of 4 songs in the MCP trial (baseline.md §3 C05).
- **Not that metrics measure quality.** X6 and MG-287 are construct checks with failures. Pareto (X7) shows that
  trade-offs exist, not better selections.
- **Not cross-machine or LLM-level determinism.** X1 covers one build, one machine and fixed inputs.
- **Not a privacy guarantee.** There is no traffic capture; RQ10 is deferred.
- **Not edit safety beyond what X4 covered.** X4 used a single process, sequential commands and the CLI path only. We
  have no false-refusal (completion) measure for realistic edits. SeraEdit and IteraSong both report one, so ours is a
  gap, not a strength.

### 4.4 Open items before citing

- Obtain SeraEdit's full text (it is CC BY 4.0; retry the publisher PDF or the text-mining API later). Then confirm
  what "source-bound" means and whether it covers stale revisions.
- Compare the ComposerX ISMIR 2024 camera-ready (Zenodo 14877425) with arXiv v2 for page numbers.
- Read M6(GPT)3 (cited by Text2Score) and MusicAgent in full, to check for an LLM-plan-plus-procedural-engine design.
- Check the model licences for ChatMusician and Text2Score on Hugging Face if availability is compared in the paper.
