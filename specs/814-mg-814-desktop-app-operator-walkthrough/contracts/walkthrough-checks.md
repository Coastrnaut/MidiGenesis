# Contract: walkthrough checks (MG-814)

- `cmake -DPYTHON=... -DREPO=... -DWORK=... [-DWS=...] -DDOC=<desktop-app.md> -P
  tests/r6/operator/walkthrough/<desktop_walkthrough|no_settings>.cmake` prints `error: <rule>: <where>: <text>` per
  finding and ends with `r6_operator_desktop_walkthrough: OK (...)` or `r6_operator_walkthrough_no_settings: OK (...)`,
  or a FATAL_ERROR; each runs planted copies and requires their defects to be reported.
- CTest: docs.r6_operator_desktop_walkthrough, docs.r6_operator_walkthrough_no_settings (label docs).
