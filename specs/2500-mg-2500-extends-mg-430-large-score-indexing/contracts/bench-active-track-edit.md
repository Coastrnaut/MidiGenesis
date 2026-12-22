# Contract: studio bench run, edit_latency.active_track_edit (additive)

Present in the large project's `edit_latency` block unless `--params` sets `"active_track_edit": false`. Fields as in
data-model.md. `rule`: "one note edit on the active track to a rebuilt scene; the scene takes over every untouched track".
Failures (`error` set, timings absent) add `edit_latency/active_track_edit` to the run's failed list like the other
blocks. Every other report field is unchanged.
