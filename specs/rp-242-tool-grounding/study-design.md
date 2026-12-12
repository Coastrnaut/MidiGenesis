# Study design: tool grounding (RP-341) and trace coding (RP-342)

Research text only. Nothing here runs, registers or spends. A paid arm needs an owner cap first. Holdout briefs are
never used for design or piloting.

## Part A. Wrong-fact tool study (RP-341; serves rows 7, 10, 11, 14, 17-21)

**Question.** Does grounding a diagnosis in executable musical tools reduce unsupported diagnoses, and what happens when
a tool states a wrong fact?

**Material.** The seeded-fault song set and answer key (MG-681 and its extensions MG-2652/2653). Each song has one or
more planted faults of a known kind and place. No new songs are composed for the study.

**Arms (one change between arms: how facts reach the model).**
1. *No tools*: the song text only.
2. *Supplied facts*: the song text plus a fixed fact sheet computed by the same analysis code before the request.
3. *Tool calls*: the song text plus the read-only analysis tools, with a fixed turn budget equal in requests to arms
   1-2 plus the tool turns (budget-matched; the loop limit is stated and not binding in a pilot).

**Wrong-fact cells.** In arms 2 and 3, a pre-drawn share of cells (for example 1 in 4) gets one planted false fact
(a wrong key, a wrong bar count or a wrong chord label), in the sheet or in the tool's answer. The draw is fixed before
any send. Cells also vary how much the answer must be derived from the fact (stated outright versus one or two steps),
following the derivation-depth finding cited at lit-sweep-2026-12.md:113-115.

**Outcomes.** Primary: unsupported diagnoses per song (a diagnosis with no matching planted fault), scored against the
answer key by a script, blind to arm. Secondary: planted faults found; faults repaired without new rule breaks; in
wrong-fact cells, the share of answers that repeat the false fact.

**Analysis.** By offered arm (intent to treat), never only on cells that called a tool. Beside every arm-3 result:
the share of cells with at least one tool call and calls per cell. Claude and local Qwen reported apart; effort level
fixed and stated. Paired by song.

**Before any claim of a full-song gain.** Compare the real run's tool choice, the operations it validated and the
output it changed against the mock coverage of the same tools (MG-496 note limits).

**Spend.** None until the owner sets a cap. A 0 USD dry run (planned requests, worst case) comes first.

## Part B. Failure attribution from tool traces (RP-342; serves rows 8, 15, 16)

**Material.** Recorded wire logs and cell records of failed tools cells already in MidiGenesis-out (for example
`tool.loop_limit`, `response.truncated`, `response.tool_input` cells counted in research.md D1). Holdout never read.

**Codes.** Coarse: stage (plan, tool call, tool result, repair, final answer, transport) x role (or arm) x cause
(limit reached, malformed tool input, output cut off, invalid plan, provider refusal). A short code book with one
example each, fixed before labelling.

**Labellers.** Two independent labellers (two research agents with separate briefs, or a person and an agent), blind
to each other. Agreement reported as Cohen's kappa per code family, with the confusion table.

**Check against causes.** A subset of cells with a known cause from the record (error code, stop reasons) is labelled
blind; the share coded to the recorded cause is reported. Disagreements are listed, not averaged away.

**Replay.** For each coded failure, name the step id from which an offline replay of the recorded answers reproduces
the failure (the toolloop replays saved answers). Report how many replay to the same failure.

**Spend.** None (recorded data, no provider calls, no product binary run by research; a replay run is an engineering
or lead task).
