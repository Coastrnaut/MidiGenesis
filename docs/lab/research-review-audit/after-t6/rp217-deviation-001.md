# RP-217 deviation note 001 (2026-12-10, before any case ran)

Protocol: `rp217-n1-n3-n5.md` (sections 0-4), fixed at b1e5f72cf. Review answered: `review-rp213-217.md` (findings
217-1..217-12).

Written 2026-12-10 ~21:40 EST by a research writer agent, outcome blind: no run folder, cells file, checkpoint,
MidiGenesis-out content, lane log, RC1 bench record, rulings file or holdout path was read; no song, cell or record of
N1, N3 or N5 has been read or run. The protocol file is not edited. This note is its dated deviation note 001; every
rule below holds from the first song, cell or record on.

Checked for this note (product source and research text, read only): the export report lines in `src/cli/main.cpp`
and `src/export/package.cpp` (`export_drop: <kind>=<n>`, `midi_rewritten: ...`, `midi_key_approximated: ...`), the
diagnostic severities `error` and `warning` in `src/cli/`, the registry text of the guard metrics
(`src/analysis/metric_registry.cpp`, `metric_song.cpp`, `metric_seam.cpp`), and REV-12's definition of M11 ("note
round-trip preserved fraction", `rev12-metric-validity.md`).

## N1

### D1. Defect triggers (217-1, blocker): fixed

A defect exists only when one row below fires. Each row has one class and one stage. **One defect = one distinct code
per song** (the diagnostic code, guard name or export kind in the "Code" column); the same code firing several times in
one song is one defect, and its number of occurrences is listed. The stage label is the row's stage, which is the
earliest stage whose output shows that code (the section 1 rule); a problem that shows under two different codes in two
stages is two defects.

| Row | Stage | Class | Fires when | Code |
|---|---|---|---|---|
| T1 | plan | plan-invalid | `studio plan lint` reports a diagnostic with severity `error` | the diagnostic code |
| T2 | plan | plan-invalid | `studio mgl validate` reports a diagnostic with severity `error` | the diagnostic code |
| T3 | compile | compile-mismatch | `studio mgl roundtrip` reports a difference or an `error` diagnostic | the diagnostic code, or `roundtrip_difference` |
| T4 | compile | compile-mismatch | `studio smf diff --what notes` between the fresh compile and the kept .mid reports at least 1 note difference (no tolerance); comparable songs only (D3) | `smf_diff_notes` |
| T5 | arrange | arrange-guard | `arrangement.register_collisions` > 0.10 | the metric name |
| T6 | arrange | arrange-guard | `seam.cadence_at_boundary`: fewer than half of the section boundaries with a known value have value 1 | the metric name |
| T7 | arrange | arrange-guard | realised key vs brief key (REV-12 M3): the realised tonic pitch class or mode differs from the brief key | `rev12_m3_key` |
| T8 | arrange | arrange-guard | `song.melody_chord_tone_time` < 0.5 (the lower edge of the band the product registry states for this guard) | the metric name |
| T9 | export | export-loss-or-rewrite | an `export_drop: <kind>=<n>` line with n > 0 | `export_drop:<kind>` |
| T10 | export | export-loss-or-rewrite | a `midi_rewritten:` line | `midi_rewritten` |
| T11 | export | export-loss-or-rewrite | M11 (note round-trip preserved fraction) < 1.0 | `m11` |
| T12 | export | export-loss-or-rewrite | `mg_oracle_smf` and `studio smf dump` disagree on any note of the kept .mid | `reader_disagreement` |
| T13 | (none) | unclassified | an `error` diagnostic, or a non-zero exit with a diagnostic code, from a listed step that no row above names | the code |

Not defects (counted in their own columns, never in the primary): `warning` diagnostics from T1-T3; a
`midi_key_approximated:` line (the export report's note that the SMF key signature, which holds only major or minor
keys, approximates the song's key; it changes no note); `studio critique run` findings (read as guards only, as
section 1 says, with no trigger in the source); a guard value that is "unknown" (for example chord-map metrics after
SMF re-import, export class XC). A crash or timeout stays a technical failure (section 4).

Strict variants, reported as a secondary line only: T5 at > 0, T6 at any boundary with value 0. The brief key for T7 is
the key field of the song's brief when the index row names one, otherwise the plan's KEY line; the source used is
recorded per song. M11 is placed in the export class because it measures notes lost through the SMF write and read; the
section 1 guard list is otherwise unchanged.

### D2. Repeatability check (217-2, major): fixed

- Per stratum, the first ceil(0.1 x N) analysed songs in index order, at least 5 (all of them when fewer than 5 are
  analysed).
- The second run repeats every N1 step on the same copied binaries in a fresh folder.
- Same = the set of (song, class, stage, code) tuples is identical for every checked song.
- Any mismatch: the differing tuples are listed, and that stratum's N1 labels are reported "not repeatable". The labels
  of the first run are still reported, under that label; they are not rerun until they agree.

### D3. Compile comparison (217-8, minor): fixed

The recorded seed is the seed column of the MIDI lane's index row (the column name is written in the run log with the
index commit). T4 is applied only when the lane's record for that build states that the kept .mid is the direct
`studio export --format mid` output of the kept plan at that seed. Otherwise, or when the index has no seed column, the
song is "not comparable" for T4 (counted, not a defect, not clean).

### D4. Guard name (217-9, minor): fixed

The section 1 guard "M3 realised key against the brief key" is named **"realised key vs brief key (REV-12 M3)"**
everywhere in N1, so it is not confused with RP-215's M3 (boundary hit rate).

## N3

### D5. MIDI-lane strata (217-3, major): fixed

N3 gains two strata: **MIDI frozen** and **MIDI optimised**. Their cells are the failed or refused MIDI-lane songs that
N1 passes on (counted from the lane's result note). A cell whose response is not in a kept checkpoint goes to "response
not kept". The N3 report table gains these two rows.

### D6. True failure class and "correctly classified" (217-4, major): fixed

The true class of a cell comes only from its recorded fields (`stop_reason`, `stop_reason_raw`, error code and error
text), by the first matching row:

| Order | Recorded fields | True class |
|---|---|---|
| 1 | an error text or code of a spend refusal ("reached your specified API usage limits", "Your credit balance is too low", or another billing or credit refusal) | spend_refused |
| 2 | HTTP 429 or a rate-limit error code | rate_limited |
| 3 | a transport error (timeout, connection, TLS) with no response | transport |
| 4 | `stop_reason` = `refusal` | refused_by_model |
| 5 | `stop_reason` = `max_tokens` | truncated |
| 6 | the tool loop ended at its iteration limit (recorded loop-limit code) | loop_limit |
| 7 | the tool loop ended on an unknown tool name | unknown_tool |
| 8 | `stop_reason` = `end_turn` or `stop_sequence` with text that fails parse, `mgl validate` or `plan lint` | invalid_plan |
| 9 | anything else | other (listed one by one) |

"Correctly classified" = the class code the current code assigns to the cell maps to the same true class under a
crosswalk from the current code's class codes to the classes above. The crosswalk is written in the N3 run log before
the first cell, from the code's own class list (names and documentation only, no cell read). A current code that maps
to two true classes counts as correct for neither.

### D7. Replay path order (217-5, major): fixed

Each cell takes the first path that applies, in the order **(a), then (c), then (b)**. Path (c) is used only if MG-1044
is in the run binary named in a dated note before the first cell; it is then used for every cell it applies to. The
path used is recorded per cell; no cell is moved to another path after its result is seen.

### D8. Mock repair is not acceptance (217-6, major): fixed

In the primary "converted", **accepted** means only that the recorded text, with no repair, passes parse, `mgl
validate` and `plan lint` with no `error` diagnostic. The result of path (b)'s `mgl repair` through the mock provider is
reported in its own column, "accepted after mock repair (not a model result)", and never enters the primary or any
sentence about model output.

### D9. "Needs a new model call" (217-10, minor): fixed

A cell needs a new model call when its kept response has no text and no tool calls to replay (for example the stop came
before a final turn). Such a cell is in that row only, not in "replayable".

## N5

### D10. Manifest of records and expected cells (217-7, major): fixed (the rule now; the list itself after T6)

- **Rule**: the manifest lists every RC1 bench record file that the T6 release record names for a registered RC1 entry;
  for an entry the release names none for, the record files named in that entry's committed report. One line each:
  path, commit, sha256.
- **Expected cells**: for each entry and arm, the cell list from its registered design (entry x arm x prompt x seed),
  read from its registration text (for E-entries `docs/lab/round6/experiments-r6.md`; for R-1..R-6 the supplement
  registration), with the source named per entry in the manifest.
- The manifest is committed before any record's `status` or `repairs` field is counted. **Record missing** = an
  expected cell with no record in the manifest's files.
- Writing the manifest waits on T6 (it names run records); that wait is the protocol's existing block, not a new one.

### D11. Harness acceptance (217-11, minor): fixed

Harness acceptance = the accepted count of the registered entry as stated in its own committed report. The manifest
names, per entry, the report file and the table column or field used. The cell field `accepted` is never read
(section 3 is unchanged on this).

### D12. Denominator of the primary (217-12, minor): fixed

The primary "accepted at <= 1 / all cells" uses all expected cells, record-missing included. A second line gives the
same share with record-missing cells excluded.

## Disposition table

| Finding | Severity | Disposition |
|---|---|---|
| 217-1 | blocker | fixed (D1: trigger table T1-T13, unit of one defect, non-defects named) |
| 217-2 | major | fixed (D2) |
| 217-3 | major | fixed (D5: MIDI frozen and MIDI optimised strata added to N3) |
| 217-4 | major | fixed (D6: true-class table now; crosswalk written before the first cell) |
| 217-5 | major | fixed (D7) |
| 217-6 | major | fixed (D8) |
| 217-7 | major | fixed (D10: rule now; the list is written after T6, before any count) |
| 217-8 | minor | fixed (D3) |
| 217-9 | minor | fixed (D4) |
| 217-10 | minor | fixed (D9) |
| 217-11 | minor | fixed (D11) |
| 217-12 | minor | fixed (D12) |

Counts: 12 findings; fixed 12, deferred 0, rejected 0.
