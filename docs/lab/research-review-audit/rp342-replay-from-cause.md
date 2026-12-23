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

## Results so far (20:25; not finished, the older-build check is still open)

**Script changes after the first start.** Two fixes, made before any count was read: a run that ends earlier than the record
is now kept as a result instead of stopping the script, and controls with a repair may use more answers than one loop
allows. The planted cases passed again after the first fix. Script used: sha256 `51a7280b4a5686fdbb37d4fe326082ccd2d9918e38d51f7bc7d27255427b6db1`.
Counting script `count.py`: `9df531a4f32d75d8626aaaaffe62b2cccfbc3bb1c526098b793ad54ed8e85345`.

2,346 replays, run twice, no difference. No request reached a provider.

- R: the recorded failure came back in 304 of 304 cells. W: it stayed in 282 of 282.
- C2 at limit 6: the correction at the named step cured 2 of 72 cells (0.3% to 9.7%). In 16 more a later step cured it, in 36
  only the last request held an accepted draft, in 18 no draft was ever accepted.
- C2 at limit 2: 0 of 14 at the named step; 8 had an accepted draft on the last request, 6 had none.
- C4 at limit 2: the one draft was accepted in 12 of 136 cells (4.6% to 14.9%) and refused in 124.
- N: with limit L the added step was never asked for (136 of 136 same); with limit L+1, 12 of 136 were cured.
- Controls: all 494 recorded good ends are still good. Of 115 recorded compiler refusals, 112 are still refused and 3 are now
  accepted, because instrument names were added after the runs. So "gone" can be slightly too high.
