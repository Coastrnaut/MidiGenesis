# CLI contract: scripts/round3_migration_check.py

```text
python -I scripts/round3_migration_check.py check
    [--ledger PATH]             default .autonomy/ledger.json
    [--manifest PATH]           default docs/round3/ledger-append.json
    [--baseline-ledger PATH]    default: git show 2aa68f9:.autonomy/ledger.json
    [--activation-ledger PATH]  default: git show de63700:.autonomy/ledger.json
    [--baseline-rev REV]        default 2aa68f9010aff5d81500ea148ff8e408392b360b (used when --baseline-ledger absent)
    [--activation-rev REV]      default de63700c063321275f2438b0f6ac4f28ac1b3232 (used when --activation-ledger absent)
    [--plans R1 R2 ACTIVE]      default: docs/archive/autocreator-round1.md docs/archive/autocreator-round2.md autocreator.md
    [--migration-note PATH]     default docs/round3/migration.md (must name each documented wording edit)
    [--no-validators]           skip baseline_check.py check and ledger.py validate (for temp copies)
```

Output lines (stdout):

```text
ids: ledger 581 MG-001..MG-581 contiguous
ids: plans 581 contiguous (round1 136, round2 165, active 280)
historical: 301 records, N unchanged, K allowed, 0 not accepted
round3: W documented manifest wording edit(s) since activation   (only when W > 0)
allowed: MG-NNN <reason>                    (one per allowed difference, incl. documented manifest wording edits)
round3: 280 records match the current manifest (activation snapshot plus documented edits); identity and plan fields match
validators: baseline_check ok; ledger validate ok      (or "skipped")
FAIL: MG-NNN <field>: <message>             (one per problem)
round3 migration: OK (T.Ts)
round3 migration: FAILED (N problems)
```

Exit codes: 0 OK, 1 problems found, 2 unreadable input or unavailable git revision (also printed as `FAIL:`).

Python API (for tests): `audit(ledger: dict, manifest: dict, baseline: dict, activation: dict, plans: list[tuple[str, str]], note: str = "") -> Report`
where `Report` has `problems: list[str]`, `allowed: list[str]`, `info: list[str]`.
