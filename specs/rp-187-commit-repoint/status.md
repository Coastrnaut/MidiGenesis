# Status: RP-187 re-point research commit citations

Date: 2026-12-05. Base: research/paper 560b90239 (before the first data commit). Counts only; no old-to-new pair is
recorded in the repository. The map was read from engineering's folder outside the repository and was not copied.

## Replaced

- 3,600 citations re-pointed (625 distinct old ids) in 430 files, each token kept at its length (verified on the
  diff: 0 tokens changed length, 0 tokens not equal to the mapped prefix). Non-substitution line changes: the dated
  sentence in docs/lab/paper/manuscript.md and the two dated notes.
- By step: docs/lab/paper 1,462 places in 205 files (T004); docs/lab/eng-support 1,534 in 31 (T005); other docs/lab 143
  in 12 (T006); specs/rp-* 376 in 172 (T007); manuscript 60 (T013); round 6 generator sources and their outputs
  prompts.md and round6-plan.md (T011, net after the follow-up).
- Audit pin: `_pin.commit` of docs/lab/paper/archive/reread-audit/manifest.json and the pin in 21 audit records re-pointed together;
  `reread_audit.py pin-check` gives the same result before and after except the commit (no pin-equality problem; the
  register drift and register/manifest pair counts it reports were present before and are unrelated).

## Left (old ids by reason; 132 places, 34 distinct ids, 18 files)

| File | Places | Ids | Reason |
|---|---|---|---|
| docs/lab/round6/experiments-r6.md | 2 | 2 | frozen (entry hashes; whole-file freeze reference in engineering id-map.json) |
| docs/lab/round6/ledger-proposal.json | 20 | 12 | pinned (sha256 heads engineering's rendered plan; text copied into the engineering ledger) |
| docs/lab/paper/preregistration.json | 1 | 1 | frozen (hash in artifact-manifest.json) |
| docs/lab/paper/exp/x8-plan.md | 1 | 1 | frozen (hash in x8-results.json) |
| docs/lab/round6/prompts.md | 27 | 12 | derived from pinned proposal text |
| docs/lab/round6/round6-plan.md | 7 | 6 | derived from pinned proposal text |
| docs/lab/round6/tools/** (8 files) | 43 | 13 | generator text that renders into the pinned proposal or preregistration, or shares an id with it |
| docs/lab/paper/ledger.json | 27 | 21 | lead-owned (not edited) |
| docs/lab/paper/exp/x8_run.py | 1 | 1 | RP-185 script (parallel worktree) |
| specs/rp-187-commit-repoint/spec.md, research.md | 3 | 1 | this feature's own description of the old pin |

Rule for generated files: an id that pinned proposal text keeps old stays old everywhere in prompts.md and
round6-plan.md, so no generated file holds both forms of one id; no committed line holds an old id next to its new
id (SC-003 check: 0 lines).

## Checks

- Frozen files byte-identical to the base (sha256): experiments-r6.md fdb2508d...59f3f, ledger-proposal.json
  c4e677f4...17563, preregistration.json b99cfe4e...953f7, x8-plan.md f121287d...b87c, decision-rules.md
  0167073dc26c1ef423de0ee4e58a86adcf638d8fa4daf4c8d3d44017880babcd (equal to the RP-184 record).
- `python -I docs/lab/round6/tools/build_proposal.py` twice: byte-identical; pinned outputs unchanged.
- `python -I docs/lab/round6/tools/validate_round6.py`: errors 0; experiments 42 (entry hashes unchanged).
- `python -I docs/lab/eng-support/tools/rp167_check.py`: 0 errors.
- Recorded-hash search after the change (raw and CRLF sha256, git blob id of base and HEAD bytes of every changed
  file, over every tracked file): no research manifest records a hash of a changed file; manifests re-hashed: 0
  (none needed). The only hits are in engineering's evidence-release/citation-integrity.json (snapshot of 57 lit review
  files at its run).
- Resolution check (T016): 100 of 663 distinct re-pointed tokens sampled at random; 100 resolve with `git cat-file -t`
  to a commit and 100 are reachable from HEAD or origin/main.
- Content check: for the pin and 60 random map pairs, old and new commits differ only under `.autonomy/evidence`,
  `.autonomy/checkpoints` and `.autonomy/logs`.
- No edit under docs/lab/engineering/**, docs/lab/paper/ledger.json, the 14 RP-185 scripts or .specify/feature.json.

## Notes

- docs/lab/paper/v2/README.md and docs/lab/round6/experiments-path-map.md: dated 2026-12-05 notes (frozen ids are
  pre-rewrite ids, resolvable through engineering's map).
- docs/lab/paper/manuscript.md, "Reproducibility statement and artifact availability": one dated sentence.

## For the lead and engineering

- Lead: docs/lab/paper/ledger.json still cites 21 old ids (27 places), including the pin; RP-185's x8_run.py cites one
  (a comment) and may re-point it in its own change.
- Engineering: research no longer needs the map for RP-187 once this branch is merged; the frozen research files
  above keep pre-rewrite ids by design, so keep the map (or say where the ids resolve) as long as those files are read.
  evidence-release/citation-integrity.json records the pre-RP-187 bytes of 57 lit review files; re-run it at the next
  evidence build.
