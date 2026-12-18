# Research: MG-3665

## R1 Reuse the runner, not a second path
- Decision: call MG-3656's library (plan, consent, run with pilot hold, release, status) in-process from the view.
- Rationale: FR-008 and MG-3661 AC-2 require one runner; the CLI commands are thin wrappers over the same library.
- Alternatives: start `midigenesis factory` as a child process (extra process, harder offscreen tests).

## R2 Parsing the request
- Decision: words split on spaces; the first count token (digits or one..twenty) directly or one word before a known kind
  name; "song"/"songs" optional; the remaining words are the note. Kinds = MG-3653 profile ids.
- Rationale: plain, testable, no regex.

## R3 Pilot
- Decision: min(4, N); `plan --pilot` semantics (MG-3656 FR-017): pilot cells first, then `factory.pilot_hold` until
  release.

## R4 Usage readings
- Decision: before each run step on the CLI route, take an MG-3662 reading when due and write the run's `usage.json`
  (source "claude /usage"); a reader failure pauses with its code.
