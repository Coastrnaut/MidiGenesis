# Contract: archive export in long folders

- `studio export --format archive` and `exportArchive`: same request, same report fields, same error codes.
- New guarantee: with a target folder of 200+ characters whose target path is itself within the platform limit, the
  export and its read-back succeed on Windows; no temporary file remains.
- Unchanged: short folders use the staging folder beside the target.
