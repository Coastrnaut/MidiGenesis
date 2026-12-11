# Literature currency sweep, 2025-10 to 2026-12

Date: 2026-12-09. Scope: primary works dated 2025-10-01 to 2026-12-09 that `docs/lab/paper/sources.csv` does not yet
cite, on five areas: (a) LLM symbolic-music generation with plans or intermediate representations; (b) LLM tool use
or agents for music; (c) scoped or partial regeneration and locked-region editing; (d) evaluation of symbolic music
(metric validity, attribute adherence, LLM judges); (e) reproducibility of LLM experiments.

Status: proposal list for the research lead. No claim JSON or manuscript text was changed. Additions go through the
research lead.

## Method

- OpenAlex `/works` search with `from_publication_date:2025-10-01` (27 queries, 25 results each), arXiv API search
  sorted by submission date (16 queries), then single-record retrieval (OpenAlex record or arXiv abstract) for every
  work listed below. No key, no personal data, no PDF downloads.
- Each candidate was checked against `sources.csv` by DOI, arXiv id and distinctive title words. Works already there
  were dropped (list at the end).
- Every row below rests on a retrieved record (title, authors, venue, abstract). Findings are taken from the
  abstract only. Nothing was read in full text. Numbers are the authors' own and are unchecked.
- "Preprint" means no peer-reviewed venue in the retrieved record. A venue named only in an arXiv comment
  ("accepted at ...") is given as stated there.
- Claim ids follow `docs/lab/paper/argument-nodes/`. That folder also has C20 (pinned artifacts and recorded
  trails), which the reproducibility works map to best, so C20 is used below. CS ids follow
  `rev14-candidate-studies.md`.
- Relation: S = supports, Q = qualifies, X = contradicts (in part). Directness: D = direct, A = analogous,
  B = background.

## Table (sorted by claim)

| Claim / CS | Area | Work (authors, title, venue, year, id) | Finding (one sentence) | Rel. | Dir. |
|---|---|---|---|---|---|
| C01; CS-3 | a | Hu, Liu, Zhang, Fontaine, Chen. Music Atelier: Exploring the Knowing-Doing Gap in LLM Creativity via Symbolic Music Composition. IJCAI 2026, pp. 5513-5521. DOI 10.24963/ijcai.2026/614 | An LLM-as-judge framework shows ideas that LLMs state during reasoning often do not appear in the symbolic music they finally write. | S (motivation: realisation is where intent is lost) | D |
| C01 | a | Shin, Kaneko. Large Language Models' Internal Perception of Symbolic Music. LREC 2026, pp. 9339-9348. DOI 10.63317/495qbkvs5cdk (preprint arXiv 2507.12808, July 2025, before the window) | MIDI written by untrained LLMs from genre and style prompts carries only rudimentary structure, limited by missing musical context. | S | D |
| C01; CS-3 | a | Wu (Kang). Personalized Music Composition with Large Language Models: A Pilot Study of Profile-Conditioned Generation and Rule-Based Quality Evaluation. Int. Conf. on AI, Digital Media and Education 2026, pp. 741-747. DOI 10.1145/3839592.3839710 | In a 20-pair pilot with DeepSeek-V3, music21 rule checks plus a bounded refine loop raised acceptance from 45% to 85%, with no plan layer. | Q (checking raises adherence without a plan; C01 already concedes this) | D |
| C01; CS-3 | a | Chen, Chen, Mao, et al. (15 authors). Agogic: Performance-Timed Music Tokens for LLM-Native Text-to-Symbolic-Music Generation. Preprint, arXiv 2608.03999, 2026 | With a fine-tuned Qwen backbone fixed, the music representation moved Frechet Music Distance far more than a 34x model-size change, and a decode-time constraint doubled instrument F1. | Q (representation and decoding constraints confound plan-vs-notes comparisons) | A |
| C01; C02 | a | Wu, Carlton, Miyakawa, Kim, Donahue, Huang. MIDI-LLM: Improving Text-to-MIDI Music Generation via Adapting Large Language Models. arXiv 2511.03942, 2025 (comment: accepted ISMIR 2026) | A Llama 3.2 1B model with MIDI tokens added and two-stage training beat Text2midi on text control and had the highest acceptance in a 58-user study. | Q (trained direct-note models can work; outside C01's untrained scope) | B |
| C01 | a | Wei, Chu, Chen, Lu, Hsu, Lin. Toward Fair Comparison of Symbolic Music Generators: A Unified YNote Protocol for Jiangnan-Style Music with GNNs and LLMs. MLMI 2026, pp. 124-130. DOI 10.1145/3841358.3841375 | On a bar-filling task with exact duration constraints, a fine-tuned LLM had higher bigram coverage but more variability than a GNN. | B | B |
| C02 | a | Li, Zhang, Lei, Ji, Wang, Yu, Wu, Wang. MusicLayout: Explicit Structural Planning for Controllable Text-to-Music Generation. Preprint, arXiv 2608.09035, 2026 | A model that first writes an editable section-and-texture layout, then audio tokens, improved long-range structure and allowed layout-level control. | S | A |
| C02; C03 | a | Zang, Yu, Yu. Structure-Aware Piano Accompaniment via Style Planning and Dataset-Aligned Pattern Retrieval. Preprint, arXiv 2602.15074, 2026 | A per-measure style plan followed by constrained pattern retrieval gave diverse long-form accompaniments with strong style realisation. | S | A |
| C02; C15 | a | Yao, Huang, Chen, Berg-Kirkpatrick, Dubnov. TASTE: Taxonomy-Aware Symbolic Piano Generation from Textual Description. Preprint, arXiv 2610.15960, 2026 | Text decomposed into metadata tags (including a section plan) plus free description improved element control and text alignment in trained piano generators. | S | A |
| C04 | c | Tarshish, Selouk, Hodisan, Gafniel, Elovici, Shabtai, Nachmani. SAFEdit: Does Multi-Agent Decomposition Resolve the Reliability Challenges of Instructed Code Editing? arXiv 2604.25737, 2026 (comment: EQUISA workshop at EASE 2026) | A planner, editor and test-running verifier beat a ReAct single agent by 8.6 points on 445 EditBench tasks; the refine loop gave 17.4 points. | Q (multi-agent gain, budget not matched; loop carries most of it) | A |
| C04; CS-7 | b | Kaushik. CHORUS: A Multi Agent Framework for Coordinated Symbolic Music Generation. Preprint, Zenodo, 2026. DOI 10.5281/zenodo.20617114 | Proposes per-instrument agents with targeted single-track regeneration and a "Constrained Regeneration Fidelity" metric; empirical validation is left to future work. | B (design only) | D |
| C04; C07 | b | Dadman. Beyond Autonomous Creation in AI Music Generation: Multi-Agent Perception-Policy Separation with Process-Oriented Evaluation. PhD thesis, 2026 (NVA, hdl 11250/5516303; OpenAlex W7236903906) | A review of 73 deep music generators found about 85% offer only pre-generation control and under 15% allow intervention during generation. | B | B |
| C05; CS-6 | b | Rajesh, T, Khosla, Sunkara, Shanmugham, Maheshwari, Hoiem. Derivation Depth Exposes Reasoning Failures in Tool-Augmented Music Analysis. Preprint, arXiv 2610.29060, 2026 | Models score near 100% when a music-analysis tool states the answer, follow it even when wrong, and drop sharply (open models to 0%) as reasoning steps from tool output increase. | Q (tools help only as far as their output needs no derivation; wrong tool output propagates) | D |
| C05; C07; CS-1 | c | Laban, Schnabel, Neville. LLMs Corrupt Your Documents When You Delegate. Preprint, arXiv 2604.15597, 2026 | Across 52 domains including music notation, 19 LLMs corrupted documents in long delegated edits (frontier models about 25% of content), and agentic tool use did not improve this. | S for C07 (unenforced edits damage untouched content); X in part for C05 (tools did not reduce damage) | A |
| C05 | b | Karystinaios, Widmer. ScorePrompts: Natural-Language Exploration of Symbolic Music Scores through Analysis. arXiv 2609.13291, 2026 (comment: ISMIR 2026 late-breaking demo) | A schema-constrained LM describes outputs of specialist score analysers instead of inferring structure from raw MusicXML; a deterministic router picks measures. | S (design; no measured result) | D |
| C05; C08 | b | Lim. ScoreSpeak: An Agentic System for Natural Language Control of Musical Scores. Master's thesis, Cal Poly, 2026 (digitalcommons.calpoly.edu/theses/3338; OpenAlex W7165984335) | Builds an LLM agent with over 80 MusicXML editing tools and a benchmark of score edits with executable reference edits; the retrieved abstract does not state results. | B | D |
| C05 | b | Doh, Koo, Martinez-Ramirez, Choi, Liao, Wu, Nam, Mitsufuji. LLM2Fx-Tools: Tool Calling For Music Post-Production. arXiv 2512.01559, 2025 (comment: ICLR 2026) | An LLM with chain-of-thought plans and calls audio-effect tools to infer effect chains and parameters, judged by an LLM. | S | A |
| C05 | b | Schaffer, Singh. RIME: Enabling Large-Scale Agentic Music Post-Production. Preprint, arXiv 2607.19605, 2026 | 15,000 paired edit instructions with ground-truth audio show persistent limits of current multimodal LLM agents at targeted post-production edits. | B | A |
| C06; CS-5 | d | Yu, Guo. Auditable Constraint-First Reranking Converts Candidate Budget Into Targeted Text-to-MIDI Control. IEEE Access 14:176775-176789, 2026. DOI 10.1109/access.2026.3751322 | Constraint-first reranking of up to 16 text-to-MIDI candidates raised internal adherence by 0.047, but independent key agreement, CLaMP 3 and CLAP differences had intervals spanning zero. | Q (selection gains on internal checks not confirmed independently; best-of-N is the baseline CS-5 needs) | D |
| C07; CS-1 | c | Tan, Tan. ARRANGE: Agentic Skills for Layering Vocals. arXiv 2611.29283, 2026 (comment: HUMANE-LLM workshop, ACM IUI 2027) | On 16 revision requests x 3 draws x 5 LLMs, typed local edits applied by deterministic scripts reached exact-change correctness 0.83-0.98 versus 0.33-0.69 for whole-plan rewriting. | S (closest published analogue of CS-1's S vs W contrast) | D |
| C07; C01; CS-1 | c | Fernandes, Briot, Barbosa, Lopes. Toward Incremental Music Composition with a General-Purpose Instruction LLM: Persistent, Operation-Aware Editing of a Symbolic Score. Preprint, HAL hal-05883447v1, 2026-11 (OpenAlex W7240462663) | A new version of cited arXiv 2609.34994: LoRA-tuned Llama 3.1 8B edits ABC under explicit scope and preservation invariants; strict success rises from 5.73% to 85.57%. | S for C07 (explicit checks verify operations); Q for C01 (tuned direct-notation editing reaches high compliance) | D |
| C07; CS-1 | c | Fu, Kang, Zhou, Zhao. ECHO: Explainable Co-editing with Human-in-the-loop Operations for Presentation Refinement. ICMI 2026, pp. 99-107; arXiv 2606.09851 | A plan-confirm-execute loop for local slide edits raised target hit rates to 55-85% from 0% baselines, and undo kept files byte-identical (MD5). | S | A |
| C07; C03; CS-1 | c | Su, Liu, Wang, et al. (14 authors). PROTEAN: Beyond De Novo Generation - Can LLM Agents Perform Text-Guided Protein Structure Editing? Preprint, arXiv 2610.17765, 2026 | A benchmark where an LLM turns goals into constraints for a generator, scored separately on target attainment and off-target scope fidelity (design; results not in the retrieved abstract). | B (useful two-tier design for CS-1's P and target measures) | A |
| C07 | c | Qin, Tan, Wang, Liu, Wang. SpotEdit: Selective Region Editing in Diffusion Transformers. Preprint, arXiv 2512.22323, 2025 | Regenerating only modified image regions and reusing stable ones keeps unedited areas at high fidelity. | S | A |
| C07 | c | Yang, Weinberg. Music You Can Point At: Addressable Representations for Iterative Human-AI Music Co-Creation. ACM conference paper, 2026, pp. 1-5. DOI 10.1145/3806096.3844880 | Position paper arguing that music co-creation is blocked by missing addressable, editable units, not by generation quality. | S (position) | B |
| C07 | c | Villagran. CALMED - Contrastive Alignment of Language and (Symbolic) Music EDits: Text-Driven Symbolic Music Editing. Master's thesis, Tampere University, 2026 (trepo.tuni.fi/handle/10024/238785) | A text-conditioned MIDI pitch-shift editor preserved note count and rhythm but recovered the requested shift poorly. | B | D |
| C07 | c | Cheng, Yang, Cheung. ProCraft: Instruction-Driven Music Production from Free-Form Text. Preprint, arXiv 2611.07423, 2026 | A 0.5B codec LM edits 30 s audio from compound instructions while aligning representations to preserve content outside the edit. | B | A |
| C07 | c | Trinh, Nguyen, Jha. AURA: Unified Multimodal Framework for Conversational Music Editing. Preprint, arXiv 2609.14344, 2026 | Multi-turn audio music editing with a frozen MusicGen backbone improved edit correctness and content preservation over instruction-guided baselines. | B | A |
| C07 | c | Turland, Moliner, Valimaki. Music Inpainting With Similarity-Guided Latent Diffusion. arXiv 2611.11522, 2026 (comment: ISMIR 2026) | Similarity-guided diffusion replaces long audio segments more plausibly than RePaint and DPS. | B | B |
| C08; CS-3 | a | Poltronieri, Spanio, Chieppa, Serra, Rocamora. Does Notation Matter? MusicXML Tokenisation for Symbolic Music Generation and Understanding. Preprint, arXiv 2610.34247, 2026 | Across 26 trained models, MusicXML tokenisation beat MIDI and ABC on understanding and generation tasks. | B (format choice for a direct-notes arm) | B |
| C13; CS-8; CS-1 | d | Cervera, Paissan, Antunes, Ravanelli, Marxer, Subakan. SMEBENCH: Benchmarking Neural Music Editing with Synthetized MIDI Edits. Preprint, arXiv 2610.36715, 2026 | Paired source/target edits built from MIDI let preservation and target agreement be scored apart, and the metric chosen can change which editor ranks best. | S | A |
| C13; CS-1 | d | Vishe, Xue, Jiang, Novack, Wu, McAuley, Xu. Evaluating Music Context Preservation: A Multi-facet Framework for Music Editing Systems. arXiv 2512.14629, 2025 (comment: ISMIR 2026) | Proposes facet-level metrics for what an edit should leave unchanged, checked by objective validation and a human study. | S | A |
| C13; CS-8 | d | Bai, Wang, Xiao, et al. (11 authors). Beyond File-Level Splits: Rethinking Symbolic Music Evaluation via Multi-View Alignment. Preprint, arXiv 2611.28765, 2026 | Other versions of a test work in training cut held-out NLL by up to 30%, so file-level splits overstate generalisation. | S (metrics depend on the reference set) | D |
| C13; CS-8 | d | Ayyagari. Pinned and Still Unstable: Within-Judge Verdict Variance and the Noise Floor of LLM-as-Judge Leaderboards. Preprint, arXiv 2609.33044, 2026 | Temperature-0 judges at a fixed reported version flipped about 5% of verdicts on re-runs and about 40% on close-call items. | S (LLM judges are not stable oracles) | A |
| C13; CS-8 | d | Dev, Sloan, Kavner, Kong, Sandler. Judge Reliability Harness: Stress Testing the Reliability of LLM Judges. arXiv 2603.05399, 2026 (comment: ICLR 2026 workshop) | No tested judge was reliable across four benchmarks; formatting, paraphrase and verbosity changes moved verdicts. | S | A |
| C13; CS-8 | d | Feng, Shen, Balashankar, Gerner-Beuerle, Rodrigues. Noisy but Valid: Robust Statistical Evaluation of LLMs with Imperfect Judges. arXiv 2601.20913, 2026 (comment: ICLR 2026) | A small human-labelled calibration set for judge TPR/FPR gives tests with finite-sample Type-I error control. | B (method if a judge is ever used in CS-8) | B |
| C13 | d | Doh, Sguerra, Oramas, Epure, Nam. LLM-as-a-Judge for Evaluating System Responses in Conversational Music Recommendation. RecSys 2026. DOI 10.1145/3773078.3831800; arXiv 2607.25640 | Against 400 expert ratings, LLM judges showed moderate positive agreement and beat reference-based metrics. | Q (moderate, not individual-piece, agreement) | A |
| C13 | d | Ma, Xia, Gao, et al. (12 authors). CMI-RewardBench: Evaluating Music Reward Models with Compositional Multimodal Instruction. arXiv 2603.00610, 2026 (comment: ICML 2026) | Learned music reward models correlated strongly with human musicality and alignment scores and supported top-k filtering. | Q (learned audio judges can track human scores at scale) | B |
| C13 | d | Wu, Wang, Teng, et al. (13 authors). MusicJudge: A Benchmark for Music Aesthetic Evaluation of Human-Created and AI-Generated Vocal and Instrumental Music. Preprint, arXiv 2612.11348, 2026 | A 10,532-track audio benchmark with a three-stage annotation protocol that correlates highly with expert ratings. | B | B |
| C19 | other | Kim, Kim, Jung, et al. (13 authors). Tracing Inputs, Verifying Outputs: Validating Attribution in Music Generation. Preprint, arXiv 2610.09637, 2026 | Input-based attribution plus a version-identification memorisation audit gave complementary evidence of what shaped generated audio. | Q (training-data import can be partly audited in audio generators) | A |
| C20 | e | Dong, Locatelli, Almeida, Cha. Critical Model Lifecycle Dependency for Scientific Progress. arXiv 2611.37612, 2026 (comment: EACL 2027) | Of 74,029 ACL papers, 71.6% of closed-model papers used a since-deprecated version, a third one already shut down, and only 14% named an exact snapshot. | S | D |
| C20 | e | Rover, Siqueira, Azevedo, Bacalhau, Tadano. Same Prompt, Different Answer: Exposing the Reproducibility Illusion in Large Language Model APIs. Preprint, Research Square, 2026. DOI 10.21203/rs.3.rs-9096283/v1 | In 4,104 runs at temperature 0 with fixed seeds, API models reproduced their own outputs 22.1% of the time versus 95.6% for local models. | S (API path); Q (local path is far more repeatable) | D |
| C20 | e | Coqueret, Llull, Oswald, Perignon, Scheuch, Vilhuber. Randomness in large language models: What researchers need to know (and report). Preprint, arXiv 2607.24372, 2026 (also SSRN 10.2139/ssrn.7189878) | Temperature 0 does not remove silent updates, rounding or routing effects, so LLM outputs should be reported as draws from a distribution. | S | D |
| C20 | e | Dunn, Schultz, Musser. Designing reproducible large-language-model-assisted scientific analyses. Patterns 7(9):101644, 2026. DOI 10.1016/j.patter.2026.101644 | Recommends keeping the LLM off the data path, preserving its artifacts, recording versions and assessing determinism. | S (matches recording plans and replaying them offline) | B |
| C20 | e | Gupta. Position: ICML Should Treat Hosted LLM APIs as Versioned Dependencies and Require Drift-Audit Artifacts. ICML 2026, PMLR v306 (proceedings.mlr.press/v306/gupta26f.html) | Proposes a small drift-audit artifact: invariant probes, machine-readable provenance and a bounded-cost rerun script. | S | B |
| C20 | e | Chong, Hou, Liu, Yao. Measuring Reproducibility in LLM Research: A Rubric and Cross-Topic Corpus Study. ACM REP 2026, pp. 73-86. DOI 10.1145/3820002.3828584 | Papers that pair LLM outputs with executable checks were the most rerunnable, and artifacts outlived model access. | S | B |
| C20 | e | Wolfrath, Conroy, Kosten, et al. (10 authors). Model Retirement Creates Reproducibility Risk in Biomedical AI Publications. Preprint, arXiv 2609.04699, 2026 | 42% of 8,931 paper-model mentions involved a model retired by publication or within two years (median 538 days). | S | A |
| C20 | e | Trisovic. The Shrinking Lifespan of LLMs in Science. arXiv 2604.07530, 2026 (journal ref: COLM 2026) | Each later release year goes with a 23% shorter adoption lifespan of an LLM in science. | S | B |
| C20 | e | Messina, Scotta. Introducing Background Temperature to Characterise Hidden Randomness in Large Language Models. TMLR, 2026; arXiv 2604.22411 | Defines an effective "background temperature" at nominal T = 0 and pilots its estimation on major providers. | S | B |
| C20 | e | Nicholson. Quantifying non deterministic drift in large language models. Preprint, arXiv 2601.19934, 2026 | Repeated runs of gpt-4o-mini and llama3.1-8b varied even at temperature 0. | S | B |
| C20 | e | Tamba. Non-determinism in LLM-as-Judge Graders: An Empirical Reproducibility Note. Report, Zenodo, 2026. DOI 10.5281/zenodo.20581781 | Graders flipped borderline verdicts even at temperature 0, and the note reports that a newer Claude model no longer accepts a temperature parameter. | S (single-author, unreviewed) | A |
| C20 | e | Sarkar. How Reproducible Are Evaluation Conclusions? A Self-Audit of LLM-Inferred Prompt Structure. Preprint, arXiv 2609.30074, 2026 | Repeated identical calls gave unstable results, only the bottom of an 8-model ranking was firm, and 4 of 8 endpoints were withdrawn within ten weeks. | S | A |
| C20; CS-1 | e | Zhou, Choi, Wen, Ye, Yao. How Much Can Repeated Running Buy? A Measured Variance Ceiling for LLM Code Evaluation. arXiv 2606.00920, 2026 (comment: NeurIPS 2026 workshop) | Repeating runs narrowed intervals by at most 23% (median 14%); two to three runs suffice to estimate the variance components. | S ("repetition is not replication"); informs CS-1 replicate slots | A |
| C20; CS-4 | e | Haase, Gonnermann-Muller, Hanel, Leins, Kosch, Mendling, Pokutta. It's Not Just the Prompt: Model Choice Dominates LLM Creative Output. CHI EA 2026, pp. 1-5. DOI 10.1145/3772363.3799284 | Across 12 LLMs, model choice explained 41% of originality variance, prompt 36% and within-model sampling 11%. | Q (model identity is a large variance source; supports CS-4-style decomposition) | A |
| C20 | e | Khatchadourian, Franco. LLM Output Drift: Cross-Provider Validation & Mitigation for Financial Workflows. arXiv 2511.07585, 2025 (comment: AI4F at ICAIF 2025) | At T = 0, two 7-8B models gave 100% identical outputs, while a 120B model gave 12.5%. | Q (some local models are exactly repeatable) | A |
| C20 | e | Gond, Kamath, Ramjee, Panwar. LLM-42: Enabling Determinism in LLM Inference with Verified Speculation. SOSP 2026, pp. 916-931. DOI 10.1145/3830418.3843901 | A verify-and-rollback scheduler makes batched self-hosted inference deterministic at low overhead. | Q (determinism is attainable on a self-hosted local path) | B |

Also seen, background only, not tabled: CoRun (arXiv 2608.14376), HEAL (arXiv 2606.21023) and DiFR
(arXiv 2511.20621) on deterministic or verifiable inference; MIDI-REPA (arXiv 2610.20967) and Music Circuit
(arXiv 2611.29475), audio generators. Their records were retrieved.

## Count per area

| Area | New works tabled |
|---|---|
| (a) plans / intermediate representations | 10 (Music Atelier, Shin-Kaneko, PerMuCo, Agogic, MIDI-LLM, YNote, MusicLayout, style-planning accompaniment, TASTE, MusicXML tokenisation) |
| (b) tools and agents | 7 (CHORUS, Dadman thesis, Derivation Depth, ScorePrompts, ScoreSpeak, LLM2Fx-Tools, RIME; SAFEdit is counted under c) |
| (c) scoped and locked-region editing | 12 (SAFEdit, DELEGATE-52, ARRANGE, Fernandes HAL version, ECHO, PROTEAN, SpotEdit, Music You Can Point At, CALMED, ProCraft, AURA, SimDPS) |
| (d) symbolic-music evaluation and judges | 10 (ACCR, SMEBench, MuseCPEval, same-work splits, Pinned and Still Unstable, Judge Reliability Harness, Noisy but Valid, RecSys judge study, CMI-RewardBench, MusicJudge) |
| (e) reproducibility of LLM experiments | 16 (lifecycle audit, Same Prompt, Randomness, Patterns guide, ICML position, ACM REP rubric, biomedical retirement, shrinking lifespan, background temperature, drift, grader note, self-audit, repeated running, model choice, financial drift, LLM-42) |
| other (C19) | 1 (attribution in music generation) |

Total: 56 distinct works, one per row. Peer-reviewed or venue-accepted (as stated in the record): 27.
Preprints, theses or reports: 29.

## What contradicts or presses a claim

1. **C05 (contradicts in part).** Laban, Schnabel and Neville (arXiv 2604.15597) found that agentic tool use did not
   reduce document corruption in long delegated edits, music notation included. C05's warrant says fact-returning
   tools go with fewer rule-breaking edits. This is an analogous preprint, not a music-tool test, but it should be
   named as a counterexample beside the Llama-3.1-8B result C05 already concedes.
2. **C05 (qualifies).** Rajesh et al. (arXiv 2610.29060): models follow a music-analysis tool's stated conclusion
   even when wrong, and fail once they must derive the answer from tool output. CS-6 should fix how much derivation
   each arm leaves to the model, and include wrong-fact cells.
3. **C04 (qualifies).** SAFEdit (arXiv 2604.25737) reports a multi-agent gain over a single ReAct agent, but without
   budget matching and with the refine loop carrying most of it. Consistent with C04's "conditional gain" wording.
4. **C01 and CS-3 (qualify).** PerMuCo (DOI 10.1145/3839592.3839710) and the Fernandes HAL version reach high
   constraint compliance by direct notation plus checks or fine-tuning, with no plan layer. C01 already concedes
   this. CS-3 must give the direct-notes arm the same check-and-repair allowance. Agogic (arXiv 2608.03999) adds that
   the note representation alone can outweigh model size, so CS-3's representation for the direct arm must be fixed
   in advance.
5. **C06 and C13 (qualify).** ACCR (DOI 10.1109/access.2026.3751322): internal adherence gains from candidate
   selection were not confirmed by independent measures. This supports C13 and CS-8's independent-oracle rule, and
   shows best-of-N selection is the baseline CS-5 must beat.
6. **C20 (qualifies).** Rover et al., Khatchadourian and Franco, and LLM-42 show local or self-hosted inference can be
   exactly or nearly repeatable. C20's "LLM results are recorded, not reproducible" holds for the API path; the local
   Qwen path may be repeatable under fixed hardware and software, which is untested here.

Nothing found contradicts C07 or CS-1. ARRANGE (arXiv 2611.29283) is the closest support: typed local edits beat
whole-plan rewriting on exact-change correctness. Its benchmark is small (16 requests) and on a workshop track.

## Already cited (excluded)

Found by the searches but already in `sources.csv`: arXiv 2609.23665, 2601.22764 (as acl:2026.nlp4musa-1.5),
2606.08722, 2607.11334, 2609.32788, 2605.13431, 2607.01849, 2609.34994, 2611.29225, 2606.22708, 2607.24873,
2608.30694, 2607.11124 / DOI 10.1145/3767308.3835589, 2609.05779, 2511.07268, 2601.06118 / DOI
10.1109/tc.2026.3732142, 2512.00651, 2512.03289, 2604.27296, 2609.38257, 2611.00685, 2612.00553, 2610.03589,
2509.23350 (ABC-Eval), DOI 10.1145/3769106, DOI 10.1145/3744916.3773207.

Excluded for date: Steer-by-prior Editing of Symbolic Music Loops (arXiv 2408.02434, 2024; 2026 proceedings
version DOI 10.1007/978-3-032-25305-7_29). EvoLiveDJ (DOI 10.1007/978-3-032-24350-8_12) was dropped because no
abstract was retrievable.
