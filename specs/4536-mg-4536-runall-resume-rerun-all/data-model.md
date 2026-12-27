# Data model: MG-4536

- **plan.json** (existing, written by run-all): object; `rerun_all`: boolean (absent in old folders = false).
  Read on resume; never rewritten when the resume is refused.
- **resume.json** (existing): `reused`, `rerun`, `removed`, `first_rerun`. On a successful resume of a stopped
  `--rerun-all` run: `plan` and the finished entry in `reused`; the finished entry's folder not in `removed`.
- **run summary** (stdout and summary file, existing): `rerun_all` equals plan.json's value.
- **Refusal** (stdout JSON error, existing shape): exit 7, `code` `evidence.refused.plan_unreadable`.
