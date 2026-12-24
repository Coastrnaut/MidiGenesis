# Contract: the hold before each start (MG-4462)

Order of checks for each song of a Claude Code arm: gate (STOP/PAUSE files, consent, caps, usage reading, hold) -> program check (MG-4116) -> Offline -> hold -> start.
A hold at either look: nothing started; the run stops for `cli.usage.extra_usage` (exit 5) and pauses for every other hold code, `cli.usage.state_unreadable`
included (exit 4), the same at both looks; the line names the code and the hold's text (its end time for extra usage) and "nothing was started".
Command line and studio use the same hold reader.
