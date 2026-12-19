# Research: MG-3718

- **Positions source.** Decision: exported MIDI named by the sidecar's `midi_sha256`. Rationale: sidecar rows carry
  message ids, not ticks. Alternative: add ticks to the sidecar (changes a recorded schema; rejected).
- **Tolerance.** Decision: ticks per quarter / 8 (0.125 quarter), the locked rules' onset tolerance. Rationale: covers
  the 1-5 tick humanizer jitter seen in MG-3716. Alternative: exact ticks (breaks on every jitter; rejected).
- **Duration in the key.** Decision: required within the same tolerance. Rationale: the brief names lane, onset and
  duration. Consequence: a longer length change is removed plus added.
- **Hook source.** Decision: `--hook-lock` (MG-3687 lock over v1's own sidecar) or plan `hook` ids. Rationale: the lead's
  brief; both name logical ids that only v1's own sidecar resolves. v1's sidecar is rebuilt from the chart with the default
  midi-export credit "MG Chart" so its sha256 equals the lock's.
- **Scope of "never unmeasured".** Decision: `target check` only; `editGates` unchanged without notes. Rationale: the
  section 9 harness compares edits whose hook is checked elsewhere; changing it would alter recorded harness output.
