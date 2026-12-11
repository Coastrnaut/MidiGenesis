# Tool loops, validators and self-correction: literature note for the MGL tools arm

Question: does letting an LLM call checking or analysis tools in a loop improve structured output? What does the
evidence say about the number of loop steps, and about self-correction with no outside feedback?

Context: Claude writes a song plan in MGL. Read-only tools can be offered (an MGL validity checker, an engine and
strategy search). Round 5 found that tool use raised cost with no measured benefit. RC1 ran a tools arm with a
2-call limit, and every cell hit the limit.

Verification: each id below was checked on its arXiv abstract page on 2026-12-09. Numbers marked "(full text)" were
read in the arXiv PDF of the stated version. Venues are as the arXiv page states them. Anything not checked is
marked "unverified".

## Sources

### 1. Huang et al. 2024, intrinsic self-correction
Jie Huang, Xinyun Chen, Swaroop Mishra, Huaixiu Steven Zheng, Adams Wei Yu, Xinying Song, Denny Zhou.
"Large Language Models Cannot Self-Correct Reasoning Yet." ICLR 2024. arXiv:2310.01798 (verified).
- It tests "intrinsic self-correction": the model revises its own answer with no outside feedback.
- On reasoning tasks the models mostly fail to fix their answers, and sometimes accuracy drops after the
  self-correction step.
- Bearing: a loop that only asks the model to look again adds no new information, so it should not be expected to help.
- Limitation: reasoning benchmarks with one right answer. It says little about open-ended or creative output.

### 2. Kamoi et al. 2024, survey
Ryo Kamoi, Yusen Zhang, Nan Zhang, Jiawei Han, Rui Zhang. "When Can LLMs Actually Correct Their Own Mistakes? A
Critical Survey of Self-Correction of LLMs." TACL 12 (2024), 1417-1440. arXiv:2406.01297 (verified).
- Three conclusions. Prompted self-correction has not been shown to work in general, except on tasks that suit it.
  It works well when reliable external feedback exists. Large-scale fine-tuning makes self-correction possible.
- The authors also say many earlier studies use unfair set-ups that overstate self-correction. They give a checklist
  for experiment design.
- Bearing: the most direct summary for our question. The useful ingredient is reliable external feedback, not the loop.
- Limitation: a survey. Its verdicts depend on how the authors sorted and rated the studies it covers.

### 3. Gou et al. 2024, CRITIC
Zhibin Gou, Zhihong Shao, Yeyun Gong, Yelong Shen, Yujiu Yang, Nan Duan, Weizhu Chen. "CRITIC: Large Language
Models Can Self-Correct with Tool-Interactive Critiquing." ICLR 2024. arXiv:2305.11738 (verified).
- The model checks parts of its output with external tools (search for facts, a code interpreter for programs) and
  then revises its output using what the tools return.
- It improves results on free-form QA, mathematical program synthesis and toxicity reduction. The authors conclude that
  external feedback is "crucial" for self-improvement.
- Bearing: this is the validator-in-the-loop pattern. The gain comes from tools that return new information.
- Limitation: the tasks have verifiable answers or a scoring tool. I did not check the per-round numbers or the
  no-tool ablation in the full text.

### 4. Madaan et al. 2023, Self-Refine
Aman Madaan et al. (16 authors). "Self-Refine: Iterative Refinement with Self-Feedback." arXiv:2303.17651
(verified; the arXiv page lists no venue; NeurIPS 2023 publication unverified).
- The same model writes, critiques and rewrites, for up to 4 iterations. It reports about 20% absolute average gain
  over one-pass output across 7 tasks.
- Steps (full text, v2): gains are largest in early iterations, and the paper names "diminishing returns". Example:
  Constrained Generation goes from 29.0 to 49.7 by iteration 3. Quality can go up and down when feedback covers several
  aspects (acronym task).
- Math reasoning gains were small. ChatGPT's feedback said "everything looks good" on 94% of instances. With an oracle
  that flags wrong answers, gains rose to about 5 points (64.06 to 68.9 in their Table 9).
- Bearing: without informative feedback the loop stalls. With a signal that something is wrong, it works.
- Limitation: much of the gain is on soft, preference-judged tasks. Huang et al. and Kamoi et al. criticise set-ups
  like this one.

### 5. Chen et al. 2023, Self-Debugging
Xinyun Chen, Maxwell Lin, Nathanael Schärli, Denny Zhou. "Teaching Large Language Models to Self-Debug."
arXiv:2304.05128 (verified; the arXiv page lists no venue; ICLR 2024 unverified).
- The model debugs its own code using execution results, unit-test feedback and its own explanation. Gains are up to
  12% where unit tests exist (TransCoder, MBPP). Without unit tests (Spider) the gain is 2-3%.
- Steps (full text, v2): the maximum was 10 turns, but successful debugging "mostly end[s] within 3 turns". On
  Spider, the gain after the first turn is within 0.1%. On TransCoder, most of the gain comes from the first turn.
- Bearing: richer execution feedback gives larger gains. Returns per extra turn fall off fast.
- Limitation: code tasks with executable checks. The feedback is far more exact than a style judgement.

### 6. Olausson et al. 2024, cost-aware self-repair
Theo X. Olausson, Jeevana Priya Inala, Chenglong Wang, Jianfeng Gao, Armando Solar-Lezama. "Is Self-Repair a Silver
Bullet for Code Generation?" ICLR 2024. arXiv:2306.09896 (verified).
- Once the cost of repair is counted (the same budget could buy more fresh samples), gains from self-repair are often
  small, vary by subset, and sometimes disappear.
- Repair is limited by feedback quality. Feedback from a stronger model gives much larger gains. Human feedback to
  GPT-4 was better still.
- Bearing: this matches the Round 5 finding of more cost and no benefit. Judge a tool loop at equal spend, not equal
  call count.
- Limitation: code benchmarks with unit tests. The models studied predate current Claude models.

### 7. Ni et al. 2023, LEVER
Ansong Ni, Srini Iyer, Dragomir Radev, Ves Stoyanov, Wen-tau Yih, Sida I. Wang, Xi Victoria Lin. "LEVER: Learning to
Verify Language-to-Code Generation with Execution." ICML 2023. arXiv:2302.08468 (verified).
- A trained verifier reranks sampled programs using their execution results. Gains are 4.6% to 10.9% over the base
  code LLM on four datasets.
- Bearing: a checker can also be used to pick among samples instead of looping, which is a useful baseline for a
  tools arm.
- Limitation: the verifier is trained on the task. MGL has no such trained verifier.

### 8. Yao et al. 2023, ReAct; Shinn et al. 2023, Reflexion (background)
Shunyu Yao, Jeffrey Zhao, Dian Yu, Nan Du, Izhak Shafran, Karthik Narasimhan, Yuan Cao. "ReAct: Synergizing Reasoning
and Acting in Language Models." ICLR 2023 (camera-ready per arXiv comment). arXiv:2210.03629 (verified).
Noah Shinn, Federico Cassano, Edward Berman, Ashwin Gopinath, Karthik Narasimhan, Shunyu Yao. "Reflexion: Language
Agents with Verbal Reinforcement Learning." arXiv:2303.11366 (verified; the page lists no venue; NeurIPS 2023 unverified).
- ReAct interleaves reasoning with tool actions (a Wikipedia API). It reports +34 and +10 points absolute success over
  baselines on ALFWorld and WebShop. Reflexion stores verbal reflections on task feedback across trials. It reports
  91% pass@1 on HumanEval versus 80% for GPT-4.
- Bearing: both get their gains from an environment or test signal that returns new information.
- Limitation: agent and benchmark tasks with clear success signals. Neither study looks at step budgets for
  generating a structured document.

### 9. Music-specific
- Deng et al. 2024, "ComposerX: Multi-Agent Symbolic Music Composition with LLMs." arXiv:2404.18081 (verified; no
  venue listed). Multi-agent GPT-4 roles (leader, melody, harmony, instrument, reviewer, arranger) work in ABC
  notation through several review and refine rounds. Full text (v2): the multi-agent set-up was preferred over
  single-agent prompting (preference 0.57-0.77). One-pass generation success rate was 98.2% for GPT-4-Turbo and 73.0%
  for GPT-3.5-Turbo. A "good case" rate of 18.4% was judged by experts. It works "without the need for external tools".
  The reviewer is an LLM, not a validator. Limitation: the paper does not separate validity gains by number of rounds.
- Yu et al. 2023, "MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models."
  arXiv:2310.11954 (verified; no venue listed). The LLM breaks requests into subtasks and calls music tools. The
  abstract reports no quantitative evaluation, so it gives no evidence on loop benefit.
- Yuan et al. 2024, "ChatMusician: Understanding and Generating Music Intrinsically with LLM." arXiv:2402.16153
  (verified; no venue listed). Continued pretraining and fine-tuning of LLaMA2 on ABC notation. No tools and no loop.
  It is relevant only as evidence that the format can be learned in training instead of fixed at inference.
- ByteComposer, SongComposer and CoComposer: not checked in the time available (unverified). Not cited.

## Synthesis

- Tool loops help when the tool returns new, specific, reliable information that the model could not produce itself:
  execution results, unit tests, search hits, a validator's error (CRITIC, Self-Debugging, Kamoi et al.).
- They do not help, and can hurt, when the "feedback" is the model judging itself with no new signal (Huang et al.).
  Self-critique tends to say "looks good" (94% in Self-Refine's math task).
- The richness of the feedback matters. Pass/fail gives less than a specific error with location (Self-Debugging:
  2-3% without unit tests, up to 12% with them; Olausson: better feedback gives much larger gains).
- Returns per step fall off fast. Most of the gain comes in the first 1-3 rounds, and later rounds add little
  (Self-Refine names diminishing returns; Self-Debugging mostly ends within 3 turns, with under 0.1% after turn 1 on Spider).
- At equal cost, repair can tie with simply sampling again (Olausson). Compare arms at equal spend.
- Prediction for MGL: an MGL validator in the loop should raise plan validity, but only if its messages are specific
  (line, rule, expected form) and validity is not already near ceiling. Most of the gain should come from the first
  1-2 validator rounds.
- RC1's 2-call limit being hit in every cell suggests the budget cut the loop off before it finished. A budget of
  about 3-4 calls, with stop-on-valid, is the range the code literature supports. More is unlikely to pay.
- The engine or strategy search tool is a different case. It gives options, not error signals, so this literature
  predicts no reliable gain for it. Round 5's null result is consistent with that.
- Caveats: all loop-step evidence is from code, QA and math with GPT-3.5/4-era models. None measures musical quality,
  and no music paper here isolates validator feedback. Treat these as predictions to test, not established effects.
