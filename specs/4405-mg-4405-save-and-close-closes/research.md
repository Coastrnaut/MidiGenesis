# Research: MG-4405

**Who writes the record of a normal close.** Decision: only the window's closing. Rationale: the next start reads the newest record of the
branch (`src/workspace/startup_recovery.cpp`); a record written before the window is gone can be false. Alternative: keep the close record
and write a "still open" record when the window stays open. Rejected: a crash in between is told wrong.

**Which record Run controls write.** Decision: a "stage" checkpoint. Rationale: Pause and the autonomous run write the same kind at a
stopping point. Alternative: none at all. Rejected: MG-459 promises a saved point with what was open.

**Typed text.** Decision: read the newest checkpoint before pausing and copy its text when it belongs to the same version. Rationale: Pause
writes a checkpoint without text, and the next start reads only the newest one. Text of an older version isn't copied: it may already be
part of the newer version.

**When to close.** Decision: after the button's signal has returned. Rationale: closing destroys the bar's window. Alternative: close inside
the signal. Rejected: the bar would still run code after its window is gone.
