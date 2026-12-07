# Contract: run_experiment.py shared helpers (MG-909)

```text
clean(x) -> x with non-finite floats as None
write(ctx, name, obj) -> None            # (ctx.out_dir / name).write_text(json.dumps(clean(obj), indent=1, sort_keys=True), encoding="utf-8")
S(ctx, *words, _config="release", _program="midigenesis_ws", _request=None, _timeout=300, **options) -> result | None
paired_test(ctx, diffs, *, clusters=None, alternative=None, hl=True, mde_power=None, tost_margin=None,
            resamples=None, seed=None, level=None, alpha=None, reps=None) -> result | None
one_sample_test(ctx, values, mu=0.0, **paired options) -> result | None
proportion_test(ctx, **counts and options) -> result | None    # single k,n[,p0] | paired a,b,c,d | independent k1,n1,k2,n2
one_sided_of(r) -> (p_greater, p_less, method)
shift_of(r) -> {estimate, interval, method, zeros}
mde_of(r) -> (value or bound, note or None)
tost_row_of(field, family, r) -> {field, family, n, estimate, interval90, equivalent, outcome, raw}
read_recorded(run_dir, path, run_id) -> bytes            # raises RecordedRefusal(reason)
Context.recorded(path) -> bytes | None                    # appends the technical-failure line on refusal
call_log_difference(expected, listing) -> None | {position, kind, expected, actual}
```

Options given as None are left out; the studio's registered defaults apply. Statistics helpers call
`midigenesis_studio_core studio stats paired|proportion --data <run>/stats-inputs/NNNN-<command>.json --json`.
