# B3: literature scan, LLM tool use and agents for symbolic music and nearby domains

Date: 2026-12-10 (EST). Author: doc-only research agent B3 for the research lead. Status: proposal. No claim JSON,
argument node, manuscript text or generated register was changed. Nothing was built, run or paid for.

Question behind the scan: **do MCP or function-call tools improve full MIDI songs?** The scan looks for (a) LLM
agents with tool calls for music, (b) tool calls in other creative or structured generation, (c) LLM symbolic-music
generation and its evaluation, and (d) tools-on versus tools-off (or plan-only) comparisons that measure end-task
quality.

## Method

- Duplicates: every candidate arXiv id was searched in `docs/lab/paper/SOURCES.md` and across `docs/lab/` (the PDF
  folder skipped). Dropped as already registered in SOURCES.md: ReAct (2210.03629), Toolformer (2302.04761),
  CRITIC (2305.11738), Huang et al. self-correction (2310.01798), CodeAct (2402.01030), tau-bench (2406.12045),
  Self-Refine (2303.17651), Reflexion (2303.11366), MINT (2309.10691, cited in C06.json), SymPAC (2409.03055),
  Zhou et al. LLM music reasoning (2407.21531), and the novelty-matrix systems (ComposerX, ByteComposer, CoComposer,
  MusicAgent, WeaveMuse, DAWZY, IteraSong, Libretto, ChatMusician, Text2Score, M6(GPT)3). Also not repeated: the
  area-(b) rows of `lit-sweep-2026-12.md` (Derivation Depth 2610.29060, LLM2Fx-Tools 2512.01559, RIME 2607.19605,
  SAFEdit 2604.25737, ARRANGE 2611.29283, ScorePrompts, ScoreSpeak, CHORUS). Those are cross-referenced below.
- Identity: each work was checked against the arXiv API (title, authors, first-version date, comment, DOI field).
  Venues are given only when the arXiv comment states one. No Crossref record was checked, so no journal DOI is
  claimed; the arXiv DOI form is 10.48550/arXiv.&lt;id&gt;.
- Reading: the arXiv HTML full text was fetched for 18 of the 20 works (no PDF downloaded) and read for the
  introduction, method, evaluation, results and limitation passages. The HTML-to-text step dropped many inline
  numbers rendered as math; numbers that only survived in the abstract are marked "(abstract)". Two works were read
  from the abstract only and are marked **abstract only**.
- Search: arXiv API keyword queries (MCP with music, function calling with music, tool use with symbolic music,
  MCP benchmarks, tool overuse, LLM Blender agents, multi-agent song). Semantic Scholar was not used.
- Relation to MidiGenesis novelty: **S** supports the gap MidiGenesis claims, **X** contradicts or narrows it,
  **N** neutral (background or design input). Claim ids follow `docs/lab/paper/argument-nodes/`.

## Summary table

| # | Work | Id | Read | Domain | Tools vs no tools measured? | Rel. |
|---|---|---|---|---|---|---|
| 1 | Zhang et al. 2023, Loop Copilot | arXiv:2310.12404v2 | full text | music (audio loops), LLM orchestrates models | No (usability only, N=8) | S |
| 2 | Ding et al. 2024, SongComposer | arXiv:2402.17645v2 (ACL 2025 main, per comment) | full text | symbolic lyrics+melody, trained LLM | No | N |
| 3 | Wang et al. 2025, CSyMR-Bench | arXiv:2601.11556v2 | full text | symbolic music QA, music21 tools | **Yes** (tools vs CoT, same model) | X (narrows C05) |
| 4 | Dai et al. 2025, MSU-Bench | arXiv:2511.20697v4 (ACL 2026 main, per comment) | full text | ABC score understanding | No | N |
| 5 | Liu et al. 2023, WavJourney | arXiv:2307.14335v2 | full text | audio composition via LLM-written program | No | N |
| 6 | Doh, Choi, Nam 2025, TalkPlay-Tools | arXiv:2510.01698v4 (NeurIPS 2025 AI4Music workshop, per comment) | full text | music recommendation, tool calling | Yes (tool calling vs LM+BM25) | N |
| 7 | Hu et al. 2024, SceneCraft | arXiv:2403.01248v1 | full text | 3D scenes as Blender code | Partly (ablations, vs BlenderGPT) | N |
| 8 | Lu et al. 2025, LL3M | arXiv:2508.08228v1 | full text | 3D assets as Blender code | Qualitative vs BlenderMCP | N |
| 9 | Shen et al. 2023, HuggingGPT | arXiv:2303.17580v4 | full text | LLM controller over model tools | No (controller LLMs compared) | N |
| 10 | Song et al. 2025, Help or Hurdle? (MCPGauge) | arXiv:2508.12566v1 | full text | MCP on QA, reasoning, code | **Yes** (with vs without MCP) | S (tools not a given) |
| 11 | Jia et al. 2025, OSWorld-MCP | arXiv:2510.24563v2 | full text | computer-use agents | **Yes** (GUI-only vs GUI+MCP) | N |
| 12 | Luo et al. 2025, MCP-Universe | arXiv:2508.14704v1 | full text | real MCP servers incl. 3D design | No (frameworks compared) | N |
| 13 | Wang et al. 2025, MCP-Bench | arXiv:2508.20453v1 | full text | 28 MCP servers, 250 tools | No | N |
| 14 | Wu et al. 2025, MCPMark | arXiv:2509.24002v1 | **abstract only** | MCP CRUD tasks | No | N |
| 15 | Mo et al. 2025, LiveMCPBench | arXiv:2508.01780v2 | **abstract only** | 70 servers, 527 tools | No | N |
| 16 | Zhuang et al. 2023, ToolQA | arXiv:2306.13304v1 | full text | QA needing external data | **Yes** (LLM/CoT vs tool agents) | N |
| 17 | Qian et al. 2025, SMART | arXiv:2502.11435v2 (ACL 2025 Findings, per comment) | abstract plus skim | tool overuse | Yes (tool rate vs accuracy) | N |
| 18 | Zeng et al. 2026, The Tool-Overuse Illusion | arXiv:2604.19749v1 | abstract plus skim | tool overuse | Yes | N |
| 19 | Liu 2026, More Is Not Always Better (CCI) | arXiv:2605.05716v1 | full text | agent scaffolding factorial | **Yes** (32 component subsets) | S (tools not a given) |
| 20 | Hu et al. 2026, Beyond the Model: harness effects | arXiv:2609.32459v1 | full text | software-engineering agents | Yes (component ablation) | N |

Count: 20 works, 2023-2026. 6 music, 3 creative/structured generation, 6 MCP benchmarks, 5 tool-versus-no-tool or
scaffolding studies.

## Per-source entries

### A. Music: LLM agents, tools and symbolic generation

**1. Loop Copilot.** Zhang, Y., Maezawa, A., Xia, G., Yamamoto, K., et al. (2023). *Loop Copilot: Conducting AI
Ensembles for Music Generation and Iterative Editing.* arXiv:2310.12404v2. Preprint (no venue in the arXiv record).
- Claims: an LLM controller reads user intent in a multi-round dialogue, picks specialised backend music models and
  keeps a shared "Global Attribute Table" so attributes stay consistent across edits.
- Design: mixed-methods user study, N=8 volunteers in music and audio technology. SUS mean 75.31 (SD 15.32); TAM
  perceived usefulness 3.58, ease of use 3.89. Semi-structured interviews.
- Limitation: no comparison arm (no tools-off or single-model baseline); audio loops, not symbolic songs; N=8.
  Participants reported limited control ("Add a rhythmic guitar" not reflected) and that onboarding examples were
  needed.
- Relevance: the closest "LLM conducts music tools" design outside the matrix. It shows the shared-state idea
  (cf. MidiGenesis's Song Workspace) but gives no evidence that tool use raises song quality.
- Novelty: **S**. No quality comparison, no symbolic output.

**2. SongComposer.** Ding, S., Liu, Z., Dong, X., Zhang, P., et al. (2024). *SongComposer: A Large Language Model
for Lyric and Melody Generation in Song Composition.* arXiv:2402.17645v2; ACL 2025 main conference (arXiv comment).
- Claims: a music-specialised LLM (extended note vocabulary, word-level lyric-note tuples, motif-then-phrase training)
  beats GPT-4 and GPT-3.5 (few-shot) on lyric-to-melody, melody-to-lyric, continuation and text-to-song.
- Design: objective metrics on held-out pairs; subjective study with 30 participants rating 10 instances per task;
  ablations (phrase tokens, pitch initialisation, alignment level).
- Limitation: vocal line only (no multi-track arrangement); GPT baselines are few-shot direct generation, not tool
  use; outcome scales are the authors' own.
- Relevance: evidence that untrained general LLMs writing notes directly are weak on songs, the premise of C01. It
  is a trained model, outside MidiGenesis's "no music training" scope.
- Novelty: **N**. Different route (training). Useful as a contrast row for C01.

**3. CSyMR-Bench.** Wang, B., Vishe, Y., Xu, X., Novack, Z., et al. (2025). *CSyMR: Benchmarking Compositional
Music Information Retrieval in Symbolic Music Reasoning.* arXiv:2601.11556v2. Preprint.
- Claims: a ReAct-style controller calling 16 strictly typed music21 analysis operators beats LLM-only prompting on
  compositional questions about symbolic scores.
- Design: 126 multiple-choice questions (exam and Reddit sources). Arms, all on GPT-4.1-mini: zero-shot, few-shot,
  CoT, CoT few-shot, vanilla ReAct without music tools, ReAct with music21 tools. Outcome: accuracy per category.
  Tools gave 5-7 points absolute accuracy gain (abstract). Gains were concentrated on analysis-heavy categories and
  negligible on metadata or style categories (e.g. genre judgement). Vanilla ReAct without tools did not beat CoT.
- Limitation: small n (126), multiple choice, one backbone for the arm comparison, no interval reported in the text
  read; analysis, not generation.
- Relevance: the only work found that measures a **musical** tool set against matched no-tool arms on the same
  model. It isolates "reasoning structure" (ReAct without tools) from "tools". The pattern (help on rule-checkable
  analysis, not on style) is what MidiGenesis should expect for songs.
- Novelty: **X (narrows C05).** C05's strongest counterargument says "no study measures musical-tool diagnoses".
  CSyMR measures musical-tool analysis accuracy (not diagnosis of generated songs). The wording should be narrowed to
  "no study measures musical tools on generated songs" or cite CSyMR as a partial counterexample. It does not touch
  the generation gap.

**4. MSU-Bench.** Dai, C., Yang, Y., Li, K., Zhou, H., et al. (2025). *Musical Score Understanding Benchmark:
Evaluating Large Language Models' Comprehension of Complete Musical Scores.* arXiv:2511.20697v4; ACL 2026 main
(arXiv comment).
- Claims: 1,800 human-curated generative QA pairs over complete scores at four levels (onset to texture and form);
  more than fifteen models show modality gaps (ABC text vs PDF image), unstable level-wise results and poor
  multi-level correctness; fine-tuning helps (abstract and introduction).
- Design: zero-shot and fine-tuned evaluation; LLMs read ABC, VLMs read PDF.
- Limitation: understanding, not generation; no tool arm.
- Relevance: LLMs reading a whole score in text are unreliable at higher levels. That is a reason to give an LLM
  analysis tools instead of asking it to read raw notes, but the paper does not test tools.
- Novelty: **N.**

**5. WavJourney.** Liu, X., Zhu, Z., Liu, H., Yuan, Y., et al. (2023). *WavJourney: Compositional Audio Creation
with Large Language Models.* arXiv:2307.14335v2. Preprint (no venue in the arXiv record).
- Claims: GPT-4 writes a structured JSON "audio script", which is compiled into a program whose lines call
  task-specific audio models; this reaches state-of-the-art results on text-to-audio benchmarks and engages
  listeners in a storytelling benchmark.
- Design: objective metrics on AudioCaps and Clotho; subjective protocol with five storytelling metrics; a
  compilation-success comparison of Llama2-70B-Chat against GPT-4 as script writer.
- Limitation: authors state extensibility limits of the fixed script format; Llama2-70B often produced malformed
  scripts; music is one element among speech and effects; no plan-only vs direct-generation arm in the passages read.
- Relevance: the "LLM writes a structured plan, a deterministic compiler calls tools" pattern, close to MGL plus
  generators. Shows the script format is a weak point for smaller models (cf. Qwen 0 tool calls in P1a).
- Novelty: **N.** Audio, not MIDI.

**6. TalkPlay-Tools.** Doh, S., Choi, K., Nam, J. (2025). *TalkPlay-Tools: Conversational Music Recommendation with
LLM Tool Calling.* arXiv:2510.01698v4; NeurIPS 2025 AI for Music workshop (arXiv comment).
- Claims: a Qwen3 LLM that plans calls to SQL filters, BM25, dense and generative retrieval beats BM25 and an
  LM+BM25 baseline on zero-shot conversational music recommendation (Hit@K).
- Design: one benchmark, three arms, Hit@{1,10,20}.
- Limitation: retrieval, not generation; workshop paper; one model family.
- Relevance: a matched "tool calling vs no tool calling" result in a music product setting. Tools helped where the
  task is lookup-like.
- Novelty: **N.**

### B. Tool calls in other creative or structured generation

**7. SceneCraft.** Hu, Z., Iscen, A., Jain, A., Kipf, T., et al. (2024). *SceneCraft: An LLM Agent for Synthesizing
3D Scene as Blender Code.* arXiv:2403.01248v1. Preprint record (no venue in the arXiv comment).
- Claims: an agent that writes a scene graph, then Blender Python with numeric constraints, then refines with a
  vision-language reviewer and a learned function library, beats BlenderGPT; ablations removing each component lower
  the scores.
- Design: 40 synthetic queries with human-written constraint scoring functions; CLIP score; Sintel movie scenes;
  human preference ratings. Reported 45.1% and 40.9% CLIP-score improvement over BlenderGPT.
- Limitation: CLIP and author-written constraint functions as outcomes; small synthetic set; the reviewer is a model.
- Relevance: plan (relational graph) then code then checked revision, in a creative domain. Ablation design (remove
  one component at a time) is a template for a tools-on/off arm.
- Novelty: **N.**

**8. LL3M.** Lu, S., Chen, G., Dinh, N. A., Lang, I., et al. (2025). *LL3M: Large Language 3D Modelers.*
arXiv:2508.08228v1. Preprint.
- Claims: a multi-agent system (planner, retrieval over Blender docs, coder, critic, verifier) writes Blender code for
  3D assets; it gives richer assets than **BlenderMCP**, a single LLM (Claude) calling Blender functions through MCP.
- Design: qualitative comparison with BlenderMCP on the same prompts; code-complexity counts for the retrieval
  component; user-guided edits; ablations.
- Limitation: the BlenderMCP comparison is qualitative (figures), with no rated or blind measure in the passages read;
  multi-agent structure and retrieval are confounded with the MCP-vs-code contrast.
- Relevance: the nearest public contrast of "one LLM with MCP tools" against "agents writing code in the target
  language" in a creative domain, the same axis as MCP tools vs MGL text in MidiGenesis. Also shows the
  edit-existing-code effect: without the prior code, the coder rewrites the asset from scratch (cf. locked edits).
- Novelty: **N.** Weak evidence either way.

**9. HuggingGPT.** Shen, Y., Song, K., Tan, X., Li, D., et al. (2023). *HuggingGPT: Solving AI Tasks with ChatGPT and
its Friends in Hugging Face.* arXiv:2303.17580v4. Preprint record.
- Claims: an LLM plans tasks, picks Hugging Face models from their descriptions, runs them and summarises; stronger
  controller LLMs plan and select better.
- Design: 130 requests evaluated by passing rate, rationality and success rate; 46 expert-annotated complex requests;
  human evaluation across controller LLMs.
- Limitation: no no-tool arm; the outcome is request resolution, not output quality.
- Relevance: background for the "LLM as tool controller" pattern behind MusicAgent and Loop Copilot.
- Novelty: **N.**

### C. MCP evaluation

**10. Help or Hurdle? (MCPGauge).** Song, W., Zhong, H., Ding, Z., Xue, J., et al. (2025). *Help or Hurdle?
Rethinking Model Context Protocol-Augmented Large Language Models.* arXiv:2508.12566v1. Preprint.
- Claims: MCP access does not reliably help. Proactive tool use is low in one turn and rises in a second turn;
  explicit tool instructions are often ignored in one turn; with MCP, accuracy fell 9.5% on average across six
  commercial LLMs (knowledge -1.4%, reasoning -10.2%, code pass@k -17.0%); input tokens rose sharply.
- Design: 160-prompt suite (proactivity, compliance) and 25 datasets (HellaSwag, AGI-Eval, HumanEval, MBPP); six LLMs
  (GPT-4, Claude-4, DeepSeek-V3, Llama-4, Qwen-2.5, Mistral-3); 30 MCP tool suites (web search, Wikipedia,
  Wolfram, Stack Overflow); one- and two-turn settings; about 20,000 calls, over USD 6,000.
- Limitation: the effectiveness comparison keeps **only cases where the model made an MCP call** (stated in the
  method), a selection that can bias the with-MCP arm; the tools are retrieval tools mostly irrelevant to closed-book
  benchmarks; no intervals reported in the text read.
- Relevance: the most direct general evidence that adding MCP can lower end-task quality and raise cost. The two-turn
  "warm-up" matches Protocol O's tool-turn question.
- Novelty: **S.** "Do MCP tools help?" is open, so a careful music test is a real contribution.

**11. OSWorld-MCP.** Jia, H., Liao, J., Zhang, X., Xu, H., et al. (2025). *OSWorld-MCP: Benchmarking MCP Tool
Invocation In Computer-Use Agents.* arXiv:2510.24563v2. Preprint.
- Claims: adding 158 validated MCP tools to computer-use agents generally raises task success and lowers steps
  (o3 8.3% to 20.4% at 15 steps; Claude 4 Sonnet 40.1% to 43.3% at 50 steps, abstract); the highest tool invocation
  rate is only 36.3%; invocation rate correlates with accuracy.
- Design: 361 tasks across 7 applications, split by human reviewers into tool-beneficial and non-tool-beneficial
  tasks; 25 distractor tools; GUI-only vs GUI+MCP arms per model at 15 and 50 steps.
- Limitation: one benchmark built by the authors; tools generated partly by an LLM pipeline; outcome is task
  success, not quality.
- Relevance: a clean within-model tools-on/off design, with the useful split "tool-beneficial vs not". Gains were
  large on tool-beneficial tasks and small elsewhere. Qwen2.5-VL gained little and took more steps.
- Novelty: **N.** Shows tools can help when tasks are tool-shaped; music songs are not obviously tool-shaped.

**12. MCP-Universe.** Luo, Z., Shen, Z., Yang, W., Zhao, Z., et al. (2025). *MCP-Universe: Benchmarking Large
Language Models with Real-World Model Context Protocol Servers.* arXiv:2508.14704v1. Preprint.
- Claims: 231 tasks over 11 real MCP servers in 6 domains (including 3D design) are hard: GPT-5 43.72%, Grok-4 33.33%,
  Claude-4.0-Sonnet 29.44% (abstract). An exploration phase helps with unknown tools. Cursor Agent (26.41%) did not
  beat plain ReAct (29.44%) on the same Claude model.
- Design: execution-based format, static and dynamic evaluators; agent-framework comparison.
- Limitation: no tools-off arm; framework comparison on one benchmark.
- Relevance: framework choice moves results by several points; long contexts grow with steps; unfamiliar tools hurt.
- Novelty: **N.**

**13. MCP-Bench.** Wang, Z., Chang, Q., Patel, H., Biju, S., et al. (2025). *MCP-Bench: Benchmarking Tool-Using LLM
Agents with Complex Real-World Tasks via MCP Servers.* arXiv:2508.20453v1. Preprint.
- Claims: 28 live MCP servers, 250 tools; fuzzy task instructions without tool names; 20 LLMs show persistent
  failures in planning and grounding.
- Design: LLM-synthesised tasks; rule-based execution checks plus LLM-as-judge rubrics (o4-mini by default, with a
  three-judge variant, prompt shuffling and score averaging).
- Limitation: synthetic tasks; quality partly judged by LLMs.
- Relevance: an example of LLM-judge mitigation (shuffling, averaging, multiple judges) and of "fuzzy instructions"
  that do not name tools, similar to a song brief.
- Novelty: **N.**

**14. MCPMark (abstract only).** Wu, Z., Liu, X., Zhang, X., Chen, L., et al. (2025). *MCPMark: A Benchmark for
Stress-Testing Realistic and Comprehensive MCP Use.* arXiv:2509.24002v1. Preprint.
- Claims (abstract): 127 expert-and-agent-created tasks with programmatic verification and CRUD operations; best model
  52.56% pass@1 and 33.86% pass^4; 16.2 turns and 17.4 tool calls per task on average.
- Limitation: abstract only; no tools-off arm.
- Relevance: pass^k (all k repeats succeed) is a useful repeatability measure for nondeterministic tool runs.
- Novelty: **N.**

**15. LiveMCPBench (abstract only).** Mo, G., Zhong, W., Chen, J., Yuan, Q., et al. (2025). *LiveMCPBench: Can Agents
Navigate an Ocean of MCP Tools?* arXiv:2508.01780v2. Preprint.
- Claims (abstract): 95 tasks, 70 servers, 527 tools; LLM-as-judge; Claude-Sonnet-4 78.95% success, most models
  30-50%; tool retrieval errors cause nearly half of failures.
- Limitation: abstract only; LLM judge.
- Relevance: large tool sets shift failures to tool selection; supports a small curated set.
- Novelty: **N.**

### D. Tools versus no tools, tool overuse and scaffolding

**16. ToolQA.** Zhuang, Y., Yu, Y., Wang, K., Sun, H., et al. (2023). *ToolQA: A Dataset for LLM Question Answering
with External Tools.* arXiv:2306.13304v1. Preprint record.
- Claims: questions built to need external data separate internal knowledge from tool use. ChatGPT and CoT score very
  low; tool-augmented agents do better (best 43.15% easy, 8.2% hard).
- Design: 13 tools over 8 domains; easy and hard questions; arms ChatGPT, CoT, Chameleon, ReAct (two models);
  exact-match success.
- Limitation: tasks are built so tools are necessary, so the tool gain is by construction; old models.
- Relevance: the design lesson is that a tools-on/off contrast is only informative if the task does or does not
  need the tool by design; for songs, which parts need tools must be stated in advance.
- Novelty: **N.**

**17. SMART.** Qian, C., Acikgoz, E. C., Wang, H., Chen, X., et al. (2025). *SMART: Self-Aware Agent for Tool Overuse
Mitigation.* arXiv:2502.11435v2; ACL 2025 Findings (arXiv comment). Read: abstract plus a skim of the body.
- Claims (abstract): agents overuse tools on steps solvable from parametric knowledge; a trained agent cut tool use by
  24% and raised performance by over 37%.
- Limitation: trained models; own dataset; skimmed only.
- Relevance: more tool calls are not better; tool-call count is a process measure, not a quality proxy.
- Novelty: **N.**

**18. The Tool-Overuse Illusion.** Zeng, Y., You, S., Liu, Y., Du, Q., et al. (2026). *The Tool-Overuse Illusion: Why
Does LLM Prefer External Tools over Internal Knowledge?* arXiv:2604.19749v1. Preprint. Read: abstract plus a skim.
- Claims: tool overuse is pervasive, also in frontier models; RLVR-trained models overuse more; outcome-only rewards
  encourage it; alignment cut tool use (82.8%) without loss of accuracy (abstract).
- Limitation: training interventions, not deployment comparisons; skimmed only.
- Relevance: same lesson as SMART; also a warning that models tuned for tool use (as current Claude models are) may
  call tools whether or not they help.
- Novelty: **N.**

**19. More Is Not Always Better (cross-component interference).** Liu, M. (2026). *More Is Not Always Better:
Cross-Component Interference in LLM Agent Scaffolding.* arXiv:2605.05716v1. Preprint, under review (comment).
- Claims: in a full factorial of five components (planning, tools, memory, self-reflection, retrieval), the
  all-components agent is always below the best subset. HotpotQA: a single-tool agent beat the full agent by 32%
  (F1 0.233 vs 0.177, p=0.023); GSM8K: a 3-component subset beat it by 79%. Best subsets depend on task and scale.
- Design: 32 subsets x tasks x Llama-3.1 8B/70B (96 conditions, up to 10 seeds); main-effects regression, Shapley
  values; replication on Qwen2.5 and prompt paraphrases.
- Limitation: single author, preprint, small open models, two QA/maths tasks; one three-way interaction reported as
  exploratory.
- Relevance: strong design input. Adding tools on top of plan, critique and repair can lower quality. A tools arm
  should change one factor with the rest held fixed, and the result can depend on model size (Claude vs local Qwen).
- Novelty: **S.** Supports treating "tools help songs" as an open question that needs its own test.

**20. Beyond the Model: harness effects.** Hu, H., Zhang, Q., Yu, S., Chen, Z., et al. (2026). *Beyond the Model:
Demystifying Harness Effects in Software Engineering Agents.* arXiv:2609.32459v1. Preprint.
- Claims: harness value depends on model and task; structured tool use (a tool registry) and task-specific subagents
  give the most stable gains; explicit planning gives small, model-dependent gains and is "insufficient" alone;
  context compression and general subagents can hurt.
- Design: two harnesses, ten Qwen and DeepSeek models, three benchmarks; incremental component ablation in
  NanoHarness on ProgramBench.
- Limitation: software engineering only; component order fixed in the incremental ablation.
- Relevance: in a generation task (repository generation), a typed tool registry helped more than a plan. That is a
  counterweight to any "plan-only is enough" reading in MidiGenesis.
- Novelty: **N** (a point for tools in another generation domain; not music).

## Synthesis

Evidence on "do tools help?" is mixed and domain-shaped:
- Help: when the task needs facts or operations the model cannot do internally (ToolQA by construction; OSWorld-MCP on
  tool-beneficial tasks; CSyMR on analysis-heavy music questions, +5-7 points; TalkPlay on retrieval; harness study
  on repository generation).
- No help or harm: closed-book tasks with irrelevant retrieval tools (MCPGauge, -9.5% on average), full scaffolds
  versus the best subset (CCI), weaker or smaller models (Qwen2.5-VL in OSWorld-MCP; 8B in CCI), style or genre
  questions (CSyMR).
- Costs rise with tools in every study that reports them (MCPGauge tokens; MCP-Universe context growth; MCPMark 17.4
  calls per task).
- In music, tool-using systems are evaluated by usability (Loop Copilot, N=8), by request resolution (MusicAgent,
  HuggingGPT pattern) or by QA accuracy (CSyMR). No work read here measures the **quality of generated songs** with
  and without tools. The one creative-domain MCP contrast (LL3M vs BlenderMCP) is qualitative and confounded.

## The gap MidiGenesis can claim (cautious wording)

"Among the works we read, we found no study that gives the same general-purpose LLM a typed musical tool set (MCP or
function calls) and compares full multi-track MIDI songs made with and without those tools at a matched budget, with
measures the model cannot see. Tool-using music systems report usability, request resolution or analysis accuracy;
general MCP studies show tools can help (computer use), hurt (closed-book reasoning) or depend on the model."

Limits on that sentence: it holds for this scan and the existing register only; Semantic Scholar was not searched;
two MCP benchmarks were read from the abstract; ScoreSpeak (80+ MusicXML tools, results not in its abstract) could
close part of the gap and was not read in full. MidiGenesis may claim the gap only; it may not claim a tool benefit
until its own comparison is run. C05's "no study measures musical-tool diagnoses" should be narrowed in light of
CSyMR (item 3).

## Design lessons for the 400 USD study

1. **Analyse every brief, not only tool-using runs.** MCPGauge kept only runs where the model called a tool. Use
   intention-to-treat by arm (tools offered vs not offered) and report the tool-call rate per arm and model as a
   process measure. Pre-specify how a "tools offered, none called" run counts (P1a: Qwen made 0 calls).
2. **Change one factor.** CCI and the harness study show component effects interact. The tools arm should differ
   from its control only in tool access (same plan, critique, repair, turn cap and token cap). Keep the curated set
   at or under its present size and fixed for the whole study; large tool sets move failures to tool selection
   (LiveMCPBench).
3. **Match spend and turns, and report cost.** Tools add tokens and turns (MCPGauge, MCPMark). Compare at the same
   USD cap per brief or report quality per dollar; best-of-N resampling at the same spend is the baseline a tools arm
   must beat (also C06's resampling point). Tool proactivity rose on a second turn in MCPGauge, so the turn budget is
   part of the treatment and must be fixed in the protocol (cf. Protocol O's 2-turn rule).
4. **Split outcomes by what tools can reach.** CSyMR and OSWorld-MCP gained on tool-shaped items and not elsewhere.
   Pre-register separate outcomes for rule-checkable attributes (key, form, locks, ranges) and for holistic quality,
   and expect gains, if any, on the first group. Use independent checks the model cannot call; if an LLM judge is
   used, follow MCP-Bench's mitigations (shuffled order, several judges, averaged scores) and do not use the same
   model family as the generator.
5. **Expect model-by-tools interaction.** Gains differed by model in every MCP study read (GPT-4 gained, five models
   lost in MCPGauge; Qwen2.5-VL gained little in OSWorld-MCP). Report the contrast per model (Claude, local Qwen)
   and do not pool them into one effect.

## Candidate rows for SOURCES.md (proposal only)

SOURCES.md is generated by `tools/build_sources.py` from `evidence/literature/C??.json`; it must not be edited by hand.
The rows below show what would appear after the research lead adds links to the claim JSON. Licence and cache are not
checked (no PDFs were downloaded). Reason ids are suggestions; directness in brackets.

| Work | Identifiers | OA PDF | Licence | Cache | Reasons (proposed) |
|---|---|---|---|---|---|
| Wang et al. (2025) *CSyMR: Benchmarking Compositional Music Information Retrieval in Symbolic Music Reasoning* | arXiv:2601.11556 | [arxiv](https://arxiv.org/pdf/2601.11556v2) |  | not-cached | C05-R1 counted candidate (direct), C05 contrary to "no musical-tool study" wording (direct) |
| Song et al. (2025) *Help or Hurdle? Rethinking Model Context Protocol-Augmented Large Language Models* | arXiv:2508.12566 | [arxiv](https://arxiv.org/pdf/2508.12566v1) |  | not-cached | C05-R1 contrary (indirect) |
| Liu (2026) *More Is Not Always Better: Cross-Component Interference in LLM Agent Scaffolding* | arXiv:2605.05716 | [arxiv](https://arxiv.org/pdf/2605.05716v1) |  | not-cached | C04 contrary (indirect), C05-R1 contrary (indirect) |
| Jia et al. (2025) *OSWorld-MCP: Benchmarking MCP Tool Invocation In Computer-Use Agents* | arXiv:2510.24563 | [arxiv](https://arxiv.org/pdf/2510.24563v2) |  | not-cached | C05-R1 partial (indirect) |
| Hu et al. (2026) *Beyond the Model: Demystifying Harness Effects in Software Engineering Agents* | arXiv:2609.32459 | [arxiv](https://arxiv.org/pdf/2609.32459v1) |  | not-cached | C04-R2 contrary (indirect; planning alone small), C05-R1 partial (indirect) |
| Zhang et al. (2023) *Loop Copilot: Conducting AI Ensembles for Music Generation and Iterative Editing* | arXiv:2310.12404 | [arxiv](https://arxiv.org/pdf/2310.12404v2) |  | not-cached | novelty-matrix candidate row (LLM controller over music models; usability only) |
| Lu et al. (2025) *LL3M: Large Language 3D Modelers* | arXiv:2508.08228 | [arxiv](https://arxiv.org/pdf/2508.08228v1) |  | not-cached | C04 partial (indirect; qualitative vs BlenderMCP) |
| Ding et al. (2024) *SongComposer: A Large Language Model for Lyric and Melody Generation in Song Composition* | arXiv:2402.17645 | [arxiv](https://arxiv.org/pdf/2402.17645v2) |  | not-cached | C01-R1 contrary (direct; trained model beats few-shot GPT-4) |
| Dai et al. (2025) *Musical Score Understanding Benchmark: Evaluating Large Language Models' Comprehension of Complete Musical Scores* | arXiv:2511.20697 | [arxiv](https://arxiv.org/pdf/2511.20697v4) |  | not-cached | C01-R1 partial (indirect), C13 background |
| Zhuang et al. (2023) *ToolQA: A Dataset for LLM Question Answering with External Tools* | arXiv:2306.13304 | [arxiv](https://arxiv.org/pdf/2306.13304v1) |  | not-cached | C05-R1 partial (indirect) |
| Hu et al. (2024) *SceneCraft: An LLM Agent for Synthesizing 3D Scene as Blender Code* | arXiv:2403.01248 | [arxiv](https://arxiv.org/pdf/2403.01248v1) |  | not-cached | C06-R1 partial (indirect; checked revision in a creative domain) |
| Liu et al. (2023) *WavJourney: Compositional Audio Creation with Large Language Models* | arXiv:2307.14335 | [arxiv](https://arxiv.org/pdf/2307.14335v2) |  | not-cached | C01 background (structured script compiled to tool calls) |

Not proposed for the register (background only): TalkPlay-Tools, HuggingGPT, MCP-Universe, MCP-Bench, MCPMark,
LiveMCPBench, SMART, The Tool-Overuse Illusion. MCPMark and LiveMCPBench would need a full-text read first.

Follow-ups for the research lead: (1) decide whether C05's counterargument wording changes for CSyMR; (2) read
ScoreSpeak in full (lit-sweep row) since it may be the closest music-tool-use system; (3) carry lessons 1-5 into the
study's P06 protocol text if accepted.
