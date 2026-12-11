# Research: MG-1133

## R1 Brief file format
- Decision: one JSON object `mg.fullsong.brief/1`, closed key set, sha256-pinned on the command line.
- Rationale: research registers briefs by hash; a closed key set makes typos fail (exit 4) instead of silently using defaults.
- Alternatives: reuse aisong `--brief TEXT` (no form fields, no pin); the tuning prompt set (no form fields).

## R2 Building the request
- Decision: start from `referenceStudyRequest()`, apply the `song.compose_draft` genre rule, then key/tempo/form/roles/title, then seed.
- Rationale: one rule already in the product; a prompt-only brief differs from the reference only by seed and prompt line.
- Alternatives: `simpleRequest` from the shell (changes length and genre resolution; breaks the reference identity).

## R3 Exit code for brief errors
- Decision: 4 (input error); 7 is the GEN cap refusal, 2 is usage.

## R4 Keeping defaults identity
- Decision: every new result field is added only in study mode or with `--tool-turns` given, except
  `final_turn_without_tools`, which is always written; result.json is not part of the MG-1127 golden (requests and song are),
  so adding fields there is safe; the golden covers request bytes and final hash.

## R5 Matched prompts against aisong
- Decision: compare (a) `brief_hash` with the aisong dry run of the same prompt and `--duration` (no send, records
  `brief_hash`), (b) the prompt bytes inside each fullsong request's system text.
- Rationale: aisong's plan request is a different task (song plan, not window); byte identity is required of the brief
  bytes, not of the whole request.

## R6 Tool-turn bound everywhere
- Decision: `ToolLoopOptions::maxIterations = N` on every tool_use run; default 8 equals today's default.
