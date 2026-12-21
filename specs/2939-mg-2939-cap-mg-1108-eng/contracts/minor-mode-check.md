# Contract: core.r6_minor_mode_unseen (MG-2939)

Command: `mg_core_tests r6_minor_mode_unseen_check <plans.json>`

- Invalid fixture (not JSON, unknown rule, missing `raised`, plan refused by planFromJson): `FAIL plans.<code>`, exit 1.
- Per plan and seed: one line `<plan> seed <s>: third <o>/<out> sixth ... seventh ... verdict <status> <reason> <realised>`.
- A realisation error fails the run naming plan and seed.
- Rules (FR-004): raised_where_asked: overall share of the named degree > 0, outside share < 0.01, verdict met;
  diatonic_minor: every overall share < 0.01, verdict met; tonic_only_allowed: raised third overall < 0.01, verdict met
  or (ambiguous, third_poor, realised tonic = declared tonic); diatonic_pitch_set: every overall share < 0.01, verdict met or
  (violated, realised = declared tonic + 3 major).
- Pool: prints the ranked list per plan; two builds over the plan's seeds equal; a build over the next seed range differs.
- Planted runs, each must be rejected by the same rule functions: (1) a raised seventh note added outside every V chord;
  (2) a major third added to the drone song (share >= 0.01); (3) a verdict reading the declared tonic in major;
  (4) a pool with two entries swapped; (5) a diatonic_pitch_set reading other than the relative major.
- Exit 0 with `r6_minor_mode_unseen_check: OK (<songs> songs, <plans> plans)` only when everything holds.
