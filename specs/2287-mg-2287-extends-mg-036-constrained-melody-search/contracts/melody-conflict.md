# Contract: MG-2287

```
struct MelodyConflictReport { std::string status; std::vector<std::string> conflict; std::size_t nodes; };
Result<MelodyConflictReport> explainMelodyConflict(const SearchConstraints&, const Context&);  // search.bad_spec
Result<std::vector<Note>> constrainedMelody(const SearchConstraints&, const Context&, RandomStream&);  // MG-036
```
Names: range, max_leap, end_pitch, chord_tones_strong_beats, repeat_pattern. Refusal `search.infeasible` messages end with
"; minimal conflict: <names joined by ', '>", "; a line exists, widen the beam (beamWidth N)" or "; undecided within the
search budget".
