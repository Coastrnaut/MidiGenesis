# Data Model: MG-3331

- ResponseReport:
  - schema `mg.plan.response/1`;
  - param, from, to, seed, section (null when not given);
  - plan_lines_changed: the lines that differ between the A and B plans;
  - arrangement_same (bool);
  - status: `ok` or `unavailable`, with diagnostics and failed_value;
  - tracks.
- TrackResponse:
  - name, role, engine;
  - status: changed, inactive, overridden, rounded, unchanged_at_seed, added or removed. A track has exactly one, in that
    order of precedence;
  - override: {section, track, param, value, source: track or in_block}, or null;
  - requested_a, effective_a, requested_b, effective_b: for every track;
  - step: `override`, `ramp`, `truncated` or null;
  - inside and outside: totals, given when --section is used;
  - bars.
- BarResponse:
  - bar, in_section;
  - added, removed;
  - velocity_a, velocity_b: the mean, or null when the bar has no notes;
  - density_a, density_b: notes starting in the bar divided by the bar's beats;
  - articulation_changed, at_limit, no_notes.
