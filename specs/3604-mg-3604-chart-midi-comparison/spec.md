# MG-3604 · Compare a chart and its MIDI on an explicit melody line

## User scenarios

1. A reviewer selects one sounding pitched chart lane and the corresponding named MIDI track. The two reports identify the selected line. The reviewer compares revisions within each analyzer because their missing-data rules differ.
2. A reviewer exports a chart without attributing it to an archival writer. Reopening the MIDI preserves a recognized tonic and mode. Replaying a historical delivery still reproduces its original bytes.

## Requirements

- FR-1. Accept an optional exact lane in Studio and read-only chart inspection, and an exact track in file analysis. Reject missing, ambiguous, silent or unpitched selections. Omission retains automatic selection.
- FR-2. Only baseline melody measurements, their provenance and their contribution to the composite follow selection. Keep all other measurements and the hard gate on the complete input.
- FR-3. Interpret the first scale pitch as tonic only for a recognized pitch set. Retain the original pitch ladder. Preserve modal detail when a standard signature alone cannot represent it.
- FR-4. Export offline with an explicit destination and dialect. Refuse input overwrite or mixed preview and write requests before modifying either file.

## Success criteria

- SC-1. On the existing funk fixture, changing the selected source changes at least one baseline melody value and leaves every unrelated report field equal. Extended and ordinary analysis agree on the selected baseline.
- SC-2. Relative major, minor and Dorian examples round trip with the correct tonic and scale. Historical fixture hashes match without changing expected bytes.
- SC-3. Invalid selections fail. A refused export leaves both file hashes unchanged.
