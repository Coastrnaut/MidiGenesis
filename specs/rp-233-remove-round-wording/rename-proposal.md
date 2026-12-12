# RP-234 proposed renames by purpose (proposal only; nothing renamed)

Reader count = tracked files whose text names the path (`git grep -l -F <path> -- . ':!*holdout*'`, research/clean-c
at 8b3b99ccb, 2026-12-12). "Eng" = readers under src/, tools/, tests/, scripts/, cmake/, CMake*, .github/,
docs/lab/engineering/, specs/ or .autonomy/ (each needs engineering's paired change, B26, in the same gated change).
"Frozen" = readers among frozen.json, preregistration or multiplicity_registry files (any such reader means the path
cannot move). Live paths only; folders already allow-listed as dated records go to the RP-237 list.

| Path | Readers | Research | Eng | Frozen | Proposed name | Movable | Reason |
|---|---:|---:|---:|---:|---|---|---|
| docs/lab/round6/ (folder) | 687 | 280 | 407 | 9 | none | no | holds the registration path experiments-r6.md and frozen-named files; only single files can leave |
| docs/lab/round6/experiments-r6.md | 312 | 116 | 196 | 8 | none | no | registration path (tools/ledger/repath.cpp) |
| docs/lab/round6/prompts.md | 157 | 85 | 72 | 0 | none | no | frozen (brief) and gated-spec name in the allow-list |
| docs/lab/round6/tools/ | 165 | 99 | 66 | 5 | none | no | named by frozen records |
| docs/lab/round6/inventory.md | 101 | 70 | 31 | 1 | none | no | named by a frozen record; gated-spec name |
| docs/lab/round6/ledger.json | 47 | 33 | 14 | 1 | none | no | named by a frozen record |
| docs/lab/round6/experiments-path-map.md | 109 | 43 | 66 | 0 | none | no | gated-spec name in the allow-list |
| docs/lab/round6/ledger-proposal.json | 88 | 60 | 28 | 0 | none | no | gated-spec name in the allow-list |
| docs/lab/round6/paper-code-mismatches.md | 101 | 78 | 23 | 0 | none | no | gated-spec name in the allow-list |
| docs/lab/round6/round6-plan.md | 83 | 50 | 33 | 0 | none | no | gated-spec name in the allow-list |
| docs/lab/round6/e17-transition-variants/ | 44 | 32 | 12 | 0 | none | no | its manifest.sha256 is a gated-spec name |
| docs/lab/round6/power-recheck.md | 42 | 32 | 10 | 0 | docs/lab/experiments/power-recheck.md | yes | live note; 10 engineering readers re-pointed in B26 |
| docs/lab/eng-support/r5-traceability.md | 26 | 14 | 12 | 0 | none | no | gated-spec name in the allow-list |
| docs/lab/idea-inventory/parts/a-round8-round7/ | 12 | 12 | 0 | 0 | parts/a-master-plan-platform/ | yes, low value | inventory record folder; 12 research readers in the same inventory |
| docs/lab/idea-inventory/parts/d-round6-docs/ | 8 | 8 | 0 | 0 | parts/d-experiment-docs/ | yes, low value | as above |
| docs/lab/idea-inventory/parts/e-round6-tools/ | 8 | 8 | 0 | 0 | parts/e-experiment-tools/ | yes, low value | as above |

Recommendation: rename only docs/lab/round6/power-recheck.md (with B26); leave the inventory part folders, whose readers
are inventory records written against those paths (renaming them rewrites record text for no reader benefit). The
`round6` folder name cannot go while experiments-r6.md is a registration path; a README line naming the folder as the
experiment-plan folder is the cheaper fix. Engineering-side paths (docs/lab/engineering/rounds/...) are engineering's.
