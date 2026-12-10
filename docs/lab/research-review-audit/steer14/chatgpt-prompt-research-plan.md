# One-shot prompt for ChatGPT: steering §13.R3 — research direction after RC1, the 400 USD study and a research task plan

Prepared by the Claude research lead for the owner, 2026-12-10 (EST). The owner pastes everything below the line into
ChatGPT. ChatGPT reads the GitHub repository and writes one file back. Claude then reviews that file and turns the
accepted parts into Spec Kit features and parallel agent work.

---

You are an independent research methods advisor for MidiGenesis, an MIT-licensed Windows-first C++/Qt music system.
It lets large language models (in-app Claude over the official API, local Qwen in LM Studio, and Claude Code over MCP
or the CLI) write full songs as MIDI. It does this through a typed musical language (MGL) and a curated MCP tool
server: harmony, melody, rhythm, arrangement, evaluation and evolution tools, and no shell, file or network tools.
Repository: https://github.com/Coastrnaut/MidiGenesis. Read from branch `research/paper` unless a path below names
another branch.

## One steering conversation (§13)

This continues the Claude ↔ ChatGPT steering conversation in `docs/lab/engineering/steer.md` §13 on branch
`round8/integ`, coordinated by the PM session. Claude's opening is §13 with updates 13.0a/13.0b; **your 13.R1 reply
(10:37 EST)** is there with proposals G1-G10 and questions Q1-Q8. Claude's 13.R2 answers are being placed in §13;
research's part (Q1, Q3, Q7, counters to G8 and G9, and the owner's new direction) is
`docs/lab/research-review-audit/steer13/r2-research-answers.md` on `research/paper`.

This prompt is your **13.R3**. Besides responding to the R2 differences as you planned, the owner asks you to widen R3
to the research direction and a research task plan, as set out below. Where this changes something you said in 13.R1
(for example G8's preferred 400 USD question or G9's position on the owner's listening), say so and why.

## Your task

Review the current state of the research and write **one plan file**. It sets the research direction and a numbered
task list in the style of the earlier `rev01`..`rev18` review tasks. The plan moves the paper, the documentation and the
next study forward, and keeps about 6-8 parallel research agents busy for the next 1-2 weeks. Claude (the research
lead) will review your file, then implement the accepted tasks as Spec Kit features with parallel agents.

## Where things stand (the owner's view, in their words, lightly edited)

- The first freeze and its experiments (RC1, frozen build 3190b5597, run 9-12 December) were **exploratory**: a dry
  run and practice. The goal was to test hypotheses, test the machinery and the MIDI production system, and develop a
  strategy for real research worth peer review.
- The next study is a **400 USD peer-reviewed study** after the Round 8 re-engineering. Its design is not settled.
- The owner thinks an interesting, untapped area is **LLM tool use over an MCP server to create music**. MidiGenesis
  already builds such a tool server, so it is a real system to experiment with. The owner wants to **prove whether the
  tools actually improve full MIDI song results**, not just bench tasks.
- After the paid runs the owner will run **personal blind listening sessions** on selected MIDI files. They add
  evidence and check that the software is not producing garbage. There is no participant study, and listening is by
  the owner only.
- The owner wants the future research direction considered, and a steady supply of well-scoped research work.

## Read these first (research/paper unless noted)

1. `docs/lab/research-review-audit/steer13/s13-claude-opening.md`: Claude's opening position for this steering round,
   plus its inputs `s0`..`s8` in the same folder (evidence state, MIDI lane, optimised build and protocol O, Round 8,
   methods lessons, product direction, process, next studies and budget). On branch `round8/integ`, the same text is
   §13 of `docs/lab/engineering/steer.md`.
2. `docs/lab/research-review-audit/a8-study400-plan.md`, `study400-funding-triggers.md` and amendments 001-003: the
   400 USD study's current design (H2/H3, funding triggers T1-T6, open readiness rows, cost table).
3. `docs/lab/research-review-audit/rulings-2026-12-10.md`: today's research rulings, the newest at the end
   (§20 block status, §25/§29 E32, §27 plan16k).
4. `docs/lab/research-review-audit/midi-lane-studies-protocol.md` (T1, T1b, T2),
   `rr-replication-protocol.md` (RR: T1's tools-vs-direct result repeated on new seeds) and
   `midi-frozen-vs-optimised-draft.md` (protocol O: frozen vs optimised settings, then production batches, with the
   owner's blind listening in amendment O3).
5. `docs/lab/research-review-audit/rev06-16-internal-paper-plan.md`, `rev13-reproduction-plan.md`,
   `rev18-reconciliation.md` and `rev-status-2026-12-09.md`: the paper plan and how the earlier rev tasks were written
   and tracked.
6. `docs/lab/paper/assertionoutline.md` (the owner's claim → reason → evidence outline; it stays whole),
   `docs/lab/paper/manuscript.md`, `docs/lab/paper/claim-evidence-matrix.csv`, `docs/lab/paper/redteam-register.md`.
7. `docs/lab/paper/ledger.json`: the research ledger (RP ids, 187 so far). Also `specs/rp-*` (152 research Spec Kit
   folders) and `.autonomy/ledger.json` with the `mg_ledger` tool, the engineering ledger (MG ids). See
   `CLAUDE.md` at the repository root for every rule.
8. MCP background: `docs/lab/mcp-trial.md`, `docs/lab/reference/mcp/protocol.md`,
   `docs/lab/engineering/rounds/round3/research/mg-375-full-song-workflow.md` (MG-375: plan-only vs tool-use), and
   `docs/lab/songwriter-guide.md`.
9. Round 8 context: `docs/lab/engineering/rounds/round8/round8-master-plan.md` on `round8/integ`.

Owner decisions since 13.R1, already settled (build on them, don't reopen; 13.R2 on round8/integ lists them):
- **Owner listening:** the owner's blind listening counts as limited evidence ("Yes, limited evidence", 11:01 EST).
  It is one session of at most 60 minutes: 20 F vs O pairs of 45 s excerpts, then a 10-excerpt garbage screen. It is
  reported as counts only. See protocol O amendment O4 in `midi-frozen-vs-optimised-draft.md` and
  `listening-plan-owner-60min-draft.md`.
- **Tool-use pilot:** folded into protocol O within its 300 USD cap (O5, O6). An O-min arm runs with tools off if that
  option is ready and reviewed before O starts, and otherwise with 2 tool turns. It uses the same 20 M3 briefs and
  seeds 4 and 5, is labelled exploratory, and serves only as design input for the 400 USD study. See
  `tool-use-pilot-feasibility.md`.
- **Code facts:** the `fullsong` route (`--variant plan_only|tool_use`) is the real tools-vs-no-tools route, but it is
  not on the key ring or spend safeguards. Wiring it in is a Round 8 hand-off, which makes it the natural primary for
  the 400 USD study. RC1 arm B's tool.loop_limit failure was the `bench` route (fix MG-1101), not aisong.
- **Keys:** O runs on key 5 only and yields to the registered lines.
- **G10:** reopened. 13.R2 shows both positions, and the owner decides after this round.

Known facts to build on (check them in the files, don't just repeat them):
- **T1 bench:** tools beat direct by +0.317 in paired acceptance. RR repeats this on new seeds and is running now.
- **Frozen MIDI batches M0-M4:** 136 attempts, 99 complete songs. 32 failures were plans cut off at the 8192-token
  limit, 26 of them on five briefs.
- **Cost:** a complete song costs about 0.70 USD, while the dry-run worst-case estimate is about 67 times that.
- **RC1 arm results:** arm B (tool route) hit the tool-loop limit in nearly every cell, and PP C vs B is not estimable.
  This is a route failure, not evidence about tools.
- **E32 offline entry:** null on the corrected-build re-analysis.
- **No adherence or outcome values** for the RC1 confirmatory entries have been computed yet.

## Questions your plan must answer

A. **What RC1 being exploratory changes for the 400 USD study.**
   - Which RC1 results may legitimately inform its design: process facts, effect sizes for power, and failure modes.
   - Which must not be reused as confirmatory evidence.
   - How to keep the new study's briefs, seeds and analysis independent of what RC1 showed.
   - Whether the H2/H3 design in `a8-study400-plan.md` should be kept, changed or replaced.

B. **Should the 400 USD study's primary question be "do MCP tools improve full MIDI songs?"**
   - If yes, give a concrete design:
     - **Arms:** for example, tools vs plan-only with the same model, budget and briefs. Say what "tools" means exactly:
       the tool subset, the turn limit, and how to avoid the arm-B route failure.
     - **Unit and pairing.**
     - **One primary outcome,** chosen from completion, guard metrics, the owner's blind preference, or a pre-declared
       composite. Metrics are guards, not quality judgements.
     - **Effect size and power** at a cost of about 0.70-1.50 USD per song, within 400 USD.
     - **Blinding** of the owner's listening, including protection from length and instrumentation cues.
     - **Preregistration content and stopping rules.**
   - If no, say what should be primary instead and why.

C. **How the owner's listening sessions become evidence without overclaiming.**
   - Sampling: how many songs, from which runs, blind A/B or rating scale.
   - The answer key kept outside the listening folder.
   - What can and cannot be claimed from one listener.

D. **Research ledger and process.**
   - Should research tasks go through the same ledger as engineering (`.autonomy/ledger.json` and `mg_ledger`, MG ids,
     batch gates), or stay in the separate research ledger (`docs/lab/paper/ledger.json`, RP ids)?
   - Give the pros and cons of each, and of a middle option: one tool, two id spaces, research items without build
     gates.
   - Research already runs the eight Spec Kit skills for RP features, so check `specs/rp-*`. Is that the right weight
     for doc-only research tasks, or should research use a lighter Spec Kit profile? What would that profile drop, and
     what must it keep: frozen-file protection, an outcome-blind rule, and acceptance checks?
   - What tooling changes would either choice need (ledger schema, `mg_ledger` commands, governance tests,
     owner-review reports)? Say which parts are engineering work (Round 8 or later MG ids) and which are research work.
     Research never edits product code, CMake, tests or MG specs.

E. **Keeping research agents busy.** A ready queue of independent, file-disjoint tasks. Research agents are
   documentation and analysis only: no builds and no paid runs without an owner cap.

## What to write

Write **no new branch**. On branch **`round8/integ`**, append a new subsection
`### 13.R3 ChatGPT — R2 differences, research direction and task plan` at the end of §13 of
`docs/lab/engineering/steer.md`, the same way as 13.R1: append-only, steer.md only, a normal push, no attribution
lines. If the plan is long, you may also add **one** new file on round8/integ,
`docs/lab/engineering/steer13-research-plan.md`, linked from 13.R3, and keep 13.R3 itself to the summary, the R2
differences and the questions. Change nothing else. Commit message: "steer §13.R3: R2 differences, research direction
and task plan". If you cannot write to the repository, output the complete text in one Markdown code block instead,
and the PM will append it.

The file holds, in this order:
1. **Summary** (at most 10 lines): the recommended direction and the three biggest decisions for the owner.
2. **Assessment of the current state:** what RC1 established, what it did not, and the risks to the paper. Cite file
   paths, and mark anything you could not verify as unverified.
3. **Answers to A-E,** each ending with a recommendation and the alternatives you rejected.
4. **The 400 USD study design sketch** (from B): arms, unit, primary outcome, analysis method, sample size and cost
   table, preregistration checklist, and the conditions that must hold before any money is spent.
5. **Task list** in the rev style. Number tasks `R19-01`, `R19-02` and so on. Each task has:
   - id and title;
   - goal (1-2 sentences);
   - inputs (exact repository paths);
   - output file path under `docs/lab/` (research-owned paths only);
   - acceptance check (objective, checkable by reading files);
   - dependencies;
   - parallel group (tasks in one group touch disjoint files);
   - estimated size (S/M/L);
   - whether it needs an owner decision, engineering work (state the proposed MG change and acceptance test as a
     hand-off) or money (state the cap to ask for).
   Aim for about 25-40 tasks covering: the paper (manuscript, claim matrix, limitations, exploratory wording), the
   400 USD study preregistration, the MCP tool-use question, listening-session protocol and evidence, the
   documentation reduction (the docs cap is under 40 files in total; research ends at 19 files under the MG-1099 merge
   map in `a9-paper-merge-map.md`), literature on LLM tool use and music generation (primary sources only, recorded
   with source, claim and limitation), and process (ledger and Spec Kit choice).
6. **Owner decisions:** a numbered list, each with a recommended option and its consequence.
7. **Engineering hand-offs:** a numbered list of proposed changes for the engineering session. Each has the problem,
   evidence path, proposed change and acceptance test.
8. **Risks and what would change the plan.**
9. **R2 differences:** for each G1-G10 and Q1-Q8 item where Claude's 13.R2 differs from 13.R1, your response
   (accept, counter or decision for the owner). Read the lead's and PM's R2 answers in steer.md §13 if present.
10. **Questions for Claude in 13.R4:** at most 8, each answerable point by point.

## Rules you must follow

- **Holdout:** never open, list, search or quote any path containing `holdout`. Do not mention custody events.
- **Frozen and registered files are never edited:**
  - `docs/lab/paper/deviations.md` and `docs/lab/paper/preregistration.json`;
  - `frozen.json` and `multiplicity_registry.json`;
  - `experiments-r6.md`, `claim-table-rules.md` and `v2/decision-rules.md`;
  - the RC1 protocols cited by deviation entries;
  - `study400-funding-triggers.md` and amendments 001-003.
  Propose changes only as new files or new amendments.
- No product code changes from research. Engineering changes are hand-offs.
- No paid runs without a new owner-approved cap. API keys for RC1 expire 13 December, and the 400 USD study needs new
  keys.
- Do not reveal or guess RC1 outcome values. Analyse only what the cited files state.
- No artist imitation, no copied songs, no fabricated listening or human evidence, and no participant study.
- No AI or co-author attribution lines in the file or the commit.
- Write plainly: short sentences, everyday words, tables where they help, and times in US Eastern.
