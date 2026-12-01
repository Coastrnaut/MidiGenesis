# Contract: studio_baseline tool and report checker

## studio_baseline (tests/tools/studio_baseline.cpp)

```text
studio_baseline baseline --out FILE --revision TEXT [--warmup W --reps N] [--journeys a,b,...]
    exit 0 all journeys ok; 1 a journey failed (report still written); 2 usage; 3 --out exists (nothing written)
studio_baseline run JOURNEY WARMUP REPS
    child: prints exactly one line "RESULT <json journey object>"; exit 0 ok, 1 failed (status failed + error)
```

Journeys: `paint`, `edit`, `save`, `open`, `generate`, `playback` (definitions in plan.md). Without `--warmup/--reps`
the adaptive default applies (3/30, or 2/10 if one probe repetition exceeds 1 s). Offline; temp files only.

## perf_baseline_check.py (scripts/)

```text
python -I scripts/perf_baseline_check.py REPORT [REPORT...] [--baseline | --smoke]
    exit 0 valid ("perf_baseline_check: OK n=<reports>"), 1 violations (one "ERROR <file>: <reason>" line each),
    2 unreadable
```

`--baseline` additionally requires build_config Release and reps >= 10 for every journey. `--smoke` accepts any
configuration and reps >= 1. Rejected: missing/duplicate/unknown journey, missing metadata field, p50 > p95 or
p95 > max, bad hash, failed journey, personal-path patterns (`C:\Users\`, `/home/`, `@`).
