# Research: MG-985

- **Decision**: reuse the MG-984 scanner and program in part 2 mode. **Rationale**: one rule set and header map for all
  of mg_core (FR-002, FR-004). **Alternatives**: a second scanner (duplicated rules, drift).
- **Decision**: the note identity uses the seam report's `scoredNotesSha256` / `scoredIdentitySha256`.
  **Rationale**: it is the frozen scored-notes rule (stable onset order per track) that reproduction-rules.md names; it
  is already in mg_core. **Alternatives**: SMF hash (also covers meta events and tempo, not the note identity rule).
- **Decision**: arms are the two engine modes; seeds 1 and 20261203. **Rationale**: boundary-aware is the R6 engine
  change most likely to hit sort ties; 20261203 is the seed used by the Round 6 dev runs; 20 cells keep the test fast.
  **Alternatives**: engine families as arms (x4 cells, little extra coverage of library behaviour).
- **Decision**: a cross-platform mismatch fails the test; no tolerance. **Rationale**: reproduction-rules.md allows no
  tolerance for notes; classification library_unspecified belongs to the fix feature (MG-994..MG-999).
- **Decision**: part 2 allowlist empty. **Rationale**: MG-986 moved src/evolution/campaign.cpp onto the platform seam;
  review finds no platform macro left in part 2.
