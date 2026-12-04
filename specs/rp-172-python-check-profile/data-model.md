# Data model: RP-172

- **Check**: `name` (CTest name), `script`, `args`, `wrapped` (mg_unittest_parallel.py), `rp166_s` (MG-638 seconds or null).
- **PlainRun** (out/eng-support/rp172/plain.json `<name>.plain`): `wall_s`, `exit_code`, `cmd`.
- **Trace** (`<name>.trace.json`): `wall_s`, `exit_code`, `opens_total`, `opens_unique`, `opens_by_dir`, `most_reopened`, `launches_total`, `launches_by_kind`, `launch_heads`, `listings_total`, `listings_by_dir`, `globs`; companion `<name>.prof` (cProfile) and `<name>.out.txt`.
- **Finding** (report row): `check`, `time_s` (MG-638 and measured), `root_cause`, `evidence` (numbers from Trace/PlainRun), `fix` (script and function), `saving_s`, `acceptance` (verdict condition + ceiling s).
- **CiRun**: `run_id`, `created_at`, `head_sha`, `cause_class` (ps51-vs-7 | timeout | environment | other), `evidence_line`.

Validation: a Finding exists for each of the 21 Checks; `saving_s` = `rp166_s` - projected time (Clarifications); ceiling = projected x 1.5, at least 5 s.
