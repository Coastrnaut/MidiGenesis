# Research: MG-447 Natural-language brief

- **Decision**: Keep free text and structured fields separate in one versioned record; the structured fields override
  what the text says. **Rationale**: S800 (structure prompts so instructions, context and inputs are not confused);
  S327 (steering tools give novices predictable control next to free generation). **Alternatives**: free text only
  (unpredictable planning), form only (loses the musician's own words).
- **Decision**: Typing marks a draft dirty; the 10 s periodic checkpoint and close store it; the explicit start action
  stores it at once and only then dispatches. **Rationale**: S641 (automatic saving while working), autocreator.md
  section 5 item 1 ("commit user brief ... before a request") and item 4 (10 s checkpoint). **Alternatives**: write per
  keystroke (needless writes), save only on start (loses typing on crash).
- **Decision**: Dispatch requires a ticket proving the stored content hash. **Rationale**: makes "saved before any
  dispatch" a precondition testable with a counting dispatcher. **Alternatives**: a boolean "saved" flag (can go stale
  after the next keystroke).
- **Decision**: Artist references are stored as typed but refused at start. **Rationale**: MG-249 detector and the
  constitution (no artist imitation); deleting user text silently would lose work.
