# Contract: `local_summary` in `studio screen --mode combined` (and ScreenMode::Combined)

- Present only in the combined mode; every other key of the report unchanged.
- Status rule: global hit = value >= threshold; local = places > 0. local && !global -> local_under_global;
  local && global -> global_and_local; !local && global -> global_only; neither -> no_local_match.
- Statement examples: "local match under the global threshold: longest 8 notes (8 beats) in 8 places, 64 notes in
  all"; "no local match".
