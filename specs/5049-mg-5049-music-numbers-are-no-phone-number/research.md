# Research: MG-5049

- **Decision**: small groups with spaces only are music. **Rationale**: scale degrees, MIDI notes below 100 and accent patterns are written
  so. **Alternative**: look for words such as "degrees" or "notes" near the run; it misses "riff: 1 5 6 4 1 5 6 4".
- **Decision**: five or more pairs that start with 0 stay flagged. **Rationale**: some countries write phone numbers so; a MIDI note or a
  degree doesn't start with 0. **Alternative**: drop them too; a real number would be sent without a question.
- **Decision** (ruling 529, 2026-12-29): exactly four pairs stay flagged. **Rationale**: Danish and Norwegian numbers are written so, and
  today they are asked about. **Alternative**: let them through as MIDI notes; a real number would be sent without a question.
