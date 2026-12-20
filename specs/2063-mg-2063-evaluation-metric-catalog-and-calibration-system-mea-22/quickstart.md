# Quickstart: MG-2063

```text
ctest --preset agent-ninja-release -R "^analysis\.(voice_pairs_tracks|closing_tonic_section|all_lead_tracks|chromaticism_weighted)$|^core\.metrics_identity_w1$"
```

Expected: each `research_metrics_check: OK (<case>)`; each case also prints the old id's (failing) value beside the v2
value; identity OK.
