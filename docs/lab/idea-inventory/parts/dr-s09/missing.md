# dr-s09 missing and partly-done ideas

Slice: reread-C09..C15.json (RP-176 re-read audits), read directly at f91f77541. Ideas R-IDEA-40900..40936.

## Agent edits and recovery
- R-IDEA-40905 (partly done): no session-level completion or state-consistency rate for multi-turn agent edit sessions; MG-552 covers studio UX tasks only, E06 (MG-775) is pending.
- R-IDEA-40918 (partly done): MG-678 checks delivered form after a plan, but a distinct claimed-complete-but-incomplete outcome for every role task is OPP-04 only.
- R-IDEA-40908 (partly done): per-role tool subsets exist; narrowing the tool set per task before tool output is read was not located.

## Provider calls and privacy
- R-IDEA-40907 (partly done): local-first rewrite of free-text briefs and a kept-local share log; mandatory routing was rejected, the optional arm sits in OPP-09.
- R-IDEA-40912 (partly done): served model and pin are recorded (MG-657); the effort value actually sent per call is OPP-26 only.
- R-IDEA-40916 (partly done): cap hits are counted (MG-678); no warning when a cap is below a model's typical output length.

## Studies
- R-IDEA-40914 (missing): matched Claude-versus-Qwen study (RQ11) with pinned versions, prompt variants and stated configurations has no RP or MG id.

## Metrics and musical structure
- R-IDEA-40922 (partly done): set-versus-set compare with n per side, interval and an inconclusive flag (OPP-07/OPP-25); seed variance and TOST exist.
- R-IDEA-40934 (partly done): THEME occurrences are not tagged in the realised score, so planned-theme recurrence reads 0; MG-1070 pending is nearest.
- R-IDEA-40935 (partly done): cadence checker exists; the engine does not itself mark phrase ends with cadence and long notes (OPP-11).

## Paper register
- R-IDEA-40903 (partly done): the register has no check that every link carries a boolean music_domain.
