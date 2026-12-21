# Data model: MG-3039

- **PlannedPlace**: part (name), role, section (name), section_index (0-based, plan order), state (sounding, gap, planned_rest), reason
  (only for a gap: section_missing, part_missing, part_muted, no_notes), notes (sounding notes in the place, 0 or more).
- **PlannedSection**: name, start_bar (1-based bar in the song, 0 when missing), bars (in the song; the plan's when missing), present.
- **CompletenessReport**: outcome (complete, gaps, no_plan), sections, places (part order, then section order), extra_parts (song parts that
  the plan does not name), counts (sounding, gaps, planned_rests).

Rules: places = parts x sections. A gap has 0 sounding notes, except part_muted, where the notes exist but do not sound (0 is shown).
Nothing is stored.
