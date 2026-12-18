# Research: MG-3520

## D1. Read times from the CI logs
- Decision: per run, `gh run view <id> --log` and the ctest line for core.redaction_long_input.
- Rationale: it is the time on the shared runners the item is about; local times are not.
- Alternatives: rerun CI on purpose (rejected: costs runner time; recent runs already give 7-17 samples per system).

## D2. Keep the 600 s limit, do not split
- Decision: no change. Longest 0.69 s (Windows); limit/longest > 800, the requirement is 2.
- Rationale: the 530 s figure predates MG-1031's linear scanner; the test's own Release checks (case 6 < 2 s, total < 30 s)
  already catch a regression long before the CI limit.
- Alternatives: lower the limit to e.g. 60 s (rejected: no ask for it, and the in-test 30 s check covers it); split the
  test (rejected: not needed).
