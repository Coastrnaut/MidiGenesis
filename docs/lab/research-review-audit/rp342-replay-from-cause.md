# RP-342: repeat a failed task from the step that caused it

Group R34, 22 December 2026, times in EST. Exploratory. No model call, no provider contact, nothing was listened to.

## Plan (written and committed before the first replay)

**Question.** The code book (`specs/rp-242-tool-grounding/trace-codebook.md`) names one causing step for each failed
tool-loop cell. If that step alone is corrected and the recorded run is repeated from there, does the failure go away?
If a different step is corrected, does it stay?

**Inputs.** The 334 coded cells in `docs/lab/paper/findings/RP-242-trace-labels.tsv`, and the saved answers of the same
cells (`checkpoint.jsonl` of each run folder in MidiGenesis-out, read only). 30 cells have no saved answers and are left
out, so 304 cells can be repeated. All 304 are used, not a sample. No folder with a closed name is read.

**Program.** `mg_real_run.exe` from `build-proto-c1605ffea8`, copied and checked against SHA256SUMS. Its `bench` command
repeats the recorded tool loop: it serves saved answers from a checkpoint file and runs the real plan checker again.
It is started with `--mock yes`, so a request without a saved answer goes to a built-in scripted stand-in, never to a
model. The number of stand-in calls is read after each run.

**What a step is.** One request to the model and its answer, numbered from 1. L is the number of requests the loop allows.

**Changes from the older design (`study-design.md`, part B), made before any result.**
1. The saved answers belong to requests of an older build. The program refuses an answer whose request differs (request
   hash). So each checkpoint is rebuilt: the request hashes of today's build are learned step by step, and the saved
   answers are filed under them. The answers themselves are unchanged.
2. Claude cells are repeated under the local arm name (`local-llm-tools`). The loop, tools, prompt text, seed and limits
   are the same code; only the label and the model name differ. This keeps every cloud path of the program unused.
3. Tool results were never saved. They are computed again by today's checker. Control: cells of the same folders that
   ended well, and direct cells with a recorded compiler error, are repeated too. Their result must equal the record.

**Corrections.** Without a model a correction must be mechanical. "Draft" is the plan text the model sent to `mgl_check`.

| Name | What is changed | For |
|---|---|---|
| R | nothing | all cells: does the recorded failure come back? |
| A at step k | the answer at k becomes a final answer with the last draft checked before k | every k after the first check |
| B at step k | the answer at k, which was a check, becomes a final answer with its own draft | every k that holds a check |
| N | an extra final answer with the last draft is added as step L+1, once with limit L and once with limit L+1 | check-once cells |
| D at step k | the answer at k becomes a final answer with a donor plan: an accepted plan for the same request from another recorded cell | cells with no draft at the named step |
| W | a step that is not the named one is changed, and the loop goes on: the roles of one engine lookup become "pad" | all cells with such a lookup |

**Outcomes.** gone (the cell ends `ok`), same (the recorded error code), refused (the compiler refuses the answer:
`bench.real.invalid_plan`), other. Repairs are set to 0 for A, B, D and N: a repair needs a model, so "refused" means
"not cured by this step alone".

**Reading.** For a cell stopped by the limit (C2, C3, C4) the named step is *supported* if R brings the failure back, the
correction at the named step makes it go away, and W leaves it. It is *not supported* if the correction at the named step
does not cure it. Then the first step k at which A cures it, if any, is reported as the step the replay points to.
D cannot tell steps apart: a good final answer ends the loop at any step. D cells are counted apart and never as support.

**Known by construction, so not a finding.** A at the first step after a check and B at that check submit the same text.
W must leave a limit failure as it is, because the later saved answers do not react to the change. A replay of saved
answers cannot show what the model would have done after a correction.

**Planted cases (made-up input).** A good draft checked twice at limit 2 must fail by limit under R and end `ok` under A; a
broken draft must be refused; a wrong request hash must be reported as a refused replay, not as a result.

**The open case.** One check, made on the last allowed request: the code book says "the first request after the first
`mgl_check` call", and that request was never sent. It is settled from the code book's own sentences, and N shows what a
replay can do at each of the two candidate steps. The recorded agreement of the two coders (16 of 22) is not rewritten.

**Counts.** Per cause and limit, with exact 95% intervals by cell. Cells share briefs, so the intervals are too narrow
for new briefs; the number of different briefs is given. Everything is run twice and compared.

**Script.** `C:/GIT/MidiGenesis-tmp/research-r/runs-34/replay.py`, sha256 `707dbf0d08a751da710d65e61666a9c33efd620518474aa52a82e04412c4299d`. The planted cases came out as planned (6 of 6,
and the wrong hash stopped the run). `mg_real_run.exe` needs `Qt6Multimedia.dll`, which the drop does not hold; it was
started with the installed Qt 6.11.1 on the path.

**Script changes after the first start.** Two fixes, made before any count was read (one changed control cell had been seen).
A run that ends earlier than the record is now kept as a result instead of stopping the script. Controls with a repair may
use more answers than one loop allows. The planted cases passed again after the first fix and were not repeated after the
second. Script used: sha256 `51a7280b4a5686fdbb37d4fe326082ccd2d9918e38d51f7bc7d27255427b6db1`. Counts: `count.py` `9df531a4...`,
written before any count was seen; `classes.py` `bb26be20...`, written afterwards.

## Results (22 December, 21:10)

**Answer.** Every recorded failure can be repeated offline, which says nothing about the checker (`checks-that-cannot-fail-2.md`, G1). But the step named by the code book is mostly not a step whose
correction cures the task. For the 222 cells that checked a draft and then ran into the limit, it cured 14 (6.3%, 3.5% to
10.4%), or 28 (12.6%, 8.5% to 17.7%) when the draft that the model sent at that same step may also be the answer (see "Two
counts"). The usual reason is that no draft was acceptable yet at that step.

2,346 replays, run twice, no difference. No request went to a provider, and none went to the stand-in in a counted run.

| Cause, limit | Cells (briefs) | R: failure back | W: failure stays | Correction at the named step cures |
|---|---|---|---|---|
| C1 explore only, 2 | 46 (11) | 46 | 46 of 46 | cannot be tested (no draft); donor plan: 44 of 46 |
| C2 check and fix, 2 | 14 (4) | 14 | no such step | 0 of 14 (0% to 23.2%) |
| C2 check and fix, 6 | 72 (23) | 72 | 72 of 72 | 2 of 72 (0.3% to 9.7%) |
| C4 check once, 2 | 136 (28) | 136 | 135 of 135 | 12 of 136 (4.6% to 14.9%) |
| C5 bad tool input, 6 | 3 (3) | 3 | 3 of 3 | cannot be tested (the input was not saved); donor plan: 3 of 3 |
| C6 cut off, 6 and 12 | 32 (19) | 32 | 25 of 25 | own earlier draft: 1 of 2; donor plan: 30 of 30 |
| C7 cost stop, 6 | 1 (1) | 1 | 1 of 1 | 0 of 1 |

R: 304 of 304; this had to be so. W: 282 of 282; for limit stops this had to be so (see the plan).
A donor plan cures at the other steps just as often (84 of 86), so these cells say nothing about which step is the cause.

**Two counts at the named step (added by the lead at 21:15, from the same `done.jsonl` files).** The plan has two corrections. The
table uses A (the last draft checked *before* the step) for C2 and B (the draft sent *at* the step) for check-once cells,
which have no earlier draft. With A or B allowed in every cell, 28 of 222 are cured: C2 at limit 2, 8 of 14; C2 at limit 6, 8 of
72 (2 by A, 6 by B); C4, 12 of 136. The 17 December build gives 26. "Mostly not cured" holds under both counts, but C2
at limit 2 does not: there the draft sent at the named step was good in 8 of 14 cells.

**What stopped the 222 cells (not planned, read from corrections A and B).**

| Class | Today's build | Build of 17 December |
|---|---|---|
| no draft was ever accepted | 148 (66.7%, 60.0% to 72.8%) | 149 |
| the first accepted draft was sent on the last request | 56 (25.2%, 19.7% to 31.5%) | 58 |
| an accepted draft was there earlier, and the model went on | 18 (8.1%, 4.9% to 12.5%) | 15 |

Only the last class fits the picture of a model that could have answered and did not. All 18 are C2 cells at limit 6. In
the second class one more request would have been enough. In the first class it would not: with limit 3, 12 of 136
check-once cells were cured (N), and 124 were refused.

**Controls.** All 494 recorded good ends are still accepted. Of 115 recorded compiler refusals 112 are still refused; 3 are
accepted now, because instrument names such as `acoustic_bass` were added on 18 December (MG-3712).

**Older build (not planned).** R, A, B and the controls were repeated with `build-proto-ba0571849` of 17 December, the
oldest drop and older than that change (1,627 replays, run twice, no difference). There all 115 refusals and all 494
good ends agree with the record. 3 of the 222 cells change class; the named step cures the same number of cells. So the
finding does not rest on the newer checker. The build that made the recorded runs was not used.

**Why drafts were refused (first error, not planned).** C4, 124 drafts: 55 unexpected token, 29 unknown reference, 20
unknown instrument, 7 unknown parameter, 13 other. C2, 246 drafts: 87 unknown reference, 52 unexpected token, 52 engine
refused, 34 unknown instrument, 21 other.

**The benchmark checker is stricter than normal use.** It turns the engine fallback off on purpose (MG-636,
`comparative_benchmark.cpp:350`). One recorded P004 plan was accepted at seed 2 and refused by the benchmark at seeds 31 and
58; `midigenesis mgl compile donor-P004.mgl --seed 31 --out donor.mid` writes the song with the warning
`mgl.compile.engine_fallback`. That warning came at 16 of 60 seeds. So 56 refused drafts above, whose first error is an
engine refusal, might pass in normal use. This is by design, not a fault.

## The open case, settled (ruling of group R34)

**Case.** Exactly one check, made on the last allowed request (135 cells, all at limit 2). **Ruling: the causing step is the
check's own request (step L).** Reasons, from the code book:
1. It defines the causing step as "the request a replay should start from". Request L+1 was never sent, so nothing is saved
   there and no replay can start there. With limit L the added step was never reached (136 of 136).
2. It says a replay from the step "reproduces the failure". From step L it does (136 of 136).
3. For errors tied to one request (C5 to C7) it names "the request that carried the error". For the limit that is request L.

Its words "the first request after the first `mgl_check` call" point to L+1, so the second coder read them correctly. The
gap was in the text. The recorded agreement stays 16 of 22; it is not recounted after a rule change.

**Proposed code-book sentence:** "If the only check was made on the last allowed request, the causing step is that request."

**The ruling says where to start, not that the step is the cause.** For later work, code limit failures by the three
classes above, using the checker's verdict on each draft. The step is then: the request after the first accepted draft
(went on), the last request (too late), or the first refused draft (never accepted; no mechanical correction exists).

## Sentences this changes (not edited)

- `docs/lab/paper/technical-report.md:186-188`, "334 failed tool-loop cells were coded, and a second coder agreed on the cause in
  22 of 22 codable sample cells and on the causing step in 16 of 22". True. Proposed addition: "All 304 cells with saved
  answers failed again when repeated offline. Of the 222 cells that checked a draft and then hit the limit, answering at the coded
  step with an earlier or the current draft cured 28 (14 under the narrower planned correction); in 148 the checker accepted no draft." (applied)
- `docs/lab/paper/rules/RP-723-rules.md`, rule 16 of RP-242: "No failed task was replayed from its causing step." No longer
  true. Proposed: "All 304 cells with saved answers were replayed (rp342-replay-from-cause.md)."
- `specs/rp-242-tool-grounding/research.md`, D6, "The limit decides the failure" (limit 2): too strong. In 130 of the 150
  limit-2 cells with a check, no draft was acceptable either.
- `manuscript.md`: no sentence on these cells was found.

## Not checked

- What a model would have done after a correction. "Not cured" means not cured by that change alone; a repair was not tried.
- The 30 cells without saved answers, and the tool results the models really saw (never saved).
- C1, C5 and C6 by step; the lost content is not in the record.
- Why 38 controls give another MIDI from the same plan today (9 with the December 17 build).
- Whether the 56 engine-refused drafts have further errors. Quality of any song.
- Intervals treat cells as independent; the 222 cells come from at most 30 briefs, so they are too narrow for new briefs.
- `mg_real_run.exe` in `build-proto-c1605ffea8/bin` needs `Qt6Multimedia.dll`, which is not in the drop: it stops with exit code
  0xC0000135 unless Qt is on the path.
