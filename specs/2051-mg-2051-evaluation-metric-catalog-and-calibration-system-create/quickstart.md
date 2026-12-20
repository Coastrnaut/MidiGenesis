# Quickstart: MG-2051

```text
ctest --preset agent-ninja-release -R "^core\.(coordination_|metrics_identity_w1)"
```

Expected: `research_metrics_check: OK (<case>)` for onset_alignment (identical parts excess > 0, offbeat parts |excess|
< 0.05, short parts unknown), range_overlap (0, 1/3, 1, unknown), late_surprise (repeated figure late < early, new
pitches late > early, 20 notes unknown), hierarchy_depth (AABA >= 1, no repeat 0, 6 bars unknown); identity OK.
