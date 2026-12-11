# Contract: metamodel rule check

Called by the MG-1172 docs command as `python -I manual/_env/docs.py rules`, which runs
`manual/_env/rules.py --needs build/manual/html/needs.json` (after the docs build) and `manual/_env/rules.py --fixtures`. The standalone call is a development
aid only.

## Options
- `--metamodel FILE` (default `manual/metamodel/metamodel.toml`)
- `--records DIR`: check every `records.toml` file under DIR (fixtures).
- `--needs FILE`: check the records export written by the docs build (the real manual).
- `--fixtures`: check each folder under `manual/metamodel/fixtures/` against its `expected.txt`.

## Exit codes
- 0: no findings (records) or every fixture behaved as expected (fixtures).
- 1: findings, or a fixture that did not behave as expected.
- 2: bad option, unreadable metamodel, or a metamodel that breaks its own shape (for example a link naming an unknown
  type).

## Rules (each finding names one)
`missing-field`, `unknown-type`, `unknown-link`, `link-endpoint`, `link-count`, `cycle`, `duplicate-id`,
`duplicate-alias`, `id-form`, `alias-form`, `level`, `category`, `lifecycle`, `supersede-target`. A `req` verified only
by `exploratory` tests is a notice `unverified`, not a finding.

## Output
One line per finding: `<file>: <record>: <rule>: <plain message>`; then `N findings` or `fixtures: N of M as expected`.
`expected.txt` holds either `pass` or one line `fail <rule> <record>` per expected finding.

## Never
Reads only the metamodel and the given folder; never reads `out/`, any path holding `holdout`, the ledgers or
`specs/`; writes nothing.
