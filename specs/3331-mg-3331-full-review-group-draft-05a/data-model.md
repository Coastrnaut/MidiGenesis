# Data Model: MG-3331

- ResponseReport:
  - schema `mg.plan.response/1`;
  - param, from, to, seed, section (null when not given);
  - plan_lines_changed: {line, a, b}, the lines in which the A and B plans differ; only_this_control (bool);
  - arrangement_same (bool; null when unavailable);
  - status: `ok` or `unavailable`, with refusal {code, message} and failed_value;
  - tracks; engine_swap_count and engine_swaps (MG-4274), because a swapped engine explains a part better than its settings;
  - text: one line per part and per cause, for a person; file and sha256 of the plan.
- TrackResponse:
  - name, role, engine;
  - result: `changed` or `same`; present: `both`, `only_a` or `only_b`; controllers_changed (bool);
  - causes: a list of {cause, engine, sections, value, source}, apart from the result. cause is `overridden`, `inactive`,
    `not_set`, `rounded` or `unchanged_at_seed`; source is `track` or `in_block`. Beside `changed` only `overridden` is given;
  - effective: per section that was set {section, effective_a, effective_b, step}; step is `override`, `clamped`, `truncated` or
    null. There is no step `ramp`: setting ENERGY replaces a ramp (`ENERGY a TO b`) by one value;
  - inside and outside: totals of the five counts. Without --section everything is inside;
  - bars: every bar of a changed track, empty for `same`.
- BarResponse:
  - bar (from 1), in_section;
  - added, removed, length_changed, velocity_changed, articulation_changed: counts of notes. A pair (same start and pitch) can
    count in more than one of the last three; articulation_changed means that the articulation written on the note differs;
  - paired_velocity_change: the mean of B - A over the paired notes, or null when there is no pair;
  - velocity_a, velocity_b: the mean, or null when the bar has no notes;
  - notes_per_quarter_a, notes_per_quarter_b: notes starting in the bar per quarter note;
  - at_limit_a, at_limit_b: notes of velocity 1 or 127; no_notes.
