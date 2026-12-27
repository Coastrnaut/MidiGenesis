# Data model: mg.seam_onset_window/1

- schema, window (ticks), moved (total onsets read at a boundary), boundaries [{index, bar, tick, section_before,
  section_after, moved, values {id: number}, unknown {id: reason}, cadence}], statement.
- Validation: window integer 0..480, else studio.usage.onset_window.
