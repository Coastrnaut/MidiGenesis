# MG-3640 · Lead interval entropy rule (E1) and rule hashes in the acceptance verdict

Owner decision 160 plus its round-4 follow-up, owner decisions 161 and 163 (hook survival and its label), 168 (flag short leads) and 171 (Music may add and remove notes), 2026-12-17. Extends MG-3628 (F19 independent acceptance) and decision 154's
sound rules. Scope: the acceptance tool and its evidence library under scripts/experiments/review and their tests.

## Clarifications

### Session 2026-12-17

- Amendment (lead, 2026-12-17, decision 160): E1 is the scorer's own CHART term `melody.interval_entropy` (normalised,
  13 bins with 12+ shared, bits / log2 13, unknown under 4 intervals), read from the scorer output as accept.py already
  reads terms, never reimplemented; 0.2 applies to the normalised value; normalised and bits are both reported. This
  replaces the first draft's raw uncapped bits on the MIDI lead track.

Autonomous run (lead decision under the standing authorization; each answer is the recommended option, reversible).

- Q: What exact instant is the rule start? → A: A fixed UTC instant written into the tool by the implementing commit
  (2026-12-17T17:00:00Z, the time the rule was committed); a step registered at or before it is grandfathered.
- Q: How is the step record matched when the contract's final pair has no step id? → A: The record in the final MIDI's
  folder must carry the final MIDI's hash; if the contract names a step id it must also equal the record's `step`;
  the step id then comes from the contract, else from the record.
- Q: What does an error verdict carry? → A: The base stamp `128-142+RG7+HD1` (as today) and the rule-hash block, which
  needs no song inputs; E1 is not reported.
- Q: How is a drop of exactly 0.2 judged under floating-point noise? → A: The delta is rounded to 12 decimals before the
  comparison, so a drop of exactly 0.2 passes.
- Q: What happens when the `--grandfathered` file cannot be read? → A: The verdict is `error` with the cause, never a
  silent fall-through to "new".

## Scenarios

1. (P1) Music proposes a new strict step whose lead line has collapsed to a few repeated intervals. The acceptance verdict
   reports the lead interval entropy (E1) of the final and of O, and refuses the step (retained reference, code
   `e1_entropy_drop`) because its normalised E1 fell more than 0.2 below O's.
   Given a step registered after the rule took effect, When its E1 is more than 0.2 below O's, Then the verdict is not a
   strict pass and the cause names E1, both values and the delta.
2. (P1) One of the eight strict steps recorded before the rule (057-s005, 075-s003, 076-s008, 103-s006, 133-s018,
   137-s025, 148-s006, 169-s004) is re-checked. E1 is reported against O but never changes its verdict.
   Given a grandfathered step, When its E1 drops by any amount, Then the verdict is the same as without the rule and the
   report says why the step is grandfathered.
3. (P1) A paper replay reads a verdict and must show exactly which rules ran. Beside the stamp the verdict lists every
   enabled rule, whether it blocked, and a hash of its code, plus the hashes of the two tool files.
   Given two verdicts, When their rule hashes are equal, Then the same rule code ran for both.
4. (P2) Music supplies its frozen hook map for the title. The verdict reports how many of O's hook occurrences
   survive in the final lead (exactly or transposed) as a share from 0 to 1, and, when none survive, the label
   "lead/hook replaced". Neither ever changes the verdict.
   Given a hook map that matches O, When the final keeps every occurrence, Then survival is 1 and there is no label;
   When it keeps none, Then survival is 0 and the label is "lead/hook replaced"; the verdict and causes are the same as
   without the map.
5. (P2) An operator re-checks a step with no step record on disk. A grandfathered-list file decides; with neither, the
   step is treated as new (the rule blocks), which is the conservative choice.

Edge cases: a lead with fewer than 4 intervals on either side has no E1 (reported `e1_unmeasured`, never blocking); a
drop of exactly 0.2 passes; a step record that names a different step or MIDI hash than the final pair is ignored and
reported, never trusted; the report-only switch keeps the rule out of the stamp; an error verdict carries the base
stamp and the rule-hash block; an unreadable `--grandfathered` file gives an error verdict.

## Definitions

- **Melody line** (the analyzer's, src/analysis/metric_interval.cpp `melodyNotes`): every Lead-role track merged
  (the contract's lead), at each onset only the highest pitch kept; rests skipped: an interval joins consecutive onsets
  however far apart.
- **Interval**: the absolute difference in semitones between consecutive kept pitches (unsigned; a repeated pitch is
  interval 0), counted in one of 13 bins: 0..11, and one bin for 12 or more.
- **E1** (decision 160): the scorer's CHART term `melody.interval_entropy` for the final and for O, taken from the
  scorer's suggest output (the term set accept.py already reads; the same value Music's `ledger/ent160.py` reads from
  `chart_term_values`). The analyzer defines it as the Shannon entropy in bits (log base 2) of the 13-bin histogram,
  divided by log2(13), so 0..1. Bits = E1 x log2(13) are reported beside it. When the scorer reports the term unknown
  (under 4 intervals) E1 is undefined.
- **Delta**: normalised E1(final) minus E1(O), rounded to 12 decimals. The rule fails when delta < -0.2 (the limit
  applies to the normalised value, not to bits); the bits delta is reported only.
- **Rule start (E1_SINCE)**: 2026-12-17T17:00:00Z, a fixed UTC instant recorded in the tool (the rule's commit time).
- **Registration time**: the `utc` of the final step's record (Music's step registry, `step.json` in the folder of the
  final pair's MIDI) when that record carries the final MIDI's hash and, if the contract names a step id, the same
  `step`.

## Requirements

- FR-1. Every verdict that compares pairs reports E1 for the final and for O, the delta, the definition id and the
  outcome (pass, fail, unmeasured) together with whether it blocked.
- FR-1a. E1 judges the final pair against O only; intermediate chain steps are not measured.
- FR-2. Blocking scope: E1 blocks (a failure adds a retained-reference cause) only for a NEW step and only when the
  report-only switch is not given. A grandfathered step is reported only.
- FR-3. Grandfathering, decided in this order and reported with its source:
  (a) the final step id is one of the eight built-in strict ids above, or is listed in the `--grandfathered` file
  (one step id per line; blank lines and lines starting with `#` ignored) → grandfathered;
  (b) otherwise a matching step record exists → grandfathered when its `utc` is at or before E1_SINCE, new when after;
  (c) otherwise (no id, no record, a record that does not match the final pair, or a record whose `utc` is missing or
  not of the form `YYYY-MM-DDTHH:MM:SSZ`) → new, with the reason reported.
- FR-4. Stamp: `128-142+RG7`, plus `+HD1` exactly as before (all decision-154 sound rules blocking), plus `+E1` when E1 is
  in blocking mode for this verdict (a new step and no report-only switch). A grandfathered step keeps
  `128-142+RG7+HD1`.
- FR-5. Rule hashes: beside the stamp the verdict carries the two tool file hashes (accept.py, review_evidence.py) and the
  rule set, ordered by id: per rule its id, its functions, whether it was enabled, whether it was in blocking mode, and
  the SHA-256 of the source text of its functions (each function's exact source lines, joined in the listed order with
  one newline, UTF-8). The rules: `128-142` (gains, terms, identity, bytes; always enabled and blocking), `RG7`, `HD1`,
  `pcset30`, `bass_line`, `legato`, `held_ratio`, `E1` (always enabled; blocking unless report-only, E1 also needs a
  new step), `silent_140` (enabled with a keymap), `lengths_141` (always enabled) and `chain_revoked` (enabled with a
  revocation list). All hashing uses the project's evidence tool (the same path as the existing file hashes).
- FR-6. The rule changes no other check, threshold or verdict path; offline only; no new language or tool.
- FR-8. Hook survival (decision 161, report only): with `--hookmap FILE` (one of Music's frozen
  `hookmaps/maps/<id>.json` files, read only) the verdict reports the map's sha256, its status and, for a map whose
  `o_midi_sha256` equals the contract's O MIDI hash and whose status is `mapped` with at least one occurrence, the
  counts exact / transposed / lost and survival = (exact + transposed) / occurrences, 0..1. Method (Music's
  hooksurv.py): the final's lead top line on the map's `lead_track` (highest key per onset, drum channel 10 left out);
  for each occurrence tick the first top-line note within +-PPQ/8 ticks gives the key; the occurrence is exact when the
  keys equal the map's keys, transposed when every key is found and the intervals equal the map's hook intervals, else
  lost. A map for another O, an unmapped title or a map with no occurrence reports survival null with the reason. An
  unreadable map file gives an error verdict (like the other input files). Without `--hookmap` the field says
  "not measured (no hook map supplied)".
- FR-9. Label (decision 163): when survival is exactly 0 the hook report carries `label: "lead/hook replaced"`;
  otherwise the label is null. Hook survival and the label never block and never change the verdict, causes or stamp;
  the rule-hash block lists `hook_161` (enabled with a map, never in blocking mode).
- FR-10. Short leads (decision 168, "flag short leads, don't exempt"): when the lead has fewer than 24 moving
  intervals (non-zero intervals of the scorer's lead line) on the final or on O, the E1 report carries the flag
  `e1_short_lead` and both counts; report only, E1 still blocks as in FR-2. The counts come from the scorer: its
  `analyze --all` output states them in melody.stepwise_ratio's explanation ("S steps of N moves", N = moving
  intervals of the same lead line). Only when the scorer reports that term unknown (under 4 intervals) the count is
  computed from the documented extraction (top note per onset on the scorer's lead track, rests skipped, intervals
  not 0); the source of each count is reported.
- FR-11. Added and removed notes (decision 171: "i want music to be able to use the generators to add and remove
  notes"). Audit of accept.py, every refusal tied to adding or removing notes or lines:
  (a) `attack_count_changed` against the parent or O made the verdict inconclusive. It was an identity rule
      (MG-3628 FR-3), not a sound or harmony guard: removed as a refusal, kept as a report in each record.
  (b) the source line count differing from the parent's made every change "outside the recorded spans"
      (inconclusive). Relaxed: when the counts differ the lines are aligned (Python difflib) and each inserted,
      removed or replaced block must touch the recorded spans in the parent's numbering (an insertion sits between
      parent lines i and i+1); comment-only blocks never count. Equal line counts keep the old line-by-line path.
  (c) onset moves and pitch changes per lane were computed only for lanes with equal counts: report only, unchanged.
  (d) no note-count equality, one-to-one matching or edit cap refuses elsewhere: edit sizes (decision 144) are
      report only; the decision-140 silent-key check skips a note on a sounding key and refuses only new notes on
      unknown or silent keys (kept); harmony and legato pair notes only to measure.
  Every guard is kept and applied to the result: the gains and the 0.90 goal, the hard gate, the full term set
  (ruling 134), the lead identity, the MIDI chunk layout, bytes inside the spans, RG7, the decision-154 set (HD1,
  pcset30, bass_line, legato, held_ratio), E1, 140 (new notes on unknown or silent keys), 141 (lengths), the velocity
  receipts (decisions 108 and 110) and the revocation list. The scorer's own hard gate (C++) is unchanged.
- FR-12. Lane counts (decision 171, report only): per lane against O the note count of O and of the candidate, the
  delta, and notes per bar of each and their delta (bars: the file's last note end in its time signatures, 4/4
  when none).
- FR-13. RG7 lane 27 (research's classification finding): lane code 27 joins RG7's exempt lanes (01-07). Funk's
  "27 Percussion pickup" is an FX lane on channel 13 whose keys Music's kit keymap marks as sample keys, like 06 and
  07; industrial has 26 lanes, so only funk has it. HD1 and legato already exempted 27 (unchanged). CHART v1 scoring
  is unchanged: chart analysis still treats FX as pitched, and changing that needs an owner decision. The RG7 rule
  hash changes accordingly.
- SC-9. A candidate that moves only lane 27 far out of O's range passes RG7; moving lane 10 the same way fails.
- FR-7. Measurement (report only): E1 against O for the eight strict steps on their last inputs, written outside the
  repository (C:/GIT/MidiGenesis-tmp/f19/e1/); their recorded status is not changed. The repository cites those results
  only by path or hash; no private MIDI, source or score is committed.

## Success criteria

- SC-1. A fixture whose lead loses more than 0.2 of normalised interval entropy is refused with `e1_entropy_drop` when new,
  and passes the E1 check (no E1 cause) when its drop is 0.2 or less.
- SC-2. The same failing fixture, grandfathered by the built-in list, by a `--grandfathered` file or by a step record
  dated before E1_SINCE, keeps a verdict free of any E1 cause; a record dated after E1_SINCE blocks.
- SC-3. The stamp is `128-142+RG7+HD1+E1` for a new step and `128-142+RG7+HD1` for a grandfathered one or under the
  report-only switch.
- SC-4. The verdict's rule hashes equal independently computed hashes of the two files and of each rule's source.
- SC-6. With a matching hook map, a final that keeps every occurrence reports survival 1 and no label; one that
  keeps none reports 0 and "lead/hook replaced"; a map for another O reports null; the verdict and causes are equal to
  the run without the map in every case.
- SC-7. A candidate with an added note and one with a removed note (all on a sounding key) are refused only by
  guards; no cause mentions the attack count, and the lane counts show +1 and -1 on the changed lane. Source
  insertions and removals inside the spans pass and outside them are reported.
- SC-8. A lead under 24 moving intervals carries `e1_short_lead` with both counts and an otherwise identical verdict.
- SC-5. The eight strict steps' E1 deltas are written as a report and none of their verdicts change (after
  decisions 168 and 171 too: identical apart from the new columns and flags).

## Assumptions

- The 0.2 threshold applies to the normalised value (decision 160 as relayed by the lead, 2026-12-17, replacing the
  first draft's raw bits). Because E1 is the scorer's own term, accept.py and Music's ent160.py agree exactly on the
  same inputs and the same scorer build (checked on the 8 strict steps to 1e-9).
- The credit side accepts a verdict whose stamp contains every `+` part of its required stamp (MG-3628 credit), so
  `128-142+RG7+HD1+E1` still credits where `128-142+RG7+HD1` is required; no C++ change is needed.
- E1_SINCE is the rule's commit time; Music's step records carry `utc` in ISO-8601 UTC (`YYYY-MM-DDTHH:MM:SSZ`), compared
  as instants.
- Dependencies: MG-3628 (accept.py), decision 154 (HD1 stamp), MG-3618 (hashing through the evidence tool).
