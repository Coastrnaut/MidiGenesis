# Contract: cmake/gate_family_parity.cmake

```
cmake -DPARITY_VS=<VS run folder> -DPARITY_NINJA=<Ninja run folder> [-DPARITY_REPO=<repo>] [-DPARITY_OUT=<file>]
      -P cmake/gate_family_parity.cmake
```

- Run folders are absolute or relative to the current directory; PARITY_REPO (default: the repository containing the
  script) supplies git objects for the source revision.
- Exit 0 and `family-parity: PASS` only when every check passes; exit 1 with `family-parity: FAIL` and each difference
  listed otherwise; refusals (unreadable manifest, revision mismatch, dirty, failed step, wrong family) exit 1 with
  `family-parity: REFUSED <reason>`.
- Report: PARITY_OUT, default `<PARITY_NINJA>/family-parity.txt`. Nothing else is written outside a temporary folder
  under the system temp folder, removed at the end.
- Any other `-DPARITY_*` option is refused, naming it.
