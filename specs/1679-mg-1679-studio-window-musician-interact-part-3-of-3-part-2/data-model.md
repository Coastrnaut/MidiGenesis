# Data model: Energy target candidate

**EnergyCandidate** (core): `section` (index), `label`, `startBar`, `endBar` (half-open), `before`, `after`, `target`
(0..1 relative), `velocityFactor` (>= 1), `splits` (count), `song` (the candidate Composition), `fingerprint` (of the
song it was made from).

Validation: `after > before`; every bar's raw value in `song` <= the busiest raw value of the source song; notes outside
[startBar, endBar), on locked tracks, locked notes and region-locked notes unchanged; `orch::lockViolations(source,
song)` empty.
