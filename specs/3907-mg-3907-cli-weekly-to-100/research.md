# Research: MG-3907

## R1. Where the 79% lives

- Decision: change the single constant `kCliWeeklyStopPercent` (cli_send_guard.h) to 100 and rewrite every hard-coded
  "79%" text found by `grep -rn -E "79(\.0)?%|kCliWeeklyStopPercent" src include tests docs`.
- Rationale: both guards (studio `decideSend`, factory `checkUsage`) compare against the constant; the factory batch
  guard line and the factory ask view print it; only message strings, the settings panel, the send preview, the route
  consent wording and two docs hard-code 79.
- Alternatives: a settable stop (rejected: out of scope, the owner asked for 100%); removing the weekly rule (rejected:
  at 100% the account has nothing left and a send would only fail at the provider).

## R2. Gated spec folders that name 79%

- Decision: leave specs/3588, 3656, 3662, 3769 and others unchanged; this folder records the change.
- Rationale: CLAUDE.md, "never edit a gated feature's specs/ folder after its gate".

## R3. Tests

- Decision: where a test planted 79% to show a stop, plant 100% for the stop and add 78/79/95/99 as sends (core guard
  check; factory run check); the factory CLI test uses a 100% weekly report for the stop and a 99% report for a send.
  Qt studio-route and proof-D tests assert the new wording.
- Rationale: FR-007; no other assertion changes.

## R4. Parallel processes test

- Decision: a new mg_qt_tests program `factory_parallel_processes` (CTest `factory.parallel_processes`) driving
  `midigenesis_ws factory run --auto-usage --fake-claude <mg_core_tests>` in N QProcess children at once, each with its
  own run folder, pool and FAKE_CLAUDE_RECORD.
- Rationale: matches the existing `cli.factory_auto_usage` pattern (MG-3773 AC-4 already runs two at once); the fake
  opens no connection; API-key and credential variables are removed as there.
- N = 20 rule: added in the same test when N = 5 completes in under 15 s; the measured time is recorded in tasks.md.
- Alternatives: a CMake -P script launching processes (rejected: CMake cannot start processes concurrently with
  bounded waits as easily as QProcess).
