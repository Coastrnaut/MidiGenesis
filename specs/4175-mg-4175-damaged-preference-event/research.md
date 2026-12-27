# Research: MG-4175

## R1 Leave out or fail?
- Decision: leave a damaged entry out, name it with a reason, and keep the readable ones.
- Rationale: the store is append-only, so a failing read is permanent; MG-504's "reported, not hidden" is kept by naming
  the entry in the summary and the panel.
- Alternatives: fail as today (blocks for good); skip silently (hides it, against Principle VI).

## R2 Does a reset retire damaged entries?
- Decision: yes, a reset clears the window of both; it is accepted when only damaged entries are in it.
- Rationale: AC-2; reset is the person's way out.

## R3 Reset record
- Decision: add `retired_damaged` to the payload only when above 0.
- Rationale: other resets are written as today (SC-005); readers ignore unknown fields.

## R4 Person's way
- Decision: the preference panel offscreen (no CLI command records or resets choices).
