# Contract: r7_recording_harness and the residual

```text
mg_core_tests r7_recording_harness --midigenesis EXE --studio-core EXE --evidence EXE --python EXE --git EXE --repo DIR
```
- Exit 0 and last line `r7_recording_step: OK (<r> refusals, <c> call-log cases, baseline 3b357b5b3 <verdict>)`.
- Otherwise `FAIL <id>: <message>` lines and `r7_recording_step: FAILED (<k> of <n> checks)`, exit 1.

```text
python -I tests/r6/r7/test_recording_step.py --run DIR
```
- Copies DIR per case into its own temp folder (DIR is not changed).
- Exit 0 and `recording_residual: OK (5 refusals, 2 call-log cases)`; otherwise `FAIL RR-nnn: <message>` lines and
  `recording_residual: FAILED (<k>)`, exit 1.
