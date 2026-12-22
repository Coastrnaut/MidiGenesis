# MG-1194 sizing note (2026-12-22, slot 1, at 3f60a25927)

Measured with `mg_repo_check round-wording --inventory` on this branch. Live round-word lines per area file:

| path | exists | live lines |
|------|--------|-----------|
| `README.md` | yes | 2 |
| `docs/cli/README.md` | yes | 33 |
| `docs/mgl/README.md` | yes | 0 |
| `docs/mgl/grammar/versioning.md` | yes | 12 |
| `docs/guides/engines.md` | yes | 15 |
| `docs/lab/engineering/README.md` | yes | 106 |
| `docs/lab/engineering/steer.md` | yes | 53 |
| `docs/lab/engineering/backlog.md` | yes | 1047 |
| `docs/lab/engineering/backlog/backlog.md` | no | 0 |
| `docs/lab/engineering/backlog/plan.md` | yes | 1216 |
| `docs/lab/engineering/backlog/claude-md-proposal.md` | no | 0 |
| `docs/lab/engineering/process/regression-and-ci.md` | no | 0 |
| `docs/lab/engineering/security/security.md` | no | 0 |
| `docs/lab/engineering/release/packaging.md` | yes | 8 |
| `docs/lab/engineering/release/release-readiness.md` | no | 0 |
| `docs/lab/engineering/release/release-readiness-gate.md` | yes | 4 |
| `docs/lab/engineering/release/offline-regression.md` | yes | 3 |

Findings:

- 5 of the 17 area files of FR-001 no longer exist (they were moved or folded after the spec was written), so the area
  table must be re-read before implementation.
- About 2,500 live lines remain, 2,450 of them in `backlog.md` (1,047), `backlog/plan.md` (1,216), `README.md` of
  docs/lab/engineering (106) and `steer.md` (53). By term, about 1,800 are identifiers (`R8F..`, `R8-..`, `OD-R8-..`,
  `r8_..` test names, `round8/` branch names), which the wording rules keep, and must each be a kept-lines row.
- In the public docs group most matches are other meanings (`--rounds`, "revision rounds", "round to even"), paths,
  test names and generated status markers (`README.md` lines 45-46 are written by the status tool). Only about five
  lines are living prose to reword (docs/cli/README.md "Round 6 experiment family" and "Round 6 instrument";
  docs/guides/engines.md "Round 6 E01 determinism census").
- Estimated effort: well over 3 h, mostly line-by-line classification of the two backlog files and steer.md.

Proposed split (cycle-time rule 7; lead decision):

1. MG-1194 (kept): public docs, docs/lab/engineering/README.md and the release runbooks that exist (about 180 lines),
   with untouched.tsv, kept-lines.tsv, the validate before/after and the ratchet lowered for those files.
2. New id: "Backlog and plan files in backlog words" for docs/lab/engineering/backlog.md and backlog/plan.md (about
   2,260 lines, nearly all identifiers and allocation entries to list as kept lines).
3. New id or PM decision: steer.md, which is the PM's living steering document (53 lines).

Not implemented in this batch; tasks T001-T011 stay open.
