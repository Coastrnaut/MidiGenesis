# Research: Parameter integrity (MG-653)

## R1 Where values are silently ignored
- Decision: fix `generateDrums` (rhythm_arrangement.cpp:99-163) and the CLI preview/generate parsing (main.cpp).
- Rationale: inventory.md C03-R2 and paper-code-mismatches item 15 cite catalog.cpp:181/247 (density truncation, now warned
  in MGL) and rhythm_arrangement.cpp:112-131 (thresholds); inventory C16-R1 cites the CLI `preview --param` stod path.
  `std::stod`/`std::stoi` accept trailing junk and `stoi("2.5") == 2`.
- Alternatives: changing `density` to round-to-nearest (rejected: changes historical MGL fixtures, MG-621 decision).

## R2 Energy response shape
- Decision: multiplicative velocity factor `1 + 0.5 (e - 0.7)` after jitter, before clamp.
- Rationale: pivot at default keeps default fingerprints; monotone; 0.05 per 0.1 step is >= 1.5 velocity units even on
  ghost notes (30), enough for every grid pair to differ; dynamics are the usual realisation of drum energy.
- Alternatives: more pattern thresholds (still leaves bands identical); probability-based extra hits (changes rng draws,
  churns every hash including the default).

## R3 No-effect detection
- Decision: rerun with the parameter at its default and compare fingerprints (preview only).
- Rationale: exact, engine-agnostic, cheap for previews.
- Alternatives: static declarations of dead ranges (would go stale).

## R4 Rounding rule and strict mode
- Decision: floor, warn, record; `--strict` -> exit 5 (validation), consistent with the existing exit table.
