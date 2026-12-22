# Research: MG-2693

- Decision: a separate census program rather than a new mode of r6_cli_parity_check. Rationale: the census must be
  independent of the map check's own reading code; a second program reads the sources again. Alternative: reuse
  modeMap's sets (not independent; rejected).
- Decision: test names are read statically from parity.cmake. Rationale: no nested ctest run inside ctest; the
  registration file is the source. Alternative: `ctest --show-only` in a cmake -P wrapper (slower, platform paths).
- Decision: dry-run cases from a static scan of the repeat check source. Rationale: the cases are code, not data; the
  parity map already uses static scans. Alternative: exporting the list from the check (changes MG-732 output).
- Decision: the per-command plant is a seed offset in the plan-apply direct call. Rationale: one input change, the CLI
  side untouched, deterministic. Alternative: altering an expected hash (would not exercise the comparison).
