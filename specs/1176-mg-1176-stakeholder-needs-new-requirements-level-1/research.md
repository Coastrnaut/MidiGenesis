# Research: Stakeholder needs

## R1. Top-down first, code second
- Decision: write needs from owner words, CLAUDE.md, the constitution, owner decisions and research inputs; use the
  code only in the recovery inventory as a cross-check.
- Rationale: steer 11.8.3 reverse-V method ("not desired merely because it exists"); DOC-V3 warns that recovered
  behaviour may encode bugs.
- Alternatives: bulk import of FR/SC as needs (rejected in 11.10 Q3 option C; that is MG-1177's disposition work).

## R2. Coverage note as a field, not prose
- Decision: optional `coverage = "none yet"` on `need`, checked both ways (missing and stale).
- Rationale: makes the drafted acceptance checkable by the one rule check.

## R3. Workflows and inventory as tables
- Decision: two tab-separated tables beside the needs page.
- Rationale: plain to read and to check line by line; they are structured files, outside the document count.
- Alternatives: workflow records as a new record type (adds to the metamodel's 7 types without need).

## R4. Pilot subsystem
- Decision: MIDI input and output by default; the MGL parser if the Wave 1 consumer audit rules MIDI I/O out.
- Rationale: steer 11.8.4 names both; MIDI I/O is closed, low-risk and has an independent parser for verification.

## R5. Source kinds
- Decision: five prefixes (`owner:`, `claude-md:`, `constitution:`, `research:`, `decision:`) checked by their start.
- Rationale: plain string check, no regular expressions; refuses code-only sources.
