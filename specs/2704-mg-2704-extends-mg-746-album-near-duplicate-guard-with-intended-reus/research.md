# Research: MG-2704 album duplicate guard controls

## R1 Opt-in flag versus always-on section
- Decision: `--controls` flag; default output unchanged.
- Rationale: stored albums and recorded duplicate reports must replay byte-identically (FR-001); probes add 3N guard runs.
- Alternatives: always-on section (breaks the MG-746 recorded report); separate command `album duplicate-controls`
  (duplicates the album loading; the flag keeps one command).

## R2 Probes run the guard itself
- Decision: each probe is a two-song album {source, probe} given to the unchanged `albumDuplicates`, no motifs.
- Rationale: measures exactly the shipped detector; no second comparison path (FR-009).
- Alternatives: comparing representations directly (would bypass thresholds and spans).

## R3 Mode-change rule
- Decision: initial key only. Major-family (`scale == "major"`, also "ionian"): pitch classes tonic+4, +9, +11 move down 1;
  other scales: tonic+3, +8, +10 move up 1. Pitched tracks only, clamped to 0..127.
- Rationale: simple, deterministic, changes several intervals so the probe is a real test; key changes ignored and stated.

## R4 Time scale
- Decision: onsets and durations x2 in ticks; tempo/meter untouched; sections startBar x2, bars x2.
- Rationale: interval and contour sets are timing-free, so the probe tests the span machinery under longer spans.

## R5 Baseline statistic
- Decision: count, median (mean of the two middle values when even) and max of whole resemblance over clear pairs, rounded to 6 places; unknown comparisons are skipped.
- Rationale: plain and documented; excluding flagged pairs keeps the baseline about ordinary resemblance.

## R6 Mask specificity
- Decision: "inside" counts, per song, the notes of the declared whole uses located by the MG-703 map (same occurrence
  set the guard masks) found in the song by onset and pitch; removed = song notes - masked song notes. Equality proves
  the mask removes nothing else. Unrelated-copy control per clarification 3.
- Rationale: independent count over the same occurrences, compared with the actual note difference.

## R7 Palette
- Decision: GM program per pitched track (distinct, sorted), drums = any non-pitched track with notes; overlap = |shared| / |union|.
- Rationale: matches the MG-746 pitched-track rule.
