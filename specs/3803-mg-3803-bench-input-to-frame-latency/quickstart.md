# Quickstart

Build `mg_studio_tests`, then (Qt's bin folder on PATH):

```text
mg_studio_tests input_frame_bench --out <new file>                         on the operator's screen
ctest -R "^backlog\.cap_0315\.ac02_input_to_frame_latency$"                the automated check, without a screen
```

Expected: six lines with input to frame and paint, each with "met" or "MISSED", and "report written". The check ends with
`input frame check: OK`.
