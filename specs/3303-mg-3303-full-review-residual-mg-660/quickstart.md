# Quickstart: MG-3303

Build `mg_qt_tests` (token), then:

```
ctest --preset agent-ninja-release -R "^(governance\.network_census.*|provider\.redirect_relay_all_paths|backlog\.cap_0072\..*)$"
```

Expected: the census reports 2 allowed files and managers 1 = manual policy 1; both planted runs say "planted caught";
the Qt test passes with 0 connections to every redirect target and 0 lookups for relay hosts.
