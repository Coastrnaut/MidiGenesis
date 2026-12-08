# Data model: MG-978

## Fixture manifest (`tests/r6/eNN/fixtures/manifest.json`, schema `mg.r7.entry_fixtures/1`)
| Field | Rule |
|---|---|
| `entry` | `E01`, `E07`, `E44`, `E51`, `E42`, `E47` |
| `files[].path` | relative to the entry folder; no absolute path, no `..`, never holdout path text |
| `files[].sha256` | lowercase hex; the test refuses a fixture whose bytes differ |
| `files[].class` | `D`, `S`, `P` or `I` (section 1.3) |
| `files[].origin` | `registry:<id>` for real-shaped (row in recorded-fixtures.json), `planted:<base>:<edit>` for P, `intermediate:<what>` for I |
| `files[].call_kind` | studio call the file stands for (for example `analyze --all`, `auto log`) |

Validation: every file in fixtures/ is listed; every P file names its base real-shaped fixture; no I file is an outcome.

## Planted run folder (built at test time)
`steps.json` (`mg.entry.steps/1`, run_id, entry, context, units, calls), `recorded/call-NNNN.json`, `recorded/index.jsonl`
(run id, call number, path, sha256, argv, exit), `manifest.json` (run id, mode, recorded block, overrides block in test
mode). Variant set per MG-975 kit: base, unlisted, hash_mismatch, other_run_id, missing, no_manifest, extra_call,
reordered_call, missing_field(key), malformed_output, wrong_count.

## Case log line
`case=<entry>/<id> kind=<baseline|planted|mutation> old=<pass|fail> new=<pass|fail> agree=<yes|no>`

## Assertion map (`evidence/assertion-map-eNN.md`)
MG-966 format plus MG-975 kind `unneeded`; header states the old count on main and the counting rule (`expect(`, `assert`,
`check(` sites; the Sim `check` stub listed with kind `unneeded: fake studio stub`).

## Residual file (`tests/r6/eNN/residual_eNN.py`)
`python -I residual_eNN.py --evidence <exe>`; constants from `mg_evidence entry describe --entry ENN` only; one
`check(id, cond, msg)` per assertion; prints `residual_eNN: OK checks=<n>` on zero failures.

## State
Old test (oracle) -> new test added beside it (both run in the mutation run) -> proof committed -> old test deleted in the
same change.

## MG-978 additions

- **Class I record (E42)**: `{record_id, verdict}` with verdict `identical` or `different` only; written under
  `out/r7-equiv/e42/` (gitignored), never committed; no values, flags, counts, rates, intervals or outcomes.
- **Class P pin (E42)**: fixture manifest rows carry `old_commit` and `old_sha256` of the old test's plan_text fixture; a
  planted plan_text whose sha256 differs is refused by check block 1.
- **Ruling plants**: E44 `c29-missing-own_engine`, `c29-missing-notes_sha256`, `c29-label-collapsed`,
  `c29-label-kept-declared`; E51 `kappa-pe1`, `kappa-no-pairs`; E42 `pair-fields-registered-mode`.
