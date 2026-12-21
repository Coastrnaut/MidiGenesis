# Quickstart

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0504\.ac02|core\.portable_math|governance\.portable_math_calls|regression\.x)"
```

Expected: all pass; the note table prints the number of rows and `0 different`. The same tests run in the Linux and macOS CI.
