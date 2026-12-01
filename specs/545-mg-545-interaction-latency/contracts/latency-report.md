# Contract: interaction_latency_bench and interaction_latency_check.py

```text
interaction_latency_bench --out FILE [--runs R=3] [--clicks N=200] [--drags D=20] [--drags-1m D=3] [--moves M=25] [--cases a,b]
    exit 0 ok, 1 an effect check or run failed, 2 usage, 3 FILE exists (untouched)
python -I scripts/interaction_latency_check.py REPORT [--record | --smoke] | --selftest FIXTURE_DIR
    --record: 3 cases x 5 interactions, runs = 3, Release; --smoke: any subset of cases
    exit 0 "interaction_latency_check: OK rows=<n>", 1 violations, 2 unreadable
```

Rejected: missing row, wrong run count, inconsistent statistics, label on a row the target does not apply to, label
disagreeing with p95_median_ms, effects_verified != samples x runs, personal path text.

Effect checks per sample: a paint event reached the roll (QWidget::render of the roll), click selection equals the
clicked note, a drag is active during moves, the dragged note moved after release, exactly one new version after the
flush, undo restores the note.
