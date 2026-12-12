# Research: measurements by section

- **Decision**: a section is cut out as a small song of its own: notes that start in it, moved to the start, with the tempo,
  time signature, key and chords that apply there and that one section entry. **Rationale**: measurements that divide by the
  length of the song would otherwise be too low for a section. **Alternatives**: keep the length and remove the other notes
  (as the bar findings do; fine for a comparison between bars, wrong as a value).
- **Decision**: a section without notes is unmeasured for every metric, without asking the registry. **Rationale**: a few
  metrics would answer 0 for an empty song. **Alternatives**: trust each metric (would show zeros).
- **Decision**: the trajectories are a separate result beside the comparison. **Rationale**: the comparison's fingerprint
  covers its whole content and must not change. **Alternatives**: new fields in the comparison.
- **Decision**: the values shown are the raw values with units, as in the panel's list; the drawing uses the normalised 0..1
  values. **Rationale**: one scale for every metric. **Alternatives**: a scale per metric (hides small differences).
