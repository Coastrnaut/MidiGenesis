# Research: MG-772 (E01)

- Decision: realise with `studio snapshot --input PLAN --seed S --out FILE.mid`. Rationale: writes the SMF (needed for
  the first differing event) and equals `studio reproduce` (checked on main-01). Alternative: `reproduce` alone (hash
  only, no bytes; rejected).
- Decision: core-release arm through `midigenesis_studio_core`. Rationale: the core presets build no midigenesis_ws
  (entry text). Alternative: none.
- Decision: a shared stdlib SMF reader scripts/experiments/smf.py. Rationale: E01, E07 and E58 all compare SMF events;
  no reader existed in scripts/experiments (validity.py only writes SMF). Alternative: per-entry copies (rejected).
- Decision: RT-C20-1 needs per-call env and cwd: Context.studio gets optional `env` and `cwd`. Alternative: perturb the
  runner process (would change every call; rejected).
