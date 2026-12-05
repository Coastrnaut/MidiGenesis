# Research: MG-644 Round 6 tooling bootstrap

- **Decision**: archive source c74d5ff2:autocreator.md. **Rationale**: the last content change of the active plan; the move commit 21919cf9 kept blob b052a384. **Alternatives**: HEAD path (same bytes, but the path moved; the revision is the stable reference).
- **Decision**: proposal-only keys as `R6 proposal <key>: <value>` notes plus `R6 id:`. **Rationale**: Clarification Q1; one line each; prefix lets the owner review ignore them. **Alternatives**: id map only (rejected by Q1).
- **Decision**: LF-normalized sha256 for experiments-r6.md and the proposal. **Rationale**: the committed id map recorded the CRLF working-copy hash (ec0580cd...) while the committed text hashes to 8e5132c0...; only the normalized hash is checkout-independent. **Alternatives**: raw bytes (differs per checkout).
- **Decision**: notes built from the id map at extend time, not from the plan text. **Rationale**: the id map already carries every proposal-only key; the plan parser stays unchanged.
- **Decision**: the Round 5 audit's fifth document is labelled `round5` and falls back to the active plan without the archive (MG-612 pattern for Round 4).
