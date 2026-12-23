# Research: MG-4190

## R1 Why crossed parts are read as parallels

- Decision: re-judge a counted rank pair by part. The pair (ranks i < j, sonorities x then y) is crossed when one
  pitched track sounds x[i] before and y[j] after and another track sounds x[j] before and y[i] after (tracksSounding,
  already in the file). A crossed pair is then judged with the v2 rule (voice.parallel_perfect_rate_v2, metric_versioned.cpp:367):
  both parts move the same way and the interval between the parts mod 12 is 0 or 7 at both onsets. Not parallel by part:
  counted place "crossed parts"; still parallel by part: a finding as today. When one of the two parts holds its pitch, the v2
  rule has nothing to count (it takes only pairs in which both parts move), so the place is not parallel by part
  (reader II, 2026-12-23: the first version kept it a finding).
- Rationale: the v1 formula pairs by register rank (its definition in metric_voice.cpp:176 says so) and must stay; the
  v2 metric already defines the part rule, so no new rule is invented.
- Alternatives: drop the instance (breaks findings/observations == raw, the consistency check, and AC-4); pair the v1
  reading by part (changes the v1 metric's meaning).

## R2 When the parts cannot be told apart

- Decision: if x[i] and x[j] are sounded by the same single track, or either pitch is sounded by two or more tracks, or
  no track is found for a pitch, the pair is not re-judged and stays as today (FR-003).
- Rationale: no guess about parts; the reading stays conservative.

## R3 Repeated leading tones

- Decision: in the tendency loop, a leading tone whose next line note has the same pitch is a counted place; mark
  "repeated, then resolved" when the first different pitch after the run is one semitone higher, "repeated" otherwise
  (including a run that ends the line). The note before the first different pitch is judged as today. tend is still
  incremented for each one (observations unchanged).
- Rationale: the v1 count stays; only the report changes.
- Alternatives: count the run once (changes the observation and the metric value).

## R4 Goldens and stored readings

- Decision: after the change, run the theory CLI tests; a golden that changes is regenerated with the existing golden
  writer of that test and listed in the commit (song, rule, place). No frozen fixture hash is touched; if a hash-frozen
  fixture would change, stop and report it.
- Rationale: FR-007/FR-008; goldens of songs without these cases stay byte-for-byte.

## R5 Output shape

- Decision: `counted` is an array of `mg.theory.metric_counted/1` objects (rule_id, metric, tracks, voices, bar, beat,
  tick, mark, evidence as a finding's), written after `findings` only when non-empty; the report schema stays
  `mg.theory.metric_report/1` (additive optional field).
- Rationale: readings of other songs stay byte-identical; old readers ignore an unknown key.
