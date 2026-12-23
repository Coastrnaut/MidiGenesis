# Research: MG-1966

## R1 Where the silent-span check lives
- Decision: a hint flag in `mgl::songFlags` (src/mgl/song_flags.cpp), beside MG-1982's `song.pitched_drum_on_bass`.
- Rationale: song flags are already shown by `mgl compile`, MCP `mgl.compile`/inspection, the studio song record, the
  benchmark cell and every AI role's song context (callers in src/cli/mgl_cli.cpp, src/mcp/tools/*, src/orchestration/roles/role_context.cpp).
  One new code reaches all of them with no new wiring.
- Alternatives: a lint rule (rejected: needs notes, lint reads the plan only); a metric (rejected: decision 325).

## R2 Parity: what already exists
- Decision: prove parity by test over a fixed manifest; change lint only where the test finds a gap.
- Rationale: MG-1258 (strict compile inside validation) and MG-3793 (`lint.engine.precondition`, `LintOptions::engineCells`)
  already aim at this; nothing measures it. The lint compiles with seed 1; engine preconditions are expected to be
  seed-independent (they read section length, metre, register, parameters and harmony), so seeds 2-4 test that claim.
- Alternatives: make compile ignore preconditions (rejected: FR-004 forbids weakening compile).

## R3 Brief pre-check
- Decision: CLI: extend MG-1959 `checkPlanAgainstBrief` with key/tempo/metre. AI flow: add a key divergence to the MG-674
  divergence set in src/orchestration/llm_song_plan.cpp.
- Rationale: the AI flow already keeps the brief's tempo and metre and announces the plan's (research item 11b); the key
  was only filled from the plan when the brief had none (`if (d.brief.key.empty() && doc.key)`), and a differing plan key
  was never announced. Reusing the divergence path keeps "announced, never adopted silently" and the scriptable
  `--accept-plan-value` approval (MG-696).
- Key equality: tonic by pitch class, mode family (major = ionian, minor = aeolian), other modes by name.
- Brief key source for the CLI: composer brief prompt through `ai::statedKeysInPrompt` (include/midigenesis/ai/ai.h),
  or `hints.key` of a brief file with hints; tempo and meter from the composer brief fields.

## R4 Phrase-end definition and sources
- Decision: `long_note` = last note before the boundary lasts >= 1.25 beats and the next note is shorter (or absent);
  `arrival` = tonic chord at the boundary, or V then I across it.
- Sources: Lerdahl and Jackendoff (1983) *A Generative Theory of Tonal Music*, grouping preference rules 2b
  (attack-point) and 3d (length change); Caplin (1998) *Classical Form*, cadential arrival. Recorded through research's
  source register (docs/lab/engineering/research/round2-musical-intelligence.md); the 1.25-beat threshold is the ledger's
  value and the contract claims no corpus fit until research names a corpus.
- Not a metric: no registry row, no CHART read (decision 325).

## Implementation notes (implement step)

- T011 parity result: `mgl.precondition_parity` checked the 137 manifest plans and the lint-clean guide examples: every
  plan that passes `checkPlan` and `lintPlan` (engine cells on) compiles at seeds 1-4 with the engine fallback off; no
  `mgl.compile.engine_failed` was found, so no gap needed closing in src/mgl/lint.cpp. The four limit plans
  (short tonal modulation, short second species, narrow first species, a 7/8 canon) are each refused before compile
  with `lint.engine.precondition` or `lint.register.engine_minimum`.
- The genre-only overload of `checkPlanAgainstBrief` is unchanged and the new overload calls it first, so MG-1959
  output is byte-identical (same order, same codes) and the value comparison follows it.
- Accepting the plan's key (`--accept-plan-value key`) changes the MG-1279 refusal list: `key` is a field now. The
  MG-1279 check (tests/cli/studio/song/accept_plan_value_check.cpp) uses `keys` as its unknown name and expects the
  field list "tempo, meter, key"; the studio song schema allows 3 items.
- The key check is made on the draft (`checkLlmPlanReply` with a scripted reply, then `planValueDecisions` and
  `applyPlanValueDecisions`); the song generated from a draft takes its key from `brief.key`.
