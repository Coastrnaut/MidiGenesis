# Quickstart: MG-4999

Build mg_qt_tests, mg_studio_tests (or the gui test target that holds test_cli_send_preview) and mg_core_tests
(fake_claude_cli), then:

```text
ctest -R "^(backlog\.mg4999\.|backlog\.mg4067\.)" -j 8 --timeout 900
```

Expected: all pass; the long test takes about 15 s (three lines, 5 s apart, idle and wall scaled to 20 s).
