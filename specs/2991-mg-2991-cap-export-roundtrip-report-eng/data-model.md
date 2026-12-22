# Data model: MG-2991

- **RoundTripCheck**: name (`onsets` | `loudness_order` | `articulations`), carried (bool), kept (bool), differing (int >= 0),
  part (1-based, 0 = none), bar (1-based, 0 = none), detail (text, empty when kept).
- **RoundTripFile**: target (`score.musicxml` | `full_composition.mid`), read_back {ok, error}, notes (song notes),
  matched (int), diagnostics (ScoreFinding list: kind, part, part_name, bar, detail), intent {kept, checks[3]}.
- **RoundTripReport**: schema `midigenesis.roundtrip_report`, version 1, files[2], intent_kept (all files kept).
