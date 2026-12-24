# Implementation Plan: Each song of a batch asks the usage hold again right before its start (MG-4462)

**Branch**: `spec/t1-parts` (part F) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

The factory's Claude Code route gets the login's usage hold as a fact (`FactoryCliRouteFacts::usageHold`) and asks it in its last check before the start
(`beforeStart`, after the program check). The command-line host installs it from the same reader the studio uses; the studio's Run page passes its existing hold.
The gate's own check runs also with `--auto-usage`.

## Technical Context

**Language/Version**: C++20. Route and host in Qt (src/qt/factory_cli_route.cpp, src/cli_ws/factory_host.cpp); gate in mg_core (src/ai/factory/factory_run.cpp).
**Primary Dependencies**: none new.
**Storage**: none new; the hold reads the login's usage state and notes as `CliStudioRoute::storedUsageHold` (src/qt/cli_studio_route.cpp:1060-1092).
**Testing**: `cli.factory_hold_before_start` (new, mg_qt_tests over `midigenesis_ws` with the fake program and a test-written extra-usage mark);
`gui.factory_run_page_hold` (new, offscreen).
**Constraints**: never read Claude Code's credentials; never the real `claude`; unknown state is a hold.

## Constitution Check

- Money: refuses sends only. No resend, no switch. Credentials untouched (CLAUDE.md, CLI amendment 2026-12-13). PASS.
- Qt-free core: the gate change is in mg_core and uses the existing `opt.usageHold` callback. PASS.

## Design

1. `FactoryCliRouteFacts` (include/midigenesis/qt/factory_cli_route.h) gains `std::function<std::optional<Error>()> usageHold` (unset: no hold, the mock and tests).
2. `CliSender::send`: `cfg.run.beforeStart` asks Offline (today), then `usageHold`; a hold gives `makeFailure(PolicyRefused, code, message)`; the runner maps
   `cli.usage.extra_usage` and the unreadable code to a stop, as the gate does (:1064).
3. `factoryHostRoutes` (src/cli_ws/factory_host.cpp:46): for a real `cli` arm installs a hold reading the login's usage state through the same function the studio
   route uses (a shared free function made from `storedUsageHold`'s body, so both read one way); with `--fake-claude` the folder comes from the test's environment.
4. RunOptions: the factory host also sets `ro.usageHold` to the same function (factory_batch_cli.cpp); the gate condition `!opt.usage && opt.usageHold` becomes
   `opt.usageHold`.
5. Studio: `studio_shell.cpp:1539-1542` passes the same function into the route facts it builds for the Run page.

## Same place, other ids

MG-4321 (studio route's AC-3; the shared free function serves it too), MG-4573, MG-4562, MG-4574, MG-4227, MG-4198, MG-3929 amendment 001.

## Project Structure

```text
include/midigenesis/qt/factory_cli_route.h, src/qt/factory_cli_route.cpp   the fact and the check
src/qt/cli_studio_route.cpp (+ .h)                                       the shared hold reader
src/cli_ws/factory_host.cpp, src/cli/factory_batch_cli.cpp                command-line wiring
src/gui/studio_shell.cpp                                                  studio wiring
src/ai/factory/factory_run.cpp                                            gate condition
tests/cli/factory/test_factory_hold_before_start.cpp, tests/gui/test_factory_run_page_hold.cpp (new)
```

## Complexity Tracking

None.
