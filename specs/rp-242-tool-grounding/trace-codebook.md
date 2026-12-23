# RP-342 trace code book (fixed 2026-12-12 before any label was written)

**Units.** Every failed tools-arm cell (claude-tools, local-llm-tools) in the distinct recorded bench folders listed
in research.md §D1. Copies (`*-seg1-copy`, `P3-34-r2`, `evidence/` mirrors) are skipped. Holdout is never read.
`rp031/stage2/b5-ab` has no answer checkpoint; its cells not already in stage 1 are coded from the cell record only.

**Trace read.** Per cell, the saved provider answers in the folder's `checkpoint.jsonl` (key `arm|prompt|seed#n`): for
each request, the stop reason, the tools called (`mgl_check`, `mgl_engines`), and the `mgl_check` draft text. Tool
results are not saved, so a changed draft between two checks is read as "the model was fixing".

**Stage** (where the cell stopped): `tool-loop` (the loop ended without a final answer), `final-answer` (a final answer
was given but refused), `tool-input` (a tool call had invalid input), `output` (the answer was cut off at the output
limit), `transport`.

**Role.** The bench has no roles. The role field is the arm (`claude-tools` or `local-llm-tools`).

**Cause** (one per cell, first match wins):
- `C5 bad-tool-input`: the error is `response.tool_input` or `tool.too_many_calls`.
- `C6 cut-off`: the error is `response.truncated`.
- `C1 explore-only`: the loop ended at the limit with no `mgl_check` call.
- `C4 check-once`: exactly one `mgl_check` call, then the limit.
- `C3 check-repeat`: two or more checks, and the last draft equals an earlier draft.
- `C2 check-fix`: two or more checks with changing drafts, then the limit.
- `C7 other`: anything else (cost stop, provider error).

**Causing step** (the request a replay should start from): `C1`: request 1. `C2`, `C3`, `C4`: the first request after
the first `mgl_check` call, where the model could have answered and called a tool again. `C5`, `C6`, `C7`: the request
that carried the error. A replay of the saved answers from that step reproduces the failure, because the tool loop
replays saved answers (src/ai/toolloop.cpp:75-79).

**Labellers.** Labeller A applies these rules by script to every unit. Labeller B is the same research agent reading a
fixed sample of 24 traces by hand (the first two failed tools cells by cell order in each of 12 folders), with A's
labels hidden. B is **not independent** of A: one agent wrote the code book and both labels. So the agreement
below is a consistency check of the code book only. It does not meet RP-342's two-labeller acceptance.

**Check against causes.** Each code family must agree with the recorded error code: C5 with `response.tool_input` or
`tool.too_many_calls`, C6 with `response.truncated`, C1-C4 with `tool.loop_limit`. Disagreements are listed.

## Addition, 2026-12-22 (after all labels; no label changed)

If the only check was made on the last allowed request, the causing step is that request.
