# Research: MG-1215

- Decision: one run = one backend; `--backend` default `api`. Rationale: lanes start one cell per invocation (o-run.sh);
  Q4 switches happen between invocations (group D). Alternative: per-window backend, rejected (pooling risk, Q5).
- Decision: single-turn requests through the factory's `experiment_cli` entry (MG-1208) with an inner CLI wire guard.
  Rationale: the chain keeps privacy, budget (cost 0) and checkpoint replay identical to the API path. Alternative: call
  the provider directly, rejected (loses the shared layers and the checkpoint).
- Decision: tool loops through group B's `makeCliToolLoopRunner`, bridge `<this exe> tool-bridge --pipe NAME`; the
  runner's extra arguments carry group A's isolation flags that its own argv lacks. Rationale: one isolation set on all
  CLI cells (Q8). Alternative: rewrite the runner on group A's invoker, rejected (group B's file; recorded divergence).
- Decision: fake seams `--cli-program-args`, `--cli-loop-program[-args]`, `--cli-bridge-program`, `--cli-bridge-args`,
  mock only. Rationale: the two fakes are different test programs and the in-process test binary is not mg_real_run.
- Decision: mock runs forward `FAKE_CLAUDE_*` and `MG_FAKE_CLAUDE_*` variables to the child; real runs forward none.
