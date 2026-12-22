# Contract: intentional exception bars (MG-2301)

| Case | Result |
|------|--------|
| exception bar < 1, bars < 1, past the song end, reason empty or > 200 bytes, > 16 exceptions | `orch.critique.options`, nothing written |
| resume with exceptions different from the recorded ones | `orch.critique.options`, nothing written |
| measured revision changes a note starting in an exception bar | round recorded with `kept: false`, reason starts `keeps intentional exception bars <a>-<b> (<reason>)`; counts toward stagnation |
| otherwise | unchanged MG-374 behaviour |

Round record JSON: `"exceptions": [{"bar": n, "bars": n, "reason": "..."}]` present only when the loop has exceptions.

Check program `mg_core_tests critique_exception_check <mode>` prints:
- `critique_exception_check: OK keep (<k> kept rounds, exception bars unchanged, rollback named, no-exception records unchanged, resume equal)`
- `critique_exception_check: OK refusals (7 invalid cases, 0 events written)`
- `critique_exception_check: OK planted (passed behaviour caught)`
