# Data Model: MG-1421 part 1

- **OrderFailureSite**: rule (opener | alternates | tempo_peak | closer_calmer | closer_not_weakest | neighbours | rise_fall | arch_fall_before_peak | arch_rise_after_peak | arch_peak_at_end), from, to (0-based positions, to = from + 1).
- **ArcDecidingPair**: scored (bool), found (bool), chosen (positions), chosenScore, chosenIsAlbum (bool), next (positions), nextScore, rule, fromId, toId, statement.
- JSON `deciding_pair`: {chosen_order[ids], chosen_score, chosen_is_album, next_order[ids] | null, next_score | null, rule | null, pair {from, to} | null, statement}.
