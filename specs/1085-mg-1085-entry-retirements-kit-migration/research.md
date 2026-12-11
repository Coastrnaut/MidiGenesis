# Research: Entry retirements and kit migration (MG-1085)

Measured read-only on `2aff5be49`.

## R1 - Which ids retire
- Decision: exactly those MG-1015's retirement query allows at implement time; defaults E02, E09, E10, E11, E13, E29,
  E31, E39, E43, E44, E46, E56, E57, E58, E63, plus the six kit-operation entries once their operations pass.
- Alternative rejected: retiring from the planning defaults without approval (research approves each row).

## R2 - What is removed and how history is proven
- Removed: `scripts/experiments/eNN/`, `tools/evidence/entries/eNN.cpp`, `tests/r6/eNN/`, entry-only
  `tests/evidence/entries/eNN/` and their registrations; shared units (`m3common` .. `m8common`, `entry.cpp`,
  `recorded.cpp`) stay while any kept entry links them.
- Registration paths stay marked retired (Clarifications); `mg_ledger registration-unchanged` passes.
- History: `retired.tsv` row per removed file; `git cat-file -e <commit>:<path>` and sha256 compare, at commit
  `3190b5597e03c27e7654af6060f7b9c455e4675c` (MG-1015 FR-006).

## R3 - Kit operations
- Registry: MG-1043 `mg.kit.operations/1`; ids `entry_e03_adherence/1`, `entry_e07_export_roundtrip/1`,
  `entry_e26_bundle_census/1`, `entry_e32_near_duplicate/1`, `entry_e59_trivial_controls/1`,
  `entry_e65_genre_adherence/1`.
- Parity values: hand-copied from `docs/lab/engineering/rounds/round7/equivalence/eNN.md` (or the MG-1195 mapped path).

## R4 - Recovery
- `mg_evidence kit run` on a planted two-request operation; loopback stand-in counts requests; kills at MG-1044 pause
  hooks; `kit recover` marks the uncertain request; rerun sends only unsent requests. Mutant: resend uncertain.
