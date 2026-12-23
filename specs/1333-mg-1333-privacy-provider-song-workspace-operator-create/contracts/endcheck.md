# Contract: `factory endcheck` and `blockEndCheck` (MG-1333)

## CLI

```text
midigenesis factory endcheck --run DIR [--out FILE]
```

- Prints the `mg.factory.endcheck/1` report (data-model.md) as one JSON line on stdout; with `--out FILE` also writes it
  to FILE (atomic save).
- Exit 0: every check passes. Exit 5: at least one check fails (report printed and written first). Exit 2 with a code on
  stderr: `cli.usage` (no `--run`), `factory.run` (not a factory run folder), `factory.runner_busy` (a live runner holds
  the lock), `factory.endcheck_out` (FILE lies inside DIR).
- Reads files of DIR only; writes nothing in DIR; takes no lock; sends nothing; needs no consent.

## Core (mg_core, Qt-free)

```text
inline constexpr const char* kEndCheckSchema = "mg.factory.endcheck/1";
Result<Json> blockEndCheck(const std::filesystem::path& runDir, std::int64_t now = 0, const Liveness& live = {});
bool endCheckPathAllowed(const std::filesystem::path& runDir, const std::filesystem::path& p);  // the guard before every hash
```

- Errors: `factory.run`, `factory.runner_busy`. A failing check is not an error: it is a report with `pass` false.
- All four checks always run; their order in the report is options, attempts, model_pin, artifacts.
- Hash-only: reply and joined files are read through `sha256File` only.
- A path that resolves outside `runDir` or contains "holdout" in any case is refused with `artifacts.path_refused`,
  never hashed.

## Test names

- `backlog.cap_0047.ac01_automate_paid_block_end_check` (tests/privacy_provider.cmake; program `factory_endcheck_check`):
  clean mock block passes 4/4 and stays byte-identical; planted faults: swapped replies with preserved count, changed
  request hash, changed served model, attempt left sending, status table changed, arbitrary-byte replies (pass).
- `cli.factory_endcheck` (tests/cli/factory_endcheck.cmake): exit codes 0/5/2, `--out` inside the block refused.
