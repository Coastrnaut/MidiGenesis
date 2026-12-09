# Research: MG-1000

## R1 Where MG-769's original contract lives
- Decision: tasks T015-T023 in `specs/769-mg-769-evidence-build-freeze/tasks.md` (lines 47-58 on this base, all `[X]`),
  committed records `docs/lab/engineering/rounds/round6/evidence-build.json` and `freeze-env.json` (amendment 001
  lines 246-269: freeze-env is committed next to the freeze record).
- Rationale: OD-R8-4 names exactly these (T015-T023 including committed freeze-env).
- Alternatives: reading `.autonomy/evidence/MG-769/...` (rejected: gitignored, local only; repository rule
  `localEvidenceAbsent`).

## R2 Check placement
- Decision: `mg_repo_check` subcommands (read-only), not an `mg_ledger set` refusal.
- Rationale: planning note F01 §3.2 and open question 2 default; tools/ledger belongs to the S2 order (chore ->
  MG-1001 -> MG-1003). A check also covers records written before this feature.
- Alternatives: refusing in `mg_ledger set` (later, could reuse this logic; out of scope).

## R3 Authority rows
- Decision: rows for CLAUDE.md freeze transition and Round 8 pointer, constitution 2.3.0, steer.md §10, OD-R8-1..16,
  owner choices A-H, plus not-mapped rows for the unresolved D08 codes and the I-R / S-Z proposals that are not
  approved product behaviour.
- Rationale: master plan §1.1 and §1.2; AC04 negative "unknown D08 mapping and unapproved I-R not invented".
- Alternatives: one prose table in the spec (rejected: AC04 needs an evaluated decision matrix).

## R4 Scope vocabulary
- Decision: `rc1` (governs RC1 until X06 closes), `isolated-round8` (OD-R8-16: Round 8 on round8/* branches now),
  `after-x06` (applies only after the closeout), `all` (both phases), `none` (not mapped only).
- Rationale: smallest set that expresses "live RC1 remains governed until closeout, new policy only thereafter".
