# Research: MG-3666

- **R1 Re-judge path.** Decision: call MG-3657 `postReply` with the song's chart text as the reply (kind `rebuild`,
  rules judge-400) into a scratch song folder under the run folder. Rationale: the same code that a new run uses
  decides the verdict; no second judge. Alternative: a judge-only entry point (rejected: would bypass the check and
  MIDI steps that also hold songs).
- **R2 Chart source of a delivered song.** Decision: the status row's `folder` column, then `<catalogue>/<number>*`
  holding one `.mgchart` or `source.txt`; ambiguity or absence is `missing` with the cause.
- **R3 Reason mapping.** Decision: a committed table maps harness reason prefixes to post-step rule codes (rule names
  only). Unmapped harness reasons are reported verbatim-free as `unmapped` counts by prefix, never copied text.
- **R4 MIDI digest.** Decision: the delivered `.mid` next to the chart (or the index sha256 when given) is hashed and
  compared with the rebuilt MIDI; a mismatch is reported, not a differ of the verdict.
- **R5 Fake 200-cell run.** Decision: the MG-3656 runner with the MG-1205 fake claude in scripted mode, driven by a
  committed plan (reply kinds per cell); the expected record lists the counts. Rationale: deterministic, offline.
- **R6 Determinism.** Rows sorted by profile then number; timestamps excluded from the hashed body; repeat equal.
