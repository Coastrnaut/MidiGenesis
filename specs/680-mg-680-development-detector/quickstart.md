# Quickstart: Development detector (MG-680)

From the slot root (Git Bash):

```text
cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release
ctest --preset agent-ninja-release -N -R "^(core\.r6_development_detector)"   # Total Tests: 1
ctest --preset agent-ninja-release -R "^(core\.r6_development_detector)" --output-on-failure
```

Expected: the test prints found counts per transform (all top-voice plantings found by type), inner_voice out of
scope count, refusals, `negative control: 0 occurrences in deleted windows`, and `r6_development_detector_check: OK`.
Report format: [contracts/development-report.md](contracts/development-report.md).
