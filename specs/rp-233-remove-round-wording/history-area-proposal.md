# RP-237 proposed single history area (proposal only; nothing moved)

Target (proposed): `docs/lab/history/` with a README listing each moved record, what it is and why it is kept, and the
records that cannot move. Counts as in rename-proposal.md (research/clean-c 8b3b99ccb).

| Record | Kind | Readers | Research | Eng | Movable | Reason |
|---|---|---:|---:|---:|---|---|
| docs/lab/round7/ | dated record (platform and tooling work) | 157 | 81 | 76 | yes, with B26 | allow-listed dated-record; no frozen reader; 76 engineering readers |
| docs/lab/round8/ | dated record (engineering master plan inputs) | 61 | 43 | 18 | yes, with B26 | allow-listed dated-record; no frozen reader |
| docs/lab/agents/steering/2026-12-06.md | dated steering record | 43 | 41 | 2 | yes | dated-record |
| docs/lab/agents/steering/round7-research-design.md | dated steering record | 39 | 35 | 4 | yes | dated design for cycle 7; not allow-listed yet |
| docs/lab/research-review.md | dated record | 42 | 40 | 2 | yes | dated-record |
| docs/lab/process/cleanup-2026-12/ | dated record | 76 | 67 | 9 | yes | dated-record |
| docs/lab/research-review-audit/ | dated audit record | 861 | 487 | 374 | no (cost) | 374 engineering readers; move only if B26 accepts the size |
| docs/lab/paper/archive/ | literature-review archive | 235 | 208 | 27 | no | already a labelled archive; different meaning of "round" |
| docs/lab/round6/experiments-r6.md | registration | 312 | 116 | 196 | no | registration path |
| docs/lab/paper/deviations.md, docs/lab/paper/v2/deviation-log.md | registration | - | - | - | no | registration paths |
| docs/lab/paper/exp/*.py, hash-pinned docs/lab/paper/v2/*.md | hash-pinned | - | - | - | no | path recorded with the pin |
| docs/lab/process/documentation-modernization.md | parked plan | 49 | 42 | 7 | no | parked backlog plan, not history (owner 2026-12-10) |

Every move must keep bytes (sha256 before = after), update the allow-list rows (engineering's lists, B27) and re-point
every reader in one gated change.
