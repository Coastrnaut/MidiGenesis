# Quickstart: MG-1080 validation (mock only)

Through the tokens (see MG-1078 quickstart) with `-R "^^(core\.record_text_bounds^|core\.leak_check^|test_real_validation_leaks^|core\.secret_scan_^|unit\.test_privacy^|test_real_song_production)"`.
Expected: zero findings in recorded requests and in every output file; long-input cases under 2 s.

## Implementation notes (MG-1080 T015, 2026-12-10)

- The mock `fullsong` takes no free-text input: it composes a fixed offline reference song, so titles, track names and
  section names are not inputs a test can plant. The `requests` case plants the values in the aisong brief, the wire
  request (system text, user text, tool result) and, for the fullsong run, registers all 12 planted values as session
  secrets; none may reach any recorded request (SC-001).
- The console scan of the `records` case applies the allow table (path findings only, each with a reason): the test
  run's own temporary output folder. A secret or another path on the same line is never accepted (SC-002).
