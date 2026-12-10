# Quickstart: MG-1009

From the slot root, after a build through the build token (agent-ninja-release):

```
ctest --preset agent-ninja-release -R "^governance\.r8_(baseline_|timing_summary|coverage_denominator)" -j 4 --timeout 900
```

Expected:

- `governance.r8_timing_summary_selftest` and `governance.r8_coverage_denominator_selftest`: `self-test: OK`.
- `governance.r8_baseline_timing_fixture` / `governance.r8_baseline_coverage_fixture`: planted manifests give the
  expected medians and exclusions, the cross-host comparison is refused; the planted catalog and JUnit give
  registered = passed + failed + skipped + not run, the planted uncatalogued test is a defect.
- `governance.r8_baseline_repeatable`: five cases `match`; the planted different-build record is refused; the planted
  event-hash change is a `mismatch` on that case only.

No timing sample of the product is taken (planted manifests only); product samples come after the paid window, in a
quiet window, with the MG-1008 runner.
