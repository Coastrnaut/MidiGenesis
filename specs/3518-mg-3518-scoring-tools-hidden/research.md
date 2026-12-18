# Research: MG-3518

## D1. Opt-in flag, not a change to the existing tool-use arm
- Decision: `--comparison yes` (default no).
- Rationale: existing tool-use runs and their recorded protocols (MG-1127 defaults-identity golden, MG-1133 study
  sentences) stay byte-identical; the comparison run is explicit and recorded.
- Alternatives: change the default tool-use set (rejected: moves recorded protocols); tie it to the MG-1133 study
  options (rejected: study runs already registered with the current set).

## D2. Whole tool set through `FullSongOptions::windowToolSet`
- Decision: in a comparison run set `windowToolSet` to the read-only readers of `windowTools(...)` (identity side effect
  `read`), which replaces the MG-374 evaluation tools and `extraWindowTools`.
- Rationale: the hook already exists (MG-1146) and is the only way to remove the evaluation tools the workflow adds by
  default. The planted script appends `window_check_draft` from the same list.
- Alternatives: filter inside the loop runner (rejected: would hide a planted tool instead of failing on it).

## D3. Check as the outermost tool-loop runner
- Decision: wrap `FullSongOptions::toolLoopRunner` last, so the check sees the exact list the loop would offer and runs
  before any backend (API or CLI) sends. A refusal returns a failed loop result with `FailureKind::PolicyRefused`,
  code `comparison.scoring_tool`, http status 0, so the workflow marks the attempt as failed before sending.
- Rule: refused when `identity.sideEffect != "read"`, or the name starts with `evaluate_` or `metrics_`, equals
  `window_check_draft`, or contains `rank`.

## D4. GEN route refused with --comparison
- Decision: usage error (exit 2). Rationale: the GEN set and identities are frozen by MG-1145/MG-1146 census; a
  comparison over it is a separate decision.

## D5. Limit marking in the workflow
- Decision: `WindowAttempt::stoppedAtToolLimit = lr.limitReached || lr.failure.code == "cli.max_turns"`; the window
  row counts such attempts as `stopped_at_tool_limit` (always present).
- Rationale: `ToolLoopResult::limitReached` (MG-1101) already says it for the API loop; the CLI backend reports its turn
  limit as `cli.max_turns`.

## D6. Dry-run preview
- Decision: `fullsongRequest` (the preview of the first request) uses the same comparison set.
