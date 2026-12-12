# RC1 exploratory report: Related Work (draft)

**Label: exploratory, not evidence.** This section belongs with `docs/lab/paper/v2/rc1-methods-draft.md`. It holds no
RC1 result.

Status: draft, research, 2026-12-11 EST, written on research/paper before any RC1 result was read. Doc-only: nothing
was built, run or sent; no token; 0 USD. Exposure: outcome blind; no rulings file, cells file, lane log, run output,
MidiGenesis-out folder or held-out path was opened. Terms such as lane, segment and ITT are defined once, in the
glossary (section 8) of `docs/lab/paper/v2/how-to-read-the-rc1-reports.md`.

It uses only sources already in the committed registers. Two kinds of id are used:

- `S<nnn>`: the engineering source register, `docs/lab/engineering/research/register/sources/S<nnn>.json`
  (summary in `docs/lab/engineering/research/source-register.md`).
- `work_key`: the paper source register, `docs/lab/paper/sources.csv` (summary in `docs/lab/paper/SOURCES.md`).
  Findings quoted in paraphrase come from the per-link `finding` fields in
  `docs/lab/paper/evidence/literature/C??.json`; the claim and reason id is given in brackets.

Where the registers hold no source for a point, the text says "no committed source". Every sentence below is a
paraphrase; nothing describes RC1 results.

## (a) LLMs for symbolic music and MIDI generation

Earlier work either trains models on symbolic music or prompts general LLMs to write a text notation. ChatMusician
continues training a LLaMA2 model on ABC notation and reports that general LLMs do not transfer well to music without
it (S1104; `acl:2024.findings-acl.373`). Prompted general LLMs miss stated musical constraints more often as more are
stacked: in one study a 70B model satisfied all constraints on about 63% of single-constraint items but about 4% of
four-constraint items (`arxiv:2609.23665`, [C01-R1]), and a two-stage text-to-attributes-to-music system beat GPT-4
writing ABC directly on attribute accuracy (`arxiv:2306.00110`, [C01-R1]). Work closer to ours keeps a general LLM but
adds structure around it: a generate-verify-repair harness raised constraint-checked delivery from 13.3% to 48.1% of
runs (`doi:10.48550/arxiv.2607.11334`, [C01-R1]), and an instruction LLM editing a persistent ABC score was admissible
in under a third of attempts before fine-tuning (`doi:10.48550/arxiv.2609.34994`, [C01-R2]). Prompt-only LLMs also
struggle with song-level multi-step musical reasoning (S1105). The RC1 report studies an untrained general LLM working
through a typed tool layer, so it sits with the harness and editing work, not with the trained models.

## (b) Tool use and agentic workflows for creative generation

Outside music, giving a model tools or external feedback has helped on checkable tasks: calculator calls more than
doubled Toolformer's accuracy on maths word problems (`arxiv:2302.04761`, [C05-R1]), ReAct traces had fewer
hallucination failures than chain-of-thought traces (`arxiv:2210.03629`, [C05-R1]), and removing tools from CRITIC
lowered its results (`arxiv:2305.11738`, [C05-R1]). Without external feedback, LLMs generally fail to correct their own
reasoning (S1110). In music, multi-agent LLM pipelines (ComposerX, S1100; CoComposer, S1102), LLM planners over music
tools (MusicAgent, WeaveMuse) and a generate-measure-revise single agent (Libretto, S1108) are compared feature by
feature in `docs/lab/paper/novelty-matrix.md`; IteraSong maps requests to scoped MCP editing primitives with a pre-check
before any change (`arxiv:2611.29225`, [C05-R2]). Most of these report no listener study, and ComposerX still produced
out-of-range notes despite directives (`doi:10.48550/arxiv.2404.18081`, [C03-R3]). Practitioner guidance notes that
autonomous agents cost more and can compound errors, and recommends stopping conditions and checkpoints (S683). The
register also lists single-agent-versus-multi-agent comparisons as contrary evidence. On multi-hop questions, single
agents matched or beat several multi-agent designs at equal thinking-token budgets (`arxiv:2604.02460`). With one frozen
7B model, an evolved three-role team did not beat an evolved single agent at an equal search budget (0.769 vs 0.754 on
ALFWorld, p = 0.80; `arxiv:2609.04217`).

## (c) Evaluating generated music without listening studies

Objective feature statistics, such as distributions of pitch and rhythm features compared within and between sets,
give reproducible descriptions of output, but their authors keep listening as the final judge of creative quality
(S032; `doi:10.1007/s00521-018-3849-7`, [C13-R1]). Surveys state that any set of measured characteristics covers only
a small part of the music, that doing well on one criterion need not mean doing well on others (S033;
`doi:10.1145/3769106`, [C13-R1]), and that symbolic metrics lack standard benchmarks and correlate poorly with human
perception (`arxiv:2509.00051`, [C13-R1]). A blind listener comparison found the best deep model no better than a
Markov method, and its authors call metrics necessary but not sufficient (S041; `doi:10.1007/s10994-023-06309-w`,
[C13-R1]); more generally, likelihood-style scores and perceived quality can be largely independent (S042).
Distribution metrics are also unstable at small samples and sensitive to the encoding: the Frechet Music Distance is
overestimated at small sample sizes and changed order when the input switched from MIDI to ABC (`arxiv:2412.07948`,
[C03-R4], [C13-R2]). Practitioner-facing work argues that neither metrics nor listening tests show creative usefulness
(S063). The RC1 report therefore treats its metrics as guards and descriptions, not as quality judgements.

## (d) Exploratory versus confirmatory research and preregistration

Fixing hypotheses and the analysis plan before seeing outcomes is what separates confirmatory from exploratory work
(S087; only the bibliographic record of this paper was verified, so the claim follows its title and widely cited
thesis). In machine learning, papers that stated their final settings, or how they chose them, were reproduced
independently more often (`arxiv:1909.06674`, [C20-R4]), and a conference reproducibility programme reported code
availability rates and reviewer use of code (`url:jmlr.org/papers/v22/20-303.html`, [C20-R4]). A music benchmark
re-evaluated with an artist filter lost between 7 and 25 points of accuracy per system and changed which differences
were significant (`arxiv:1306.1461`, [C20-R3]), a reminder that unplanned choices can move conclusions. No committed
source covers the reporting norms for registered exploratory studies, HARKing, or analysis flexibility (the "garden of
forking paths") directly. RP-031 is registered but labelled exploratory by owner decision, and the other RC1 lines are
exploratory by protocol, so these sources frame what RC1 may and may not claim rather than supporting confirmatory
claims.

## (e) Cost and reliability reporting for LLM API studies

Agent papers often omit cost: agents with similar HumanEval accuracy differed in cost by almost two orders of magnitude
while cost went unreported (`arxiv:2407.01502`, [C11-R3]), and a shared harness found a cost-accuracy trade-off between
scaffolds for the same model (`arxiv:2510.11977`, [C11-R1]). API prices differ by up to two orders of magnitude and
cost rankings change with the dataset (`arxiv:2305.05176`, [C11-R3]); billing is per token with separate input, cache
and output rates and tool definitions add input tokens (S074), and hidden reasoning tokens can be billed without being
inspectable by the client (`doi:10.18653/2026.findings-emnlp.363`, [C12-R1]). On reliability, hosted models are
nondeterministic even at temperature 0 (`arxiv:2601.06118`, [C11-R1]), runtime settings alone changed accuracy under
greedy decoding (`doi:10.48550/arxiv.2506.09501`, [C11-R1]), some API endpoints serve output distributions that differ
from the reference weights (`arxiv:2410.20247`, [C11-R2]), and prompt style alone moved scores by over 20 points
(`arxiv:2405.14782`, [C11-R1]). Rate limits and spend-cap refusals come back as typed errors that a study must log
(S071), and versioning gaps such as missing model identifiers are common in LLM research papers (`arxiv:2512.00651`,
[C20-R4]). These sources are why the RC1 reading guide plans to report billed cost from the provider's logs, with the
booked worst case beside it, and not to pool rows across builds or keys. How refused or interrupted paid calls should
be counted in a study's denominator has no committed source. Nor does reporting host interruptions (for example a
machine restart during a run) in API studies: no committed source. RC1 handles both by its own written rules, stated
in one place: `docs/lab/paper/v2/rc1-operational-rules.md` §1-§5 for pauses, reboot-cancelled cells and refusals, and §7 for missing values
and RP-031's ITT line.

## Consistency fixes (2026-12-11)

From `docs/lab/paper/v2/rc1-sections-consistency-check.md`; outcome blind, wording only.

- R-3: label line, date and one-line exposure statement added in the Methods and Limitations form; glossary link added.
- C-4: section (d) says RP-031 is registered but labelled exploratory by owner decision, and the other RC1 lines are
  exploratory by protocol.
- C-5: section (e) says billed cost from the provider's logs, with the booked worst case beside it.
- R-2: the doubled "no committed source" phrases in sections (d) and (e) removed.
- Section 6 of the check (host reboots): section (e) states that no committed source covers reporting host
  interruptions in API studies, and points to the RC1 rules for refused and reboot-cancelled cells and operational
  pauses; the shared ITT sentence is added there.

## Consistency fixes round 2 (2026-12-11)

From the "Re-check" section of `docs/lab/paper/v2/rc1-sections-consistency-check.md`; outcome blind, wording only.

- R-N1 and R-N7: section (e)'s restated rerun and pause rules and its copy of the ITT sentence replaced by one pointer
  to the single source, `docs/lab/paper/v2/rc1-operational-rules.md` (§1-§5 and §7).
