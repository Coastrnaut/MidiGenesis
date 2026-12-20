# Research: MG-2550

- Decision: detect the accelerando by whole words in the lower-cased prompt (accelerando, accel, accelerating,
  "speeding up", "speed up"), only with the Current grammar and only when the first stated tempo is a range.
  Rationale: smallest unambiguous rule; Round1 stays pinned for the MG-286 benchmark. Alternative: proximity window
  (rejected: more rules, no gain for one-sentence prompts).
- Decision: keep `c.tempo` as the midpoint and add `tempoStart`/`tempoEnd`; `planFromConstraints` uses the start
  bound as the plan's tempo when ramping. Rationale: about ten other readers use `c.tempo` (CLI generate, studio
  briefs, benchmarks, GUI); changing it would change their outputs. The plan and its first bar still agree.
- Decision: per-bar linear tempo events written after sections are planned (`planSections`), before generation.
  Rationale: generation works in ticks; tempo only changes seconds. Alternative: one tempo per section (rejected:
  too coarse to read as an accelerando).
- Decision: JSON `tempo_end` written only when set. Rationale: byte-identical JSON for every existing plan.
- Decision: announcement "prompt tempo: accelerando 120 to 128 BPM (stated "...")". Rationale: the existing
  announcement form, with the range wording replaced.
- Ritardando: out of scope (the range grammar requires low < high).
