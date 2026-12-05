# Round 4 activation (MG-582)

The owner started Round 4 (AI-first studio) in chat on 2026-12-01 with the plan `docs/lab/engineering/rounds/round4/round4-plan.md`
(MG-582..MG-610). Baseline [fbfda16](https://github.com/Coastrnaut/MidiGenesis/commit/fbfda16b65e1ec5d287486946077a092e0eec02a):
581 records, 579 pass, 2 blocked (owner holds MG-010 and MG-135).

## What MG-582 changed

- The Round 3 AutoCreator is archived byte for byte as `docs/lab/engineering/rounds/archive/autocreator-round3.md` (same committed bytes as
  `autocreator.md` at fbfda16). The root `autocreator.md` is now the Round 4 specification: owner decisions, baseline,
  design principles, the cumulative rules still in force, gate targets, the feature index and the 29 owner entries
  with their Spec Kit prompts. Only the heading separator changed (`-` to the em dash used by every earlier plan, so
  the cumulative parsers read it); `scripts/round4_migration_check.py` proves the entries equal the owner plan.
- `docs/lab/engineering/rounds/round4/ledger-append.json` is the provenance manifest of the 29 records the extend appends (all pending,
  generated from the plan with `python scripts/ledger.py extend --round 4 --write-manifest`).
- `scripts/ledger.py` reads four plan documents and validates the ledger against the plan prefix its newest round
  block declares: before the extend the ledger holds MG-001..MG-581 and MG-582..MG-610 are "planned, not appended";
  after it, `round4` declares 581 + 29 = 610.
- The Round 3 migration audit reads the three archives and audits MG-001..MG-581 only; the research review reads the
  section-3 table from the Round 3 archive; final reconciliation takes Round 3 definitions from the archive and the
  Round 4 plan from `autocreator.md`; the Round 3 handoff check covers MG-001..MG-581; the owner review title and the
  evidence index per-round table switch to Round 4 once the ledger declares it. Nothing generated changes before the
  extend.
- Round 4 real-validation sub-gates (lead defaults, reversible before the extend; change `REAL_GATES` and regenerate
  the manifest together): MG-607 approved real Claude and local Qwen connect run within the owner spend cap;
  MG-608 owner Narrator checks; MG-609 owner visual review of native screenshots.

## Lead: apply the extension (once, on clean main)

The agent never writes `.autonomy/ledger.json`. After merging MG-582 and committing, run:

```powershell
python scripts/ledger.py extend --round 4 --dry-run     # would append 29 records (MG-582..MG-610)
python scripts/ledger.py extend --round 4               # 29 records appended; 581 prior records unchanged
python -I scripts/feature_evidence.py
python scripts/ledger.py owner-review --write
python -I scripts/final_reconcile.py write
python -I scripts/round4_migration_check.py check       # round4 migration: OK (extended)
git add .autonomy/ledger.json docs/lab/engineering/reports/feature-evidence.md docs/lab/engineering/rounds/round2/owner-review.md docs/lab/engineering/release/final-reconciliation.*
git commit -m "ledger(round4): append MG-582..MG-610 pending (ledger.py extend --round 4)"
```

The extend refuses (exit 1, nothing written) if the ledger already declares `round4` or holds a Round 4 ID, if the
prior records are not exactly MG-001..MG-581, if the repository ledger has uncommitted changes, if the plan's Round 4
IDs are missing, duplicated, out of order or have unknown or later predecessors, if the records differ from the
manifest, or if the result fails validation. It records `round4.baseline_revision` (HEAD) and
`round4.baseline_records_sha256` (digest of the 581 prior records); the Round 4 audit reproduces both from git.
After the extend, record MG-582 like any feature (its spec directory already exists).
