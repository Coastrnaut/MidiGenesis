# R8F02 planning note: reachable specification history and safe deletion

Status: static planning only (no MG ids yet, no bind, no specs/ folder). Branch `round8/plan-g2-f02`, cut from
`round8/integ` e2e2415c6. All facts below were read at that revision. Paths are repository-relative.

## 1. Scope from the plan

Plan handle R8F02 (master plan §6), phase 0, entry F01. Owner/reviewer: ledger engineer, Git reviewer, PM.
OD-R8-5: specs live on feature branches, the ledger cites exact reachable spec commits, active specs are removed
before merge, and no specs/ stays on main after safe migration. §2.3: ordinary ancestry must keep the cited commit;
squash or delete without ancestry fails; an independent full clone resolves all citations; a shallow checkout builds
and tests without history or network. Unknown or missing references block the affected deletion. No archive, no tags,
no guessed proof.

Acceptance cases (master plan §6.2):

- R8F02-AC01 citation mapping (exact SHA/path/digest, wrong one refused with feature id).
- R8F02-AC02 squash negative control (object presence alone is not ancestry).
- R8F02-AC03 shallow clone (build, native tests and ordinary ledger queries with no history fetch; an explicit
  historical audit reports an unavailable object instead of passing).
- R8F02-AC04 feature lifecycle (full Spec Kit artifacts committed, then removed; normal merge; citation resolves).
- R8F02-AC05 missing metadata (stale path, no cited commit: block that feature, never guess a SHA).
- R8F02-AC06 physical deletion (staged path list, dry-run diff, only eligible spec files removed, clean build).

Shared executions that keep their own assertion: R8F45-AC02 (squash dangling refused, full clone audit) and
R8F44-AC05 (spec absence fails until safe deletion and cited history). Old ids folded in: DM-007, DM-010, DM-015,
DM-017, DM-021..026, DM-029, DM-042, DM-047, DM-053, DM-059; L08 (spec-reader migration before deleted-doc police
retire, R8F03).

## 2. Current facts

### 2.1 What is on disk

- `specs/` has 1,143 folders and 10,637 tracked files, 65 MB: 991 `NNN-mg-NNN-*` folders and 152 research `rp-*`
  folders. File types: 9,959 .md, 338 .json, 289 .txt, 17 .cmake, 13 .log, 13 .cases, 6 .jsonl, 1 .py, 1 .csv.
  Subfolders: 2,149 checklist files, 1,059 contract files, 478 evidence files, 40 amendments folders.
- `.autonomy/ledger.json` has 993 features (930 pass, 60 pending, 3 blocked). Every feature has `spec_path`. Two
  spec folders are absent: MG-827 and MG-896 (both pending). No mg folder exists without a ledger entry.
- The ledger has no spec commit field. A feature points at its spec only through `spec_path` (a working-tree path)
  and `source_revision` (the gated commit).
- `.autonomy/evidence/` is gitignored (lead decision 2026-12-05 in `tools/repo_check/checks/gate_evidence.cpp:115`).
  The ledger keeps check names, commands and log sha256. So the committed feature evidence in Git is the ledger plus
  the 478 files under `specs/*/evidence/`.
- The research ledger `docs/lab/paper/ledger.json` (181 RP entries, 144 with a `spec` field) cites `specs/rp-*`.
  It is research-owned and in docs/lab/paper/*; engineering must not edit it.

### 2.2 Where recorded revisions point today (measured with `git cat-file --batch-check` on `<rev>:<spec_path>`)

- 944 features have `source_revision` (930 pass, 13 pending, 1 blocked). They use 122 distinct revisions.
- 107 revisions exist and are ancestors of HEAD; the spec tree exists at 813 of the 944 `(rev, spec_path)` pairs.
- 15 revisions do not exist in this repository. They are the Round 1 gates of MG-001..136 (131 features, all except
  MG-008/010/102/104/128). History starts at the single root commit e45221709 (2026-11-30, 1,800 files), which
  squashed the original history. The archived plan says the 136 original specs "remain available in Git history"
  (`docs/lab/engineering/rounds/archive/autocreator-round2.md:77`); for the gated revisions this is no longer true.
  Their specs exist only in the current tree (added in e45221709).
- A second rewrite happened on 2026-12-05 (owner-authorized filter-branch; `tools/repo_check/checks/round6_migration.cpp:59-68`,
  research RP-187). Round 2+ source_revision ids were remapped then. So a rewrite already broke citations once and was
  repaired by remapping, not by archive.

This is the real AC02/AC05 case: for 131 passed features the gated spec is not reachable by ancestry, and object
presence cannot help because the objects are gone.

### 2.3 Operational readers that break or change when specs/ is absent

Ledger tool (`mg_ledger`), all for pass features with id >= MG-137 (`ROUND2_FIRST`, `tools/ledger/validate.cpp:28`):

| Reader | file:line | Effect of deletion |
|---|---|---|
| spec completeness: spec.md, plan.md, tasks.md, checklists/requirements.md must exist | `tools/ledger/validate.cpp:37`, `:743-748` | FAIL for every passed feature |
| unchecked checklist items, `[NEEDS CLARIFICATION` | `validate.cpp:749-771` | silently skipped (folder absent) |
| stale evidence: `git diff <rev> HEAD -- spec.md plan.md` | `validate.cpp:772-790`, prefetch `:421-455` | FAIL (deletion shows as a change) |
| FROZEN-DRIFT in `lint`/`premerge`: diff of `spec_path/` since the gate | `tools/ledger/commands.cpp:461-512` | FAIL, one finding per deleted file |
| premerge: checklist ticks and spec staleness on the branch | `tools/ledger/premerge.cpp:146-176`, `:245-280`, `:355-385` | works on branches; at merge tip the folder is gone |
| evidence report link | `tools/ledger/reports.cpp:511-518` | silent: link dropped (report text changes, `governance.owner_review`-type checks regenerate) |
| bind creates `specs/NNN-...` | `tools/ledger/bind.cpp:192`, `:309-346`; `commands.cpp:754` | unaffected (branch work) |
| plan entries parsed from five archived plan files plus the active plan | `tools/ledger/ledger.cpp:200-215` | not specs/, but the same problem for plan history (DM-024): F43 cannot delete the archived plans while the validator reads them |

Native checks and tests that read spec files at run time:

| Reader | file:line | Effect |
|---|---|---|
| `mg_repo_check` round5 handoff needs `specs/6NN-mg-6NN-*` dirs | `tools/repo_check/checks/round5_handoff.cpp:73-80`, `:179` | FAIL |
| claims_docs reads MG-215 spec and amendment | `tools/repo_check/checks/claims_docs.cpp:37-38`, `:419-424` | FAIL |
| prompt_kit_ab protocol contract | `tools/repo_check/checks/prompt_kit_ab.cpp:23`, `:137` | changes (reads empty text) |
| songwriter_guide_ab protocol contract | `tools/repo_check/checks/songwriter_guide_ab.cpp:24` | same pattern |
| accessibility_claims scans every spec folder | `tools/repo_check/checks/accessibility_claims.cpp:209-213` | silent vacuous pass |
| E14 test reads the frozen contract table | `tests/r6/e14/test_e14.cpp:37`, `:353` | FAIL |
| MGL grammar freshness pointer | `tests/r6/mgl/grammar/fresh_check.cpp:77-82` | FAIL |
| residual Python check globs `specs/*/evidence/test_eNN.assertion-map.md` (43 files) | `tests/r6/runner/residual_python.cmake:44-47` | silent: converted entries count as pending instead of failing |
| no-peek scan allows `--scan specs/` | `tests/r6/runner/recorded_inputs_no_peek.cpp:213` | unaffected (synthetic) |
| CI path filters `specs/rp-*/**` | `.github/workflows/{windows,linux,macos}-ci.yml` | unaffected, stale |
| Spec Kit scripts create `specs/<branch>` | `.specify/scripts/python/create_new_feature.py:271`, `:433` | unaffected (branches) |
| constitution: "canonical specs/NNN-mg-XXX-slug/ directory" | `.specify/memory/constitution.md:64`, `:79-80` | needs the owner-approved amendment (§12.1 item 4) |

Non-operational references (pointers only, no reads): about 702 comment lines in src/ and include/ point at docs/ or
specs/ paths; 6 workspace schema SQL files name a spec in their first comment line. Those SQL bytes are hash-pinned
(`src/workspace/schema.cpp:39-47`, embedded by `cmake/MidiGenesisWorkspaceSchema.cmake`), so these comments must
never be edited. Docs: 3,489 `specs/` mentions in 202 docs files, mostly generated reports and append manifests.

Evidence scripts inside specs: 17 `.cmake` files (for example `specs/967-*/evidence/mutation-run.cmake`) are run by
hand with `-P`; no CTest registration found. They are evidence, deleted with their folder and reachable by citation.

## 3. What "reachable" must mean

A spec citation is a small structured record in the ledger, per feature:

```
"spec_record": {"commit": "<40 hex>", "path": "specs/NNN-mg-NNN-slug", "tree": "<git tree id>",
                "sha256": "<sha256 of the canonical file list>", "files": <count>,
                "basis": "gated | final | final-gated-unavailable"}
```

- `commit` must be an ancestor of the ref being checked (`git merge-base --is-ancestor`). Presence of the object is
  not enough (AC02).
- `git rev-parse <commit>:<path>` must equal `tree`. `sha256` is computed by the tool from the blob bytes as
  `sha256(join(sorted("<path>\0<sha256(blob)>\n")))`, so content can be checked without trusting Git's object hash.
- The tree must contain spec.md, plan.md and tasks.md (and checklists/ for features >= MG-137), as the validator
  requires today.
- `basis`: `gated` when `commit == source_revision`; `final` when the commit is the last revision that still had the
  folder (it includes amendments and wording notes added after the gate); `final-gated-unavailable` for the 131
  Round 1 passes whose gated revision is gone. That last value is a fact, reported in every audit; it is not a pass of
  anything new and never rewrites `source_revision`.
- Existing fields stay as they are. `spec_path` is an identity field (`round6_migration.cpp:94`) and keeps the
  historical path. `source_revision` is never changed.
- Pending and blocked features with a spec folder get a `final` citation too; their state does not change.
- A feature with no folder and no citation (MG-827, MG-896 today) is reported as `no-spec-record`, blocks nothing
  else and cannot pass until it has one.

Rule for every feature: deletion of its folder is allowed only when its `spec_record` verifies on the exact ref that
will be merged. Recommended: for passed features record both the gated tree (implicit in `source_revision` +
`spec_path`) and a `final` record, because 40 amendments folders and 7 wording notes changed folders after their
gates.

## 4. Proposed design

### 4.1 Tool

Extend `mg_ledger` (it owns the ledger schema and already shells out to Git) with one command group:

- `mg_ledger spec-history cite [--dry-run]`: computes `spec_record` for every feature whose folder exists at HEAD,
  with `commit = HEAD` (the commit before the cleanup commit). Writes nothing in dry-run; prints a TSV.
- `mg_ledger spec-history audit [--ref <ref>] [--history require|report]`: verifies every citation (ancestry,
  tree id, sha256, required files). `require` (default for the audit) fails on any unavailable object; `report`
  prints `history-unavailable <id>` lines and a count, exit code 3, never 0.
- `mg_ledger spec-history map --out <tsv>`: the staged deletion map, one row per tracked file under specs/:
  `path, feature, class (mg|rp|unknown), citation verdict, reader verdict, decision`. Any row that is not
  `delete` blocks the whole map from being applied for that feature.

No recursive delete. The cleanup commit is made with `git rm --pathspec-from-file=<map rows marked delete>`, then
`git diff --cached --name-status` must equal the map exactly (AC06). The tool never runs `git rm` itself in the first
version; the lead runs it on an isolated branch after review.

Static reader check: a new `mg_repo_check spec-readers` subcommand lists every string literal or CMake path that
names `specs/` outside comments and outside planted test fixtures, with an allowlist of known synthetic fixtures.
Combined with F05's dynamic doc-read trace (R8F05-AC03) and a build/test run with specs/ absent in a disposable
checkout, this proves the reader list in §2.3 is complete.

### 4.2 Validator and lint changes (after the four-digit chore lands)

- Spec completeness, checklist and clarification checks: when the folder is absent and `spec_record` exists, read the
  files from Git at the cited commit (`git ls-tree`, `git show`) instead of the working tree. Absent folder without a
  record stays an error, with the feature id (AC05).
- Stale evidence (`validate.cpp:772`) and FROZEN-DRIFT (`commands.cpp:461`): a whole-folder deletion is accepted only
  when the record verifies and its commit is a descendant of `source_revision`. A partial deletion is still drift.
- Shallow clone: `validate` gains the same `--history require|report` switch. Ordinary queries (`status`, `next`,
  report rendering) never call Git history. Validation with history work is a separate CTest label, so the shallow
  build runs the rest (AC03).
- Evidence report: replace the working-tree link with plain `specs/... @ <short sha>` text when the folder is absent.

### 4.3 Feature lifecycle for Round 8 (AC04)

1. Branch: bind, eight Spec Kit steps, one commit per step (unchanged).
2. Before merge: `spec-history cite` on the branch tip, then a cleanup commit that removes the folder and writes the
   `spec_record` pointing to its parent. One commit, so the record and the removal cannot drift apart.
3. Normal merge (no squash). The gate runs on the exact merge SHA; the validator reads specs from the record.
4. A squash merge is detected because the record commit is not an ancestor of the merge (AC02, R8F45-AC02).

Until the X06 closeout, Round 8 records live only on `round8/integ` (branch-local pending ledger). So the 993
historical backfill (cite + bulk cleanup) is one separate, owner-reviewed change at main integration time.

### 4.4 Plan history (DM-024)

`parseSpec` (`tools/ledger/ledger.cpp:200-215`) needs the five archived plans and the active plan on disk. Recommend
the same approach: a `plan_record` per round (commit, path, sha256) and a one-time verified identity check, after
which the ledger's own `scope`/`acceptance` copies are the authority and the archived plan files can go in F43. This
touches the parser the bootstrap chore is changing now, so it is a separate, later item.

## 5. File ownership (G2, F02 part)

Will touch: `tools/ledger/spec_history.cpp` and `.h` (new), `tools/ledger/main.cpp` (dispatch),
`tools/ledger/CMakeLists.txt`, `tools/ledger/validate.cpp` (spec sections only, `:421-455`, `:743-790`),
`tools/ledger/commands.cpp` (`premergeFrozenFindings` only), `tools/ledger/premerge.cpp` (spec staleness only),
`tools/ledger/reports.cpp` (`:511-518` only), `tests/ledger_cpp/spec_history/*` (new), registrations in
`tests/ledger_cpp/CMakeLists.txt`, `tools/repo_check/checks/spec_readers.cpp` (new) plus its registration line.

Will not touch: `.autonomy/ledger.json` on main, specs/ on main, docs/lab/paper/*, the constitution, CLAUDE.md,
`tools/ledger/ledger.cpp`/`bind.cpp`/id parsing (owned by the lead's four-digit chore in slot-6 until it merges),
F07/F08 files (resource readers, shared utilities), the reader tests in §2.3 (their migration goes to F03 as
listed rows; F02 provides the `spec_record` read API they call).

Overlap warning for the F07/F08 planner: `validate.cpp`, `commands.cpp` and `premerge.cpp` are F02's. If F08 wants
to consolidate their Git/process helpers, it does so after F02 merges or through a shared seam F02 adopts later.

## 6. Predecessors

- F01 and the lead's four-digit id chore on `round8/integ` (same files: validate/commands/premerge/bind).
- Owner-approved constitution and CLAUDE.md amendment for "no specs/ on main" (§12.1 item 4) before any real
  deletion. Implementation and tests on disposable repos do not need it.
- F05 dynamic read trace (R8F05-AC03) before declaring the reader list complete.
- Real deletion of existing folders: after X06 and owner integration decision Q-R8-1 (after X06).

## 7. Independent oracle and tests

The oracle is plain Git, not mg_ledger code. Tests are CMake `-P` scripts that build throwaway repositories with
`git init` in a scratch folder, so nothing touches the real repository:

| Case | Test (proposed name) | Expected value from |
|---|---|---|
| AC01 | `governance.spec_history_cite` | `git rev-parse <c>:<p>` and an independent `cmake -E sha256sum` listing |
| AC01 neg | same, planted wrong SHA, wrong path, edited blob | refusal naming the feature id |
| AC02 | `governance.spec_history_squash` | squash merge plus deleted branch ref; `git merge-base --is-ancestor` exit 1; tool must refuse even though `git cat-file -e` still finds the object |
| AC03 | `governance.spec_history_shallow` | `git clone --depth 1 file://...` with `GIT_ALLOW_PROTOCOL=file` and no remote; ordinary queries exit 0; audit with `report` exits 3 and lists ids |
| AC04 | `governance.spec_history_lifecycle` | 8 commits of artifacts, cleanup commit, `--no-ff` merge; folder absent, record verifies, file count matches |
| AC05 | `governance.spec_history_missing` | stale path, no record: exit nonzero with exact id and remedial line; no SHA invented |
| AC06 | `governance.spec_history_map` | map rows equal `git diff --cached --name-status`; planted `src/` row and an `unknown` class row block |
| real repo, read-only | `governance.spec_history_audit_report` (qualification tier, not default gate) | report counts: 813 gated, 131 gated-unavailable, 2 no-spec-record at e2e2415c6 |

Mutation: delete one required file in a cited tree; change one byte; point a record at a sibling branch; make the
cleanup commit touch a non-spec file. Each must be caught. The full-clone audit for R8F45-AC02 runs on a fresh
`git clone` of the candidate (local, no network).

## 8. Risks

- Silent readers. `accessibility_claims` and `residual_python.cmake` pass or degrade without the folders instead of
  failing. They must be migrated or retired (F03) before deletion; the absent-specs test run must compare their
  outputs, not only exit codes.
- Future history rewrites. A rewrite (as on 2026-12-05) invalidates every `spec_record`. Mitigation: no rewrites
  (CLAUDE.md already forbids force pushes); if the owner ever authorizes one, citations are remapped by a recorded map
  in the same way as RP-187, and the audit must pass before and after.
- Round 1 honesty. 131 passed features will never have a reachable gated spec. The audit must say so in every run.
- Large ledger growth: about 993 records of ~250 bytes each, under 300 KB. Acceptable.
- Research `rp-*` folders: engineering cannot cite them in the research ledger. Deletion of `specs/rp-*` waits for a
  research disposition; the map marks them `rp` and blocks them until then.
- Generated reports: `feature-evidence.md` changes for every feature when links become text. One regeneration in the
  cleanup change, not 993 diffs over time.

## 9. Open questions (with recommended defaults)

1. Gated plus final record, or final only? Default: both for passed features (gated is implicit and free; final keeps
   amendments).
2. Who owns the reader migrations of §2.3 (tests and repo_check checks)? Default: F03 decides retire vs migrate per
   row; F02 supplies the read API and the absent-specs run that proves completeness.
3. Should `rp-*` research specs be in scope for the first deletion? Default: no. Map them, block them, hand the list
   to research through the PM.
4. Plan history (`plan_record`, archived plans): F02 or F43? Default: F02 builds the record and the reader change;
   F43 deletes the files.
5. Round 1 `final-gated-unavailable`: is a single owner acknowledgment wanted in the ledger notes? Default: yes, one
   note per feature written by the tool, quoting the measured fact; no state change.
