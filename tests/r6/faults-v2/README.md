# Seeded-fault set (MG-681, R6-036)

Frozen fault set for scoring fault locators (R6-094) and the critique counterfactual harness. The five classes below
are frozen here before any consumer runs. They are additions to the one planting library of Round 6 (R6-018,
`include/midigenesis/analysis/fault_suite.h` beside `transform_suite.h`), never a second planting generator. The
former diagnosis arms (no tools, precomputed facts, tool calls on the mock) are removed (E20 cut). Offline, 0 USD.

Inputs: the 24 frozen R6-004 songs `tests/fixtures/r6/main/songs/main-NN.mgl`, compiled with seed 20261203 (as for
R6-018). Each song gets each class once: 120 pairs, each a fault or a refusal with a `fault.*` code (never skipped,
never replaced by another class).

Seed rule: `seed = 6810000 + 100 * NN + class index` (NN = song number 1..24, class index 0..4 in the order below).
Every seed is written into the answer key.

## Classes (generator version 1)

General rules: bars are 1-based in labels; locked tracks, notes and sections are never edited (a pair with only locked
material is refused); drum and percussion tracks are never the faulted track; the planting position is drawn with the
seed from the list of eligible places in track, then bar order.

1. `wrong_chord_tone`: on one pitched track other than the bass track (defined in class 2), every unlocked note starting in one bar whose pitch class belongs
   to the chord sounding at its onset moves by one semitone (seeded direction; the other direction when the first is
   still a chord tone or leaves MIDI range) to a non-chord tone. Refusal `fault.no_chord_tone`.
2. `register_collision`: in a 2-bar window, every unlocked note of one non-bass pitched track that starts in the window
   drops by the smallest whole number of octaves (at least one) that puts it at or below the highest note of the bass
   track sounding in the window (bass track: the first Bass-role track, else the pitched track with the lowest mean
   pitch). At least two notes must move; notes that would go below MIDI 0 stay. Refusal `fault.no_collision`.
3. `broken_section_count`: one unlocked section of at least 2 bars loses its last bar: its bar count drops by one and
   every note (all tracks) that starts in that bar is removed; nothing is shifted. Refusal `fault.no_section`.
4. `tempo_drift`: over one unlocked section of n >= 2 bars with no tempo change strictly inside it, bar k (0-based) gets
   `base * 100n / (100n + d * 12 (k + 1))` microseconds per quarter (integer division; base = tempo at the section
   start; d = +1 faster or -1 slower, seeded): a steady 12 % drift; the input tempo is set again at the section end.
   Song-level fault (no track). Refusal `fault.no_steady_section`.
5. `recurrence_over_ceiling`: on the top voice (the first Lead track, else the pitched track with the highest mean
   pitch), one bar with at least 4 distinct onsets is copied exactly over the following 3 bars of the same length,
   whose notes on that track are removed (at least one of them must differ from the source). The answer key records the
   exact recurrence (MG-671, `mg.campaign_guards.v1`) before and after; the ceiling is the before value and the fault
   requires after > ceiling: the eligible bars are tried in seeded order and the first copy that raises exact recurrence
   is planted. Refusal `fault.no_melody_bar` (no eligible bar, or no copy raises it).

`fault.unknown_class` refuses any other class name.

## Files

- `answer-key.json` (`midigenesis.r6.fault_set.v1`): one entry per (song, class) in song then class order: a label
  (`midigenesis.r6.fault_labels.v1`: class, track, section, bar range, ticks, the exact edit, input and output hashes)
  or a refusal. Field reference: `specs/681-mg-681-seeded-fault-song-set-and-answer-key/contracts/fault-labels.md`.
- `manifest.json` (`midigenesis.r6.fault_manifest.v1`): sha256 of `answer-key.json` and of this README (LF text), and
  per fault the canonical song hash and the sha256 of its Standard MIDI File bytes.

The fault songs are not stored; the library regenerates each byte for byte. CTest `governance.r6_fault_set_manifest`
regenerates the set, compares both JSON files byte for byte, verifies every label, round-trips every fault song as a
Standard MIDI File and runs the tampering cases. After an intended change of a class, bump `kFaultSuiteVersion`,
update this README and regenerate:

```text
<build>/Release/tests/mg_core_tests.exe r6_fault_set_check tests/fixtures tests/r6/faults --write
```

Add `--midi-out <dir>` to write every fault song as a Standard MIDI File (for experiment runs; not committed).
