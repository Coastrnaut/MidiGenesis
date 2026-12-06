# Round 5 activation (MG-612)

The owner approved Round 5 (full songs and albums with Claude and Qwen) in chat ("approve round 5") with the plan
`docs/lab/engineering/rounds/round5/round5-plan.md` (MG-612..MG-643). Baseline
[52df08b](https://github.com/Coastrnaut/MidiGenesis/commit/52df08b1b2bd600f575e106e574e605f1cc2ab13): 611 records
(MG-001..MG-611, the Round 4 owner amendment MG-611 included), 609 pass, 2 blocked (owner holds MG-010 and MG-135).

## What MG-612 changed

- The Round 4 AutoCreator is archived byte for byte as `docs/lab/engineering/rounds/archive/autocreator-round4.md` (same committed blob as
  `autocreator.md` at 52df08b, which is also the blob at the owner's later plan commit 149f07e). The root
  `autocreator.md` is now the Round 5 specification: owner decisions, baseline, design principles, the cumulative
  rules still in force (with the Round 4 additions: online-offer default, one-step connection, role tool sets,
  workspace layout), gate targets, the feature index and the 32 owner entries with their Spec Kit prompts. Only the
  heading separator changed (`-` to the cumulative em dash); `scripts/round5_migration_check.py` proves the entries
  equal the owner plan.
- `docs/lab/engineering/rounds/round5/ledger-append.json` is the provenance manifest of the 32 records the extend appends (all pending,
  generated with `python scripts/ledger.py extend --round 5 --write-manifest`).
- `scripts/ledger.py` reads five plan documents; the extend is one implementation configured per round
  (`ROUNDS = {4: ROUND4, 5: ROUND5}`), so `extend --round 4` keeps its behaviour for history and fixtures. The declared
  scope is the total of the newest round block; the Round 4 owner amendments count only while `round4` is the newest
  block (with `round5`: 611 + 32 = 643). `amend-round4` is refused once `round5` is declared.
- Round 4 checks read the Round 4 archive: the Round 4 migration audit (records after MG-611 are accepted only with a
  `round5` declaration), the final reconciliation (Round 4 row and summary MG-582..MG-611, Round 5 plan entries
  reported as planned until the extend), the Round 4 handoff check (MG-582..MG-611; later records are information
  lines). The owner review title, the evidence index round rows and a `round5` release readiness area switch once the
  ledger declares Round 5. The research register accepts Round 5 IDs. The ledger's existing `round4` block (plan
  `autocreator.md`) is history and is never rewritten.
- Round 5 real-validation sub-gate (lead default, reversible before the extend; change `REAL_GATES` and regenerate the
  manifest together): MG-642 approved real Claude and local Qwen song and album production run within a new owner
  spend cap. It stays pending, or blocked, until the owner sets the cap.

## Lead: apply the extension (once, on clean main)

The agent never writes `.autonomy/ledger.json`. After merging MG-612 and committing, run:

```powershell
python scripts/ledger.py extend --round 5 --check-manifest   # manifest up to date (32 records)
python scripts/ledger.py extend --round 5 --dry-run          # would append 32 records (MG-612..MG-643)
python scripts/ledger.py extend --round 5                    # 32 records appended; 611 prior records unchanged
python -I scripts/feature_evidence.py
python scripts/ledger.py owner-review --write
python -I scripts/final_reconcile.py write
python -I scripts/round5_migration_check.py check            # round5 migration: OK (extended)
git add .autonomy/ledger.json docs/lab/engineering/reports/feature-evidence.md docs/lab/engineering/rounds/round2/owner-review.md docs/lab/engineering/release/final-reconciliation.*
git commit -m "ledger(round5): append MG-612..MG-643 pending (ledger.py extend --round 5)"
```

The extend refuses (exit 1, nothing written) if the ledger already declares `round5` or holds a Round 5 ID, if the
prior records are not exactly MG-001..MG-611, if `round4` is not declared, if the repository ledger has uncommitted
changes, if the plan's Round 5 IDs are missing, duplicated, out of order or have unknown or later predecessors, if the
records differ from the manifest, or if the result fails validation. It records `round5.baseline_revision` (HEAD) and
`round5.baseline_records_sha256` (digest of the 611 prior records); the Round 5 audit reproduces both from git.
After the extend, record MG-612 like any feature (its spec directory already exists).

If the owner edits `docs/lab/engineering/rounds/round5/round5-plan.md` before the extend, regenerate section 7 of `autocreator.md` and the
manifest from it (`extend --round 5 --write-manifest`); the Round 5 audit fails on any drift until both match.
