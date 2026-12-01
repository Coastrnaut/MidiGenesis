# Contract: stress-case catalogue and tool

API: see plan.md "Design (interfaces)". Error codes: `stress.notes`, `stress.bars`, `stress.unknown_case`.
Guarantees: same name -> same fingerprint on every build and platform; exact total and per-track counts; capacity of
each track's note vector equals its count; `stressSong` output is unchanged for existing callers.

Tool `stress_fixture_tool`: `list`, `measure [--reps N]`, `write CASE FILE [--overwrite]`; exit 0 ok, 1 failure,
2 usage/unknown case, 3 FILE exists without `--overwrite` (file untouched).
