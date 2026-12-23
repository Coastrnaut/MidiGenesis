# What do studies say about cut-off and continued model output, and about writing first and encoding later?

Group R32, branch research-runs32, 2026-12-22, 20:01 to 20:15 EST. Documents and web only: no product program, no model run,
nothing listened to. Items: RP-657 and RP-334 (the parts on draft-then-encode).

## Short answers

1. **Seam: no study found.** Nobody we could find measured how often text is lost or repeated when a model continues a cut-off
   answer. The nearest work points two ways: a join inside a line often has overlapping text; a join between whole lines does not
   need trimming, and trimming it does harm.
2. **Format: mixed.** Strict formats lowered scores most for small models and older ones. For newer large models the loss is small,
   absent or reversed. Writing first and encoding second usually wins part of the loss back, for about double the tokens. One study
   tested writing; none tested music.
3. **Length: quality mostly falls with length**, in tests from about 500 to 32,000 tokens. Some strong models lose little.
4. **Effort: more thinking helps mathematics a lot, code often, and writing very little.** The step from high to maximum effort goes both
   ways on code (11 points worse to 18 better) and is small in mathematics. No study found that varies the effort level for long creative writing or for music.

"Preprint" means not peer reviewed as far as the source page says. Numbers were read in the source text by one reader.

## 1. The seam

| Study | What was measured | Number | Limits |
|---|---|---|---|
| [2505.18789](https://arxiv.org/abs/2505.18789), Ahmad et al., preprint | Code filled into a gap, tests passed, before and after removing text that repeats the neighbour (Table 2) | Gap inside lines: 0.9 to 12.4% (7B), 5.9 to 22.7% (32B), 34.2 to 43.0% (7B, trained for it). Whole lines, trained model: 91.6 **down to** 88.7% (one line), 67.4 **down to** 61.0% (several) | Filling a gap, not continuing an answer. Code only. One model family |
| [2611.22148](https://arxiv.org/abs/2611.22148), accepted at NeurIPS 2026 (its arXiv comment) | Fiction to 16,000 tokens in one forced run, or in turns of 4,000 with "Continue." (Appendix I.1, Table 22) | Share with loops 0.95 forced, 0.50 with turns (top-p rule, temperature 1). Judge score of the last part about 2.5 against 4.2 | The model had stopped by itself; it was not cut off. Open models. A model was the judge |
| [2408.07055](https://arxiv.org/abs/2408.07055) (LongWriter), read as preprint | Text of 4,000 to 20,000 words in one go, or piece by piece with the earlier text in view, or pieces in parallel (Table 2, Table 6) | Quality 85.3, 87.5, 80.9. Coherence 95.2, 93.3, 88.5 | Planned pieces, not a cut. 120 prompts. GPT-4o judged GPT-4o |
| [2601.23223](https://arxiv.org/abs/2601.23223), Xu et al., preprint | A prompt that ends inside a token (Table 3) | Code accuracy 88.48 to 5.05% (Qwen3-32B) | Raw text completion. The authors say chat, where special tokens part prompt and answer, is generally not affected |
| [2510.11713](https://arxiv.org/abs/2510.11713), ICML 2026 (its arXiv comment) | Thinking stopped by force, then the answer | Early stops often gave longer answers, "sometimes up to ten times longer": the thinking goes on in the answer | Small open models, mathematics and code |

**Disagreement.** Going on in turns looks better than one forced run in 2611.22148, and slightly less coherent than one run in
LongWriter. The first compares with a run that was forced past its natural end, so the two do not clash.

**Documentation, not a study** (platform.claude.com, read 2026-12-22). One page shows a "continue from where you left off" message
and joins the pieces end to end. It says nothing about overlap. A newer beta feature, Resumable Messages, continues the same
answer after the token maximum, also inside a sentence, and the unfinished block arrives whole: "You never join two parts of a
block." It works through the API. Whether our command-line runs can use it was not checked.

## 2. Strict format, and writing first then encoding

| Study | What was measured | Number | Limits |
|---|---|---|---|
| [2408.02442](https://arxiv.org/abs/2408.02442), Tam et al., EMNLP 2024 industry track; already in our register | School mathematics, JSON asked for in the prompt against a forced JSON schema (Table 1, Table 2). Free text: claude-3-haiku 86.51, gpt-3.5 75.99, gemini 89.33 | claude-3-haiku 86.99 to 23.44; gpt-3.5 74.70 to 49.25; gemini 89.66 to 89.21; gpt-4o-mini 94.57 to 91.71. Free text then convert: "nearly identical" to free text | Older models. Sorting tasks were better in JSON |
| [2604.03616](https://arxiv.org/abs/2604.03616), Lee et al., preprint | **Writing** in LaTeX, change in judge score against free text, no thinking (Table 2) | One step: -15.7, -6.8, -13.7, -6.8, -4.8. Two steps: -7.0, -0.5, -6.1, -4.2, -1.5 | Five small models. A model was the judge. With thinking, two steps were worse for one of the five (-12.9 against -6.5) |
| Same | Reasoning tasks, two steps against one (Table 5) | Better in 42 of 72 comparisons, worse in 2 | The large closed models lost almost nothing: +1.2, +2.5, +2.5, -5.2 (Table 4) |
| [2610.35328](https://arxiv.org/abs/2610.35328), preprint | School mathematics, Qwen3-8B, JSON asked for but not forced, against two steps (Table 6) | 56.7 against 88.8. With the format forced: 90.9 against 90.1 | Open models of 1.7B to 32B. Two steps "nearly doubles token usage" |
| [IJCNLP-AACL 2026 long.209](https://aclanthology.org/2026.aacl-long.209/), Kanishka and Mandora, peer reviewed | Order of fields, GPT-4o, school mathematics (Table 1, p. 4624) | Free 88.78; answer field first 55.34; reasoning field first 95.60 | Short answers. Reasoning first was best in 13 of 20 pairs, not all |
| [2509.21791](https://arxiv.org/abs/2509.21791), preprint | Does the format itself cause a change? GPT-4o | "no causal impact in 43 out of 48 scenarios" | Short answers. Small models were affected in 7 of 24 |

*Corrected by the lead after the merge: the conference of long.209 (the first link opened another paper), and what Tam's numbers compare.*

**Studies that disagree.** Tam and Lee find a cost of format. The last two find little cost, or a gain when the reasoning comes
before the answer. Model size, the order of the fields and how the prompt asks for the format explain much of the gap.

**Music.** [2605.13431](https://arxiv.org/abs/2605.13431) (Text2Score, preprint) lets one model plan and a trained model write the
notation: 97.48% valid files, against 50.00% for a system of several prompted models (its Table 2). It has no arm without a plan, so
it does not show that two steps help. No study found compares a free musical draft plus encoding with direct notation.

## 3. Very long output

| Study | What was measured | Number | Limits |
|---|---|---|---|
| [2501.05414](https://arxiv.org/abs/2501.05414) LongProc, COLM 2025 | **Long structured output**, graded by rule, at 500, 2,000 and 8,000 tokens (Table 3) | GPT-4o 94.8, 83.4, 38.1. Claude 3.5 Sonnet 78.4, 57.5, 22.0. Gemini 1.5 Pro 89.2, 79.4, 54.0 | 2024 models. Longer tasks also have more to get right |
| [2510.24345](https://arxiv.org/abs/2510.24345) LongWeave, EMNLP Findings 2025 | Writing tasks checked by rule, 1,000 to 8,000 tokens (Table 3) | DeepSeek-R1 63.86 to 42.28; GPT-4o 56.18 to 25.03 | Made-up tasks. 17.0% of failures of one thinking model were thinking that never ended (Table 4) |
| [2409.02076](https://arxiv.org/abs/2409.02076) LongGenBench, ICLR 2025 | Instructions kept, 16,000 to 32,000 tokens (Table 3) | Llama3.1-70B 16.7 to 13.7%; Qwen2-72B 22.7 to 11.5% | 2024 open models. "approximately 45% of long outputs exhibited significant repetition" |
| [2611.22148](https://arxiv.org/abs/2611.22148), NeurIPS 2026 | Forced fiction to 16,000 tokens, first part to last part | About 5 to about 2.5; newer models about 7.0 to about 4.1 (Table 19) | The authors say part of the loops comes from forcing the length |

**Studies that disagree.** [2503.05244](https://arxiv.org/abs/2503.05244) WritingBench (NeurIPS 2025 datasets track) finds most models
stable with length and says Claude 3.7 and some others "effectively support extended response lengths" (Appendix A.4, Figure 7).
LongWriter's GPT-4o falls only from 94.6 to 85.3 (Table 2), but it also wrote less than it was asked for.

## 4. Thinking effort

| Study | What was measured | Number | Limits |
|---|---|---|---|
| [2604.03004](https://arxiv.org/abs/2604.03004) R2-Write, preprint | Thinking on against off, **writing** and mathematics (Table 1) | Writing: 78.2 to 79.1, 71.2 to 71.8, 78.8 to 79.0. Mathematics: +7 to +221% | Model judges. On or off, not levels |
| 2503.05244 WritingBench | Claude 3.7 with and without thinking (Table 3) | 7.91 against 7.85 of 10 | One pair; the difference is inside the spread given (0.11) |
| [2610.34491](https://arxiv.org/abs/2610.34491), preprint | Effort levels, eight models; four of them have both high and maximum (Table 4) | High to maximum, 89 terminal tasks: Kimi K3 80.9 to 73.0; GLM-5.2 71.9 to 71.9; Inkling 36.0 to 37.1; DeepSeek V4 Flash 64.0 to 69.7. 44 software tasks (corrected set): 52.3 to 70.5; 54.5 to 43.2; 45.5 to 54.5; 61.4 to 72.7. Mathematics and science: -2.0 to +4.4 points | Few tasks, wide overlapping intervals. Not writing. Claude Sonnet 5 was tested to extra high only: 70.8 to 75.3 (terminal), 47.7 to 50.0 (software) |
| [2609.21293](https://arxiv.org/abs/2609.21293) GameASG, preprint | Whole browser games, 47 tasks, one model (Table 7) | Fully correct: low 7, high 19, maximum 18. Thinking tokens 37,699, 138,232, 189,210 | One model. Maximum passed slightly more single checks |
| [2605.20364](https://arxiv.org/abs/2605.20364), preprint | Long reviews by models trained to think first | Finished 85.9 to 90.9% with thinking, close to 100% without the training; 88.6% of failures were loops inside the thinking | Small models, special training |
| [2407.21531](https://arxiv.org/abs/2407.21531), ISMIR 2024 | **Music theory**, step-by-step prompts | GPT-4 58.2 to 68.4; Gemma 45.7 to 36.1 | Old models. Except for GPT-4, step-by-step prompts led to broken notation |

**Studies that disagree.** [2605.10574](https://arxiv.org/abs/2605.10574) (preprint) counts ideas: Claude 3.7 gave about 18 without
thinking and 31 to 35 with it. The gain then levels off. LongProc finds thinking models about 10% better on long structured output.
[2507.14417](https://arxiv.org/abs/2507.14417) (TMLR 2025) finds tasks where longer thinking lowers accuracy.

**Documentation, not a study.** The effort page tells users to keep the maximum level for measuring a model's ceiling and expects
"often for only a small gain". It says models can reach the token maximum before they answer at that level.

## What follows for our songs, and what does not

Our facts are in `write-early-wording.md` and `finish-before-limit.md`. Each step below is a guess to test, not a result.

- **Seam.** The papers give no rate, so our own damage test (group R29) stays needed. Our cuts fall inside a line, which is the risky
  kind. Look for repeated text there as well as lost text. Do not trim whole-line joins automatically. Two ideas to test: ask the
  model to start again from the last whole line, or use Resumable Messages where a run goes through the API.
- **Format.** Our models are large and recent, where the loss is smallest. That speaks against expecting a big gain from two steps.
  But no study used a dense chart, so one matched test is reasonable: draft in words, then encode, against direct writing. It costs
  up to about double. Plan or comments before the notes agree with the "reasoning first" result; keep them.
- **Length.** Visible chart text is within the lengths tested. Compare late sections with early ones for repeats and missing parts.
- **Effort.** No study shows that maximum effort makes better songs. Its known risk, using up the tokens before writing, matches
  our own empty answers (59 of 138 in the old wording). A matched test of high against maximum effort is the most useful next run.

**It does not follow** that our songs are worse because of the chart format, the seams or the length; that a second step or less
effort would make them better; or that any percentage above holds for our models. No study here had listeners judge songs.

## What could not be read, and gaps

- [2608.26235](https://arxiv.org/abs/2608.26235) (effort levels): summary only; the full page is not on arXiv as text. Not used.
- [ACL 2026 long.1878](https://aclanthology.org/2026.acl-long.1878/) (stronger reasoning, weaker instruction following): abstract only, no
  numbers. Not used as evidence.
- 2510.11713 gives its accuracies in figures only, so none is quoted. A few rows of long.209's Table 1 were garbled in the text copy.
- 2601.23223 prints two different drops for the same row (87.60 in Table 3, 83.43 in Table 4). The two accuracies are quoted instead.
- The place of publication of LongWriter was not confirmed. "No study found" rests on at least five searches, not on a full review.

## Papers check (nothing was edited)

One sentence is true but one-sided, in two places: `docs/lab/paper/manuscript.md:338-339` and
`docs/lab/paper/technical-report.md:555-556`.

- Old: "But see Tam et al. (2024), where strict output formats lowered LLM accuracy on reasoning tasks."
- Proposed: "But see Tam et al. (2024), where strict output formats lowered LLM accuracy on reasoning tasks, mostly in smaller and
  older models. Later work finds little effect for GPT-4o in most settings (arXiv:2509.21791), or a gain when the reasoning comes before the
  answer (IJCNLP-AACL 2026, long.209)."

The new sources need register entries first. No other sentence on these four questions was found with a word search of both papers.

## Proposed ledger wording (not entered)

- **RP-657:** "Literature read. No study measures loss or repetition where a cut-off answer is continued; the step from high
  to maximum effort goes both ways on code tasks and is untested for songs." Still open: our seam damage test and a matched effort test.
- **RP-334:** "Draft-then-encode: usually recovers part of a format loss in small models at about double the tokens; little loss to
  recover in large recent models; untested for music." Its earlier "up to 24 points" was not checked here.

## Plan (written before any paper was opened)

**Questions.**

1. Seam: when a model continues an answer that was cut off, how often is text lost or repeated, and does quality drop?
2. Format: does a strict output format lower quality? Does free writing followed by a second encoding step help?
3. Length: does quality fall when a single output becomes very long?
4. Effort: does more thinking give better long creative or structured output?

**What counts.** Primary papers, read in the source (arXiv page text, ACL Anthology, publisher's open page). For each: the exact
number with its table or page, what was tested, the limits, and whether it is peer reviewed. A paper seen only as an abstract is
marked "abstract only" and carries no answer. Search summaries, blogs and forum posts are leads, never evidence. A product's own
documentation is reported as documentation, not as a study.

**Search.** Web search and arXiv, at least two different searches per question, and for each question one search aimed at studies
that say the opposite. Search words are general; nothing about this project is sent. Papers already in the register are marked.

**Rules for the answer.** Studies that disagree are shown side by side, with the reason if one can be seen. If nothing is found, the
answer is "no study found", not "no effect". What follows for our songs is kept apart from what the papers measured. No paper found
here tested our chart format, so every step to our songs is a guess to be tested, and is worded as one.
