# RP-179 referee report: LLM agents, planning, tool use, self-correction and multi-agent systems (field `agents`)

Simulated referee for the RP-179 peer-review panel; not a real review. Results refer to the pinned build f30c9b8d.

## Reviewer and venue lens

NeurIPS / ICLR / ACL area-chair-level reviewer on LLM agents, planning, tool use, self-correction, verifiers and multi-agent systems. The lens asks whether the agent-side claims survive the current literature on self-correction without external feedback, plan-then-execute and formal-executor designs, multi-agent gains at equal compute, verifier soundness, constrained decoding, provider and serving confounds, and budget controls.

## Claims covered

C01, C04, C05, C06, C11, C12 (assertionoutline.md, lit/CXX.json, redteam-register.md and counterarguments.md read for each; manuscript Abstract, Sec 1-3, 5.8-5.12, 6-9 and Appendix C read).

## Summary

The six claims are heavily narrowed literature arguments, and the manuscript itself declines to claim that plans beat notes, that roles or tools help, or that models differ. Most objections a reviewer in this field would raise (budget-matched multi-agent comparisons, self-correction without external feedback, tool overreliance, verifier false positives, serving-stack confounds) are already conceded. What remains: (1) C01 and the closest-work comparison ignore the general LLM-writes-formal-artefact, deterministic-executor pattern (PAL, Logic-LM, LLM-Modulo), which is the right novelty reference class and missing peer-reviewed support for C01-R3; (2) C01-R2 omits constrained decoding as a design alternative exactly where the local model fails acceptance; (3) C04-R1 keeps a role-partition benefit that matched-budget work contradicts, and ignores reviewer gatekeeping; (4) C06 treats 'deterministic' as 'sound' although the paper's own audit shows unsound deterministic checks; (5) C11 is untested design rationale and should leave the claim set, and the product does not pin a model snapshot that the provider offers; (6) C12's 'bounded by construction' holds for request counts and max_tokens, while the money and input bounds rest on an unvalidated character-based estimate. Several 2026 preprints strengthen existing concessions.

## Strengths

- Candid scoping: Sections 6, 8 and 9 refuse exactly the claims an agents reviewer would otherwise attack (plans versus direct notes, roles, tools, model comparison, quality).
- The multi-agent claim (C04) already reflects the budget-matched literature (Tran and Kiela; Kim et al.; CooperBench; AECP) and frames specialized agents as a hypothesis against a single agent following the same partition.
- Self-correction and verifier claims (C05, C06) distinguish external checks from LLM self-review and name resampling as the baseline, consistent with Huang et al., Stechly et al. and Kamoi et al.
- C12-R3's no-automatic-resend rule is argued from RPC and output-commit theory and checked against the shipped code paths, including the exceptions (rate-limit retries, key-file failover).
- X8 tests what a deterministic substrate does with real recorded model output without provider spending, and reports acceptance failures as intention-to-treat.

## Major objections

### agents-01 (C01; framing; prior status: new)

The architecture C01 argues for (an LLM writes a typed formal artefact, a deterministic symbolic executor realises it, executor diagnostics go back for repair) is an established pattern in LLM reasoning and agents work: PAL (program plus interpreter, ICML 2023), Logic-LM (formalisation plus solver plus solver-error self-refinement, Findings of EMNLP 2023) and the LLM-Modulo position (ICML 2024). Neither C01's evidence, Section 2, Appendix D nor the novelty matrix cites this line; the closest-work comparison is restricted to music systems, so the 'narrow remaining difference' in Contribution 4 is judged against too narrow a reference class. The same line supplies peer-reviewed support the claim lacks: Logic-LM measures C01-R3's premise (the prose-to-formal translation is the bottleneck: GPT-4 executable formulations 79.9% on FOLIO and 32.6% on AR-LSAT against near 100% on synthetic text) and shows that repairing against the executor raises executability while accuracy stagnates, which is X8's 'compile ok is not realised' in another domain.

- Basis: doi:10.48550/arxiv.2211.10435, doi:10.48550/arxiv.2305.12295, doi:10.48550/arxiv.2402.01817
- Prior answer: none: grep of lit/C01.json, manuscript.md, novelty-matrix.md and adversarial-review.md finds no PAL, Logic-LM or LLM-Modulo; LLM+P and LLM-Modulo appear only in lit/C02.json (planning validators) and lit/redteam-C04.json
- Proposed answer: **narrow**. Section 2 / Appendix D: 'Outside music, letting an LLM write a formal artefact that a deterministic program executes is established (PAL; Logic-LM; LLM-Modulo frameworks); its known weak point is the translation into the formal language (Logic-LM: 32.6-79.9% executable on expert-written problems), and repair against the executor raises executability more than correctness. MGL compiled by seeded engines is a music instance of this pattern; our contribution is the instance and its replay, not the pattern.' Add Logic-LM to C01-R3 (indirect) and PAL to C01-R1 (indirect).

### agents-02 (C01-R2; missing comparison; prior status: answer_insufficient)

C01-R2 concedes that decoding-time grammar constraints prevent malformed output while MidiGenesis only detects it after generation (one repair turn, then refusal). An agents referee will ask why the design forgoes the prevention route for the local arm, where it is cheap: the local Qwen runs on LM Studio, whose llama.cpp backend supports grammar- or JSON-schema-constrained sampling, and grammar-constrained decoding lets off-the-shelf open models produce guaranteed-valid structures and outperform unconstrained decoding without finetuning (Geng et al., EMNLP 2023). Qwen is where acceptance failed (44 of 118 recorded Qwen cells without an accepted plan in X8, against 2 of 111 Claude cells), yet the paper never says whether those failures were syntactic (preventable by a grammar) or semantic (validator-only), and Sections 6, 9 and Future work list no constrained-decoding arm. The concession costs (Tam et al.; Grammar-Aligned Decoding) are real, but they argue for measuring the trade-off, not for omitting it.

- Basis: doi:10.48550/arxiv.2305.13971
- Prior answer: assertionoutline.md C01-R2 argument (conceded: decoding-time grammars distort the distribution; strict formats can lower accuracy); manuscript.md Sec 3.2 cites Tam et al.
- Proposed answer: **concede**. Add to Section 8 and Section 6: 'MidiGenesis validates after generation. Grammar-constrained decoding, available for the local model, would prevent syntactic errors (Geng et al. 2023) but not the validator's semantic refusals, and can cost accuracy (Tam et al. 2024). We did not classify the 44 failed Qwen cells into syntactic and semantic failures and did not run a constrained-decoding arm.' Then classify the failed cells from the recorded diagnostics (no provider spend).

### agents-03 (C04-R1; contrary evidence; prior status: answer_insufficient)

C04-R1 still states that role prompts partition a task into subproblems that one undifferentiated prompt covers less completely, resting on unmatched studies. Newer work separates two things roles do. With agents, topology, call budget and a ground-truth evaluator held constant, removing Planner/Executor/Reviewer role instructions removed specialization without lowering first-pass accuracy, and a role-structured Reviewer's gatekeeping cut the team's feedback opportunities, so the role-free team recovered more often in all five settings (forcing submission raised recovery from 0.198 to 0.613). An audit of nine multi-agent studies finds that against sampled or budget-matched baselines the mean multi-agent difference is -0.042 and 53 of 123 gains over a greedy pass vanish. MidiGenesis runs 9 role profiles including critic and reviewer roles that gate proposals, so the gatekeeping mechanism is the relevant risk, and it is not discussed. The budget-matching point itself is already conceded in C04's claim and counterargument.

- Basis: openalex:W7225258514, openalex:W7233915691
- Prior answer: assertionoutline.md C04 claim and C04 counterargument (red team RP-141) concede parity or loss at matched budgets; C04-R1 text keeps the partition benefit from unmatched studies (ComposerX, ChatDev, Self-collaboration, SPP)
- Proposed answer: **narrow**. C04-R1: 'Because role prompts produce behavioural specialization; at a matched call budget they did not improve first answers (Yang et al. 2026, preprint), and a reviewer role that gates submission can reduce the feedback a team receives and its recovery; most budget-matched comparisons found parity or loss.' Specify the blocked roles arm with a declared resource vector (thinking tokens, total tokens, cost, latency, samples, tool calls) and a sampled single-agent baseline, as PACE proposes.

### agents-04 (C06-R4; construct validity; prior status: answer_insufficient)

C06 and C05-R3 are conditional on a 'sound' check, and the C06-R4 argument then asserts that MidiGenesis's checks answer the reward-hacking evidence because they are deterministic and not writable by the reviser. Deterministic is not sound. The paper's own findings show several of its deterministic checks are not sound for what they are used to judge: two metrics misassigned by the plan, two gameable under weak mutation, an energy-arc objective unknown on every piece, an analyzer that reads only the first lead track, theme recurrence that reads 0 for MGL songs, and a rule parser that misses keys in two phrasings (Sections 3.7, 5.6, 5.8, 5.10). The shipped reviser guards candidates with the critic's metrics (revision_specialist.cpp, cited in C06-R2). A 2026 case study shows the consequence: a deterministic verifier with a data-loading defect raised unsupported alerts, six LLMs completed 10,090 repairs against them without refusal, questioned the faulty value in at least 0.38% of repairs, and moved walking trips from about 70% to under 10%. A revision loop driven by an unsound deterministic check optimises toward the defect.

- Basis: openalex:W7242542668
- Prior answer: assertionoutline.md C06-R4 argument ('MidiGenesis checks are deterministic and not writable by the reviser (propose-only tools), which answers ImpossibleBench and Pan, but their coverage of musical regressions and their false-positive rate against musical judgement are unmeasured (C13)')
- Proposed answer: **narrow**. C06-R4 argument: replace the sentence with 'MidiGenesis checks are deterministic and not writable by the reviser, which removes reward hacking by editing the check, but determinism does not make them sound: X6 and the earlier metric study found misassigned and gameable metrics, and a loop driven by a faulty deterministic verifier repairs toward the fault (Lucas and Kim 2026, preprint). Only MGL validation and lock checks are claimed as sound, and only for the rules they encode; metric guards are not.'

### agents-05 (C11; framing; prior status: answer_insufficient)

C11 declares itself design rationale with no evaluation, and no counted study evaluates such a layer; at an ML venue a claim with no test of the claimed benefit is not a contribution, and the four reasons only motivate parts. Two specifics make it weaker than stated. (1) 'Conclusions stay scoped to the recorded model versions' is a weaker control than available: Anthropic is the one first-party provider that names pinned evaluated snapshots (Silent Updates, Table 6), yet the connect step selects the newest Opus available to the key and no check compares requested and served model. (2) The comparisons the layer is meant to make interpretable are model-by-harness interactions; newer audits show that separating them needs crossed designs (two models by two harnesses, matched versions; at least 20-28 runs for one clean contrast), and the same weights under different GPU count, type and batch size differ by up to 9% accuracy standard deviation under BF16 even with greedy decoding. These strengthen C11's concessions but also show that what the layer adds, beyond recording configuration, is untestable without such a design.

- Basis: openalex:W7202357543, openalex:W7242029918, doi:10.48550/arxiv.2506.09501
- Prior answer: assertionoutline.md C11 claim (design rationale; scoped to recorded model versions) and C11 counterargument (red team RP-148: locality confounded with model identity)
- Proposed answer: **drop**. Move C11 out of the claim set into Appendix C.3 as design rationale. If kept: 'Records of model version, weight precision, runtime, hardware and provider make configurations comparable only under a crossed design; the product does not pin a dated model snapshot although the provider offers one, so recorded versions are aliases the client cannot verify.'

### agents-06 (C12-R1; overclaim; prior status: new)

C12 says reservation and caps 'bound LLM spend by construction'. At the pin, the preflight bound is a heuristic, not a construction: the input upper bound is (characters + 1)/2 plus 16 tokens per turn (src/ai/budget.cpp:78-90 at f30c9b8d), which is not guaranteed to cover provider-side tokens (tool-use preambles, the served model's tokenizer, which C11 itself says differs across models) and is not validated against reported usage; the worst-case cost prices all input at the base input rate (budget.cpp:251-255), so cache-write pricing is outside the preflight if caching is ever enabled; a request with no configured price cannot be bounded in money, and an over-cap approver may approve a crossing. Billed hidden reasoning cannot be verified by the client, and relays can alter effort and usage fields without errors (Zhang et al. 2026, preprint: six of seven commercial relays failed an effort audit). What holds by construction is the request count and the declared max_tokens per call; the input and money bounds are estimates.

- Basis: openalex:W7241633487
- Prior answer: red team RP-149 (assertionoutline.md C12 counterargument) called the claim near-tautological for spend; it did not test whether the bound is constructed or estimated
- Proposed answer: **narrow**. C12 claim: 'Caller-side reservation bounds the number of requests and each call's declared output limit by construction; input-token and money bounds rest on a conservative character-based estimate and user-entered prices whose coverage we did not test against provider-reported usage.' Acceptance test (no spend): for every recorded call with reported usage in the MG-286 records, report the ratio of provider-reported input tokens to the preflight input estimate (pass if no call exceeds 1.0).

## Minor objections

### agents-07 (C06-R2; contrary evidence; prior status: new)

The self-correction evidence behind C06-R2/R4 and C04-R3 (Huang et al.; Stechly et al.; Kamoi et al.; Tyen et al.) is from models not trained to self-correct. SCoRe (ICLR 2025) shows RL training yields positive intrinsic self-correction and cuts correct-to-incorrect flips from 15.8% to 1.4% on MATH. Both models MidiGenesis uses (Claude Opus 5.5 and Qwen3.8) are RL-trained reasoning models, so 'self-generated feedback is unreliable' should be dated and scoped, not stated as general.

- Basis: doi:10.48550/arxiv.2409.12917
- Prior answer: none: SCoRe absent from lit/C04.json, lit/C06.json and the red-team files
- Proposed answer: **narrow**. Add to C06-R2: 'for models not trained to self-correct; RL-trained self-correction cut correct-to-incorrect flips from 15.8% to 1.4% on MATH (Kumar et al. 2025), so the size of the flip risk for current reasoning models is open.'

### agents-08 (C06-R3; missing comparison; prior status: new)

C06-R3 recommends a small fixed round limit with resampling as the alternative use of late budget. A training-free alternative is now measured: detect when revision reaches a fixed point and reallocate the remaining compute to fresh samples (Adaptive Replay Refinement), which matched majority voting at equal compute on three of five math benchmarks with up to 2.4x fewer serial passes. A convergence-triggered stop is a cheaper default than a fixed bound for the planned revision arm.

- Basis: openalex:W7223158108
- Prior answer: assertionoutline.md C06-R3 argument (resampling as alternative use of late budget)
- Proposed answer: **defend**. Add ARR as indirect support for 'late budget is often better spent on fresh samples' and list a convergence-triggered stop beside the fixed bound in the planned revision arm.

### agents-09 (C01-R3; method; prior status: answer_insufficient)

X8's 30 prompts are the benchmark's tuning prompts (Appendix A row on 1fe09d72: after the pin 'the parser reads the stated key in all 30 tuning prompts'; Appendix B: 'matched subset of tuning prompts'). The post-pin parser fix was therefore made on the evaluation prompts, and the plan prompt and repair hints may have been developed on them too. Any later LLM-versus-parser or plan-versus-brief contrast on these prompts measures fit to the tuning set. The debate re-analysis by Lian (2026) shows how parser coverage alone can create or remove an apparent effect, which X8's key contrast already concedes.

- Basis: openalex:W7242542998
- Prior answer: manuscript.md Sec 7 External validity ('30 development prompts') and Sec 5.8 (key contrast is parser coverage); neither names the overlap between tuning and evaluation prompts
- Proposed answer: **concede**. Section 7: 'The 30 prompts are the benchmark's tuning prompts; the rule parser was adjusted on them after the pin, so X8 and any rerun on them do not estimate behaviour on unseen briefs. Planned reruns use a held-out prompt set written before the fix.'

### agents-10 (C05-R1; contrary evidence; prior status: already_answered)

Tool-output overreliance and tool calling by small local models: models adopt wrong retrieved content over a correct prior (ClashEval), irrelevant tool output distracts (GSM-IC; SWE-agent's verbose viewer), and an 8B model calling tools itself got more wrong answers. A referee in this field would raise these against any 'tools ground facts' reason.

- Basis: reasoning
- Prior answer: assertionoutline.md C05-R1 argument and C05 counterargument (red team RP-142): conceded and narrowed to fact grounding; manuscript.md Sec 5.11 says nothing tests whether tools help
- Proposed answer: **defend**. No change; the existing concession answers it.

## Questions to the authors

1. Of the 44 Qwen cells without an accepted plan, how many failed on syntax (preventable by grammar-constrained sampling) and how many on semantic validation? Was constrained decoding considered for the LM Studio path?
2. Which MidiGenesis checks do you claim are sound, for which property, and on what evidence? Does the shipped reviser accept or reject candidates using any metric that X6 or the earlier metric study found misassigned or gameable?
3. How does Contribution 4 relate to PAL, Logic-LM and LLM-Modulo frameworks? What does MGL plus seeded engines add beyond a music instance of that pattern and replay?
4. Has the preflight input estimate ((characters+1)/2 + 16 per turn) ever been below the provider-reported input tokens in the recorded runs? Why does the worst-case cost not use the cache-write price?
5. Why does the connect step choose the newest Opus rather than a pinned dated snapshot, given that the provider offers pinned snapshots?
6. For the blocked roles arm, which resources will be matched (thinking tokens, total tokens, cost, latency, samples, tool calls), and will the single-agent baseline be sampled (self-consistency) rather than greedy?
7. Were the plan prompt, repair hints or tool descriptions developed on the same 30 prompts that X8 evaluates?

## Grade proposals

Rubric A-D from specs/rp-179-peer-review-panel/spec.md Clarifications.

| Claim | Grade and reason |
|---|---|
| C01 | C: comparative evidence is preprints with mechanisms not isolated and the claim is largely conceded to design rationale; adding PAL and Logic-LM (agents-01) adds peer-reviewed indirect support but does not lift it to B. |
| C04 | D now (agents-03 unanswered: C04-R1 keeps an unmatched role-partition benefit); C after narrowing R1, since the claim is then a hypothesis resting on conceded, mostly preprint, non-music evidence. |
| C05 | C: narrowed to fact grounding, explicit-rule validation and coarse trace classification; the musical endpoint is untested and conceded. |
| C06 | D now (agents-04: soundness is asserted for MidiGenesis checks that the paper's own audit shows are not all sound); C once the soundness claim is restricted to validation and lock checks. |
| C11 | D: no study and no experiment evaluates the claimed benefit of the layer; recommend dropping it from the claim set (agents-05). |
| C12 | D now (agents-06: 'by construction' overstates a heuristic money and input bound); C after narrowing to request counts and per-call output limits with the estimate stated. |

## Recommendation

**Major revision** of the claim set. The manuscript's own scope is defensible; the changes are wording and framing (agents-01, -03, -04, -05, -06), one stated limitation with a no-spend analysis (agents-02: classify the failed Qwen cells), and one no-spend acceptance test (agents-06: preflight estimate against reported usage).

## Candidates

| work_key | Title (year, type) | Side, target, directness | Access | How found |
|---|---|---|---|---|
| doi:10.48550/arxiv.2211.10435 | PAL: Program-aided Language Models (2023, conference) | support, C01-R1, indirect | full_text | lookup:doi:10.48550/arxiv.2211.10435 (field knowledge; identity via oa.py get) |
| doi:10.48550/arxiv.2305.12295 | Logic-LM: Empowering Large Language Models with Symbolic Solvers for Faithful Logical Reasoning (2023, conference) | support, C01-R3, indirect | full_text | lookup:doi:10.48550/arxiv.2305.12295 (field knowledge; identity via oa.py get) |
| doi:10.48550/arxiv.2402.01817 | Position: LLMs Can't Plan, But Can Help Planning in LLM-Modulo Frameworks (2024, position) | support, C04-R3, indirect | full_text | lookup:doi:10.48550/arxiv.2402.01817 (field knowledge; also cited by Lucas and Kim 2026, found via cites:W4387355948) |
| doi:10.48550/arxiv.2305.13971 | Grammar-Constrained Decoding for Structured NLP Tasks without Finetuning (2023, conference) | support, C01-R2, indirect | full_text | lookup:doi:10.48550/arxiv.2305.13971 (field knowledge; the OpenAlex search 'grammar constrained decoding music ABC notation language model' found no music constrained-decoding study) |
| doi:10.48550/arxiv.2409.12917 | Training Language Models to Self-Correct via Reinforcement Learning (SCoRe) (2025, conference) | contrary, C06-R2, indirect | full_text | lookup:doi:10.48550/arxiv.2409.12917 (field knowledge; chase seed cites:W4387355948, Huang et al. 2024) |
| doi:10.48550/arxiv.2506.09501 | Understanding and Mitigating Numerical Sources of Nondeterminism in LLM Inference (v1 title: Give Me FP32 or Give Me Death?) (2025, conference) | support, C11-R1, indirect | full_text | lookup:doi:10.48550/arxiv.2506.09501 (field knowledge; chase seed cites:W4404313858) |
| openalex:W7233915691 | PACE: More Agents, More Samples, or More Thinking? Untangling Coordination, Ensembling, and Test-Time Compute in Multi-Agent LLMs (2026, preprint) | support, C04-R1, indirect | full_text | cites:W4415257516 |
| openalex:W7242542998 | Does Multi-Agent Debate Beat Sampling? Correction, Dependence and Measurement Error (2026, preprint) | support, C11-R4, indirect | full_text | cites:W4387355948 |
| openalex:W7225258514 | Beyond Division of Labor: How Roles Shape Feedback and Recovery in Multi-Agent Systems (2026, preprint) | contrary, C04-R1, direct | full_text | cites:W4391833261 |
| openalex:W7242542668 | Garbage In, Verified Out When the Verifier Is Wrong (2026, preprint) | contrary, C06-R4, indirect | full_text | cites:W4391833261 |
| openalex:W7202357543 | Silent Updates: Measuring and Closing the Post-Deployment Disclosure Gap (2026, conference) | support, C11-R2, indirect | full_text | cites:W4404313858 |
| openalex:W7241633487 | Did You Get the Reasoning You Paid For? Reference-Free Effort Auditing for LLM APIs via Pairwise Exchangeability (2026, preprint) | support, C12-R1, indirect | full_text | cites:W4404313858 |
| openalex:W7242029918 | Can Coding-Agent Leaderboards Tell Whether a Harness Advantage Is Model-Specific? An Audit of Terminal-Bench and SWE-bench (2026, preprint) | support, C11-R1, indirect | full_text | cites:W4415257516 |
| openalex:W7223158108 | Adaptive Replay Refinement: Allocating Test-Time Compute Between Revision and Resampling (2026, preprint) | support, C06-R3, indirect | full_text | cites:W4391833261 |

Findings, locators and URLs are in peer-review/agents.json. Full texts are under out/rp179/agents/pdf/.

## Search record

- Calls (oa.py, reviewer `agents`): 29 in total: 7 identity lookups (free), 20 `cites` calls (0.0001 USD each) and 2 keyword searches (0.001 USD each). Cost from `oa.py budget`: 0.0040 USD for `agents` (pass total 0.027 USD when this report was written; daily remaining 0.1824 USD). No refusals.
- Ten of the 20 `cites` calls were repeats: the first two attempts on five seeds were charged but their output was lost to a console-encoding error (cp1252 under `python -I`, which ignores PYTHONIOENCODING); fixed with `python -I -X utf8`. Wasted cost 0.0010 USD.
- Chase seeds (cites, newest first, page 1 of 25): W7214058364 MusicConstraintBench (0 citing works), W7168327706 twelve-tone harness (0), W7125231248 CooperBench, W4396819664 ComposerX, W4387355948 Huang et al. 2024 (1,725 citing), W4391833261 Stechly et al. (216), W7203779088 StruSpec (0), W4404313858 Model Equality Testing (83), W4415257516 HAL (184), W4400337927 AI Agents That Matter (522). Results kept in out/rp179/agents/cites-*.json.
- Keyword searches (2 of the 12 allowed): 'grammar constrained decoding music ABC notation language model' (no music constrained-decoding study found); 'multi-agent music composition single agent baseline LLM' (no new budget-matched music study; ComposerX first). No further searches, to save the shared daily budget.
- Known-item lookups (free `get` for identity): PAL, Logic-LM, LLM-Modulo, Grammar-Constrained Decoding, SCoRe, Yuan et al. (numerical nondeterminism).
- Full text: all 14 candidates downloaded from arXiv (3 s between requests) and read with pdftotext; none is abstract-only. Seen in the chase but not read in full and not listed as candidates: 'Mighty Models, Terrible Teammates' (arXiv 2612.01514), 'Language model teams as distributed systems' (PNAS 2026), 'Scaling Inference-Time Compute with Teams of Coding Agents' (arXiv 2610.17471), 'How Far Can Pretrained LLMs Go in Symbolic Music?' (arXiv 2601.22764), 'API-TAIL' (arXiv 2610.36801).
- Code read (no change): src/ai/budget.cpp at the pin f30c9b8d (lines 78-90 input estimate; 234-275 preflight; 300-325 charging).
