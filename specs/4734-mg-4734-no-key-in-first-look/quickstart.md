# Quickstart: MG-4734

```text
ctest --preset agent-ninja-release -R "^(test_mg4734_first_look_no_key|test_local_detect|test_ai_settings_page|test_ai_connection_e2e)$"
```

Expected: all pass. The first test prints what each listener saw; the key value is replaced in that print.

By hand: store a key for `127.0.0.1:1234`, require a key in LM Studio, open the AI settings. The page names the server; press the button; the
model is offered; press again to use it.
