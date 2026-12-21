# Contract: test registrations after MG-1200 (8-shard layout; 4-shard fallback in brackets)

> Scope amendment 2026-12-21 (spec.md, lead decision): the journal family is out of scope, retired by cf1b87619f. Everything
> here about governance.r6_journal_*, KPT-* and JAT-* is the record of the design built in 43c1f1a30f, not a requirement.

| Test | Command (args after the runner) | Properties |
|---|---|---|
| governance.r6_journal_reference (new) | `r6_journal_reference <hb args> --out <fixture dir>` | LABELS governance; FIXTURES_SETUP r6_journal_reference; TIMEOUT 900; pass `r6_journal_reference: OK`; fails on a bad KPT-005 verdict |
| governance.r6_journal_kill_points | `r6_journal_kill_points <hb args> --shard 1/8 [1/4] --fixture <dir>` | LABELS governance; FIXTURES_REQUIRED r6_journal_reference; PROCESSORS 2; TIMEOUT 3600; pass `r6_journal_kill_points: OK` |
| governance.r6_journal_kill_points_2 .. _4 | `--shard 2/8..4/8 [2/4..4/4]` | as above; `_3` RUN_SERIAL (MG-1197 reason), the only serial shard; `--shard 3/8` = old shard 3's 15 points |
| governance.r6_journal_kill_points_5 .. _8 (new; not in the 4-shard fallback) | `--shard 5/8..8/8` | as above; all parallel (no RUN_SERIAL) |
| governance.r6_journal_kill_points_9 (only if `_3` exceeds ~170 s) | `--shard 3b/8` (with `_3` = `3a/8`) | RUN_SERIAL; each at most ~85 s |
| core.platform_run_command_threads (new) | 4 threads, each a child with its own cwd and env value | LABELS core; Qt-free; pass `platform_run_command_threads: OK` |
| governance.r6_journal_atomic | `r6_journal_atomic <hb args> --fixture <dir>` | as today plus FIXTURES_REQUIRED r6_journal_reference |
| cli.r6_studio_script_kill_census | `r6_studio_script_kill_census <root> <work> --songs 1-6` | as today (pass, TIMEOUT 1800, ENVIRONMENT) |
| cli.r6_studio_script_kill_census_2 .. _4 (new) | `<root> <work_N> --songs 7-12 / 13-18 / 19-24` | same properties, own work dir |
| cli.r6_studio_catalog_sufficiency | unchanged command | unchanged properties |

Output kept: every assertion id (KPT-000..006, KPT-SC-1..5, JAT-000..007), the census summary line format (per shard),
catalog's `examples:`, `invalid inputs:`, `schema-only ablation:` lines and EXPECT messages. Added lines:
`shard K/N: ...` (as today), census `songs A-B`, catalog `shell examples: N`, `workers: 4`.
