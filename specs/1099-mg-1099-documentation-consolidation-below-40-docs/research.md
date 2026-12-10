# Research: MG-1099 zero-deletion documentation pilot

All facts below were read with `git ls-tree`, `git grep` and `git show` on commits named inline. Nothing under `out/`
was listed or read.

## R1. Which counting rule gives the headline

- **Decision**: the owner rule of 2026-12-09: the Round 8 master plan section 8 union (every tracked file under
  `docs/` of any type, root governance and legal files, the constitution, ordinary test prose), narrowed by the
  owner's answer "Also count tool READMEs" (option 2 of research's `doc-count-40.md`): test, script and example
  READMEs count; `specs/`, test fixtures and `.specify`/`.claude` tool configuration are excluded; hard cap 39.
- **Rationale**: it is the latest owner wording on the count itself, relayed by the PM and recorded by research in
  `docs/lab/research-review-audit/doc-count-40.md` ("Owner decision (2026-12-09 evening, PM session)") and
  `doc-cut-decision-packet.md` on `research/paper` (read at 886e186f3). Spec records leave main before merge (OD-R8-5)
  and retire only in Q6 signed waves, so counting them in the headline would measure a different decision.
- **Alternatives**: (a) the plain master-plan union including `specs/` (13,536): reported beside the headline, not
  as it; (b) steer 11.10 Q7 "standalone maintained prose outside the manual": reported as a third figure because no
  canonical manual exists yet; (c) research's "reading 1" (prose only, READMEs excluded): superseded by the owner's
  option 2.

## R2. Counting unit and recorded commit

- **Decision**: the tracked file (git blob path) on `origin/round8/integ` at 597bcf91886d61584134c2e1132257e5e3b81704.
- **Rationale**: clarification session 2026-12-10; a file count is reproducible from `git ls-tree` with no judgement.
  The base commit is the commit this branch was cut from, so the count does not include the pilot's own folder.
- **Alternatives**: counting folders or "topics" (not reproducible); counting on `main` (Round 8 work lives on
  `round8/integ` until the X06 merge).

## R3. Protection sources (always keep untouched)

- **Decision**: in rule order: registration (repath.cpp `kRegistrationFixed`, `kRegistrationWords`, every path named
  by a tracked `*frozen.json`); MG-769 freeze record files (`evidence-build.json`, `evidence-build-preconditions.json`,
  `freeze-env.json`, `qt-listing.txt` under `docs/lab/engineering/rounds/round6/`) and the frozen Round 6 contracts
  folder; the paper (`docs/lab/paper/**`); legal (`LICENSE`, `docs/licenses/**`); gated spec folders (ledger state
  pass) and research spec folders; any `docs/` path named in `.autonomy/ledger.json` (recorded evidence or checks);
  pinned RC1 run inputs (`docs/lab/round6/**`, `docs/lab/engineering/protocol/**`) until X06 closeout; `docs/lab/pdf`.
- **Rationale**: the PM steer lists registration/deviation files, frozen records, pinned docs, gated specs, the paper
  and `docs/lab/pdf`; CLAUDE.md forbids touching registration paths and frozen records; the ledger's path checks fail
  if a cited file disappears.
- **Finding**: `docs/lab/pdf` has 0 tracked files at the base (`docs/lab/.gitignore` ignores `/pdf`; the private
  MG-doc repository holds the cache). It is protected and outside every tracked count; it appears in no row.
- **Finding**: 8 test inputs carry registration names (for example `tests/evidence/runner/plant/repo/docs/lab/round6/experiments-r6.md`).
  repath.cpp's word rule protects them, so they are keep untouched, but as test inputs they are out of count.

## R4. Live readers block retirement

- **Decision**: a `docs/` path named (exactly, or by a parent folder at depth 3 or more) in `src`, `include`,
  `tools`, `tests`, `cmake`, `CMakeLists.txt`, `CMakePresets.json`, `scripts` or `.github` is "keep" with target
  "retire or relocate only after reader migration (MG-1018/F02)". The generic containers `docs/lab/engineering` and
  `docs/lab/engineering/rounds` are not treated as readers of every file below them (they are named by test fixture
  copies and scope lists, not as dependencies).
- **Finding**: 1,491 in-count files have such a reader; 1,128 of them are the research source register
  (`docs/lab/engineering/research/register/**`, read by `tools/repo_check/checks/research_register.cpp`,
  `source_register.cpp` and others).
- **Alternatives**: reading every reference by hand (not reproducible at this size); treating directory scans as
  non-readers everywhere (would mark the register retirable while checks read it).

## R5. No new tooling

- **Decision**: the procedure is a one-time POSIX shell and awk pipeline, printed in full in quickstart.md, run by
  hand; no script file, CMake target, CTest or Python is added.
- **Rationale**: CLAUDE.md allows Python only for the experiment pipeline and the docs environment (from Wave 0) and
  wants tooling in C++/CMake; the pilot is design-only. A permanent count check (planted 40th file, unknown class
  fails) belongs to the later implementation (R8F43 exit, R8F44) as C++ under `tools/repo_check`.
- **Alternatives**: an `mg_repo_check docs-count` subcommand now (implementation, out of the six-skill scope).

## R6. Prose versus machine input outside docs/ and specs/

- **Decision**: under `tests/`, only `README*`, `SOURCE*` and `NOTES*` files are prose (45: 40 `README.md`, 1
  `README.txt`, 1 `SOURCE.md`, 3 `SOURCES.md`); every other `.md`/`.txt` there is a test input (507). `.github` and
  `tools/*/data` text files are CI or tool data (4). `.claude/**` and `.specify/**` other than the constitution are the
  approved tool-config exception (26).
- **Rationale**: clarification session 2026-12-10; the owner's option 2 counts tool READMEs and excludes fixtures.
- **Note**: research counted 40 test READMEs (strict `README.md`). The 5 SOURCE/README.txt files are counted here to
  stay conservative; they fold into the same testing volume.

## R7. Generated documents

- **Decision**: a `docs/` file with a line starting "Generated", "Auto-generated", "This file is generated" or
  "Do not edit" (optionally inside an HTML comment) is "generated"; it stays in the count until its generator stops
  writing into `docs/`. 164 in-count files match (after protections and before reader rules).
- **Rationale**: master plan section 8: no generated-file loophole. The marker search is a heuristic, not an audit;
  generator names are taken from each file's header when the wave is planned.

## R8. Research-owned rows are proposals

- **Decision**: rows under research-owned paths (all of `docs/lab` outside `docs/lab/engineering`) carry owner
  "research (proposal, research to confirm)" unless protected. Research's `lab-consolidation-map.md`,
  `consolidation-map-addendum.md` and `doc-cut-decision-packet.md` (research/paper, owner answers "Accept all
  recommended" 2026-12-09, packet case 34 planned documents) are the authority for those rows and override this
  pilot's proposals wherever they differ.
- **Finding (conflict to resolve, not resolved here)**: the PM steer for this pilot says the paper is always "keep,
  untouched", while the decision packet plans to merge most paper files into 11 topic files plus 8 read-only
  records. This pilot follows the PM steer (553 paper files keep untouched) and raises the difference in
  count-record.md section 5.
- **Finding**: 17 paths cited by the Round 8 plan files or steer.md are not tracked at the base (for example
  `docs/lab/research-review-audit/rev10-round8-handoff.md`, `docs/lab/engineering/backlog.md`,
  `docs/lab/paper/findings-backlog.md`); they live on `research/paper` or `chore/r8-living-backlog` and will add to
  the count when merged.

## R9. Merge targets

- **Decision**: "merge into" rows name the MG-1100 topic family (first-song guide, composer guide, reference,
  engineering guide, research guide) or CLAUDE.md; MG-1100 fixes exact file names. Only paths with no reader, no
  protection and no generated marker get "merge" or "retire".
- **Rationale**: R8F43-AC06 wants one canonical target per duplicate group; the final 14 files are MG-1100's scope.

## R10. Owner answers of 2026-12-10 (09:26 EST, PM session) and the projection

- **Decision**: the five answers ("Count them"; "researches merge plan, but dont lose the assertion outline"; "Count
  after fixing (Recommended)" for generated files, code-read prose and test READMEs) change the projection and the
  hand-off sections only (count-record.md sections 8-12). Rule version 1, record 1's figures and both TSVs stay.
- **Rationale**: none of the answers changes which file counts today; each says when and how a group leaves the
  count. A new rule version would only be needed for a change of scope.
- **Alternatives considered**: a count record 2 on the same commit (rejected: the figures would be identical; a
  second record is for a later commit or a rule change).

## R11. Research's numbers, not this pilot's paper rows

- **Decision**: the paper and every research-owned row are projected with research's final set of 19 (packet README
  case, accepted by the owner on 2026-12-09 "Accept all recommended"), read from `origin/research/paper`.
- **Rationale**: FR-014 (research's map wins); the owner's Q2 answer names research's plan.
- **Finding**: research's total of 34 (19 + 9 + 6) omits the 5 engineering registration files under
  `docs/lab/engineering/rounds/round6/` (`claim-table-rules.md`, `order-profiles.{md,frozen.json}`,
  `seam-metrics.{md,frozen.json}`), which stay and count; the engineering-inclusive total is 39.
- **Finding**: `docs/lab/songwriter-guide.md` has a live reader in this pilot's list (R16) and is research's paper
  file 11; it is projected inside research's 19.

## R12. AssertionOutline preservation

- **Decision**: the paper-merge id's acceptance is a census before and after: every claim id, every reason id of
  every claim and every verified evidence link (citation key and locator) in `paper/assertionoutline.md` and in
  `paper/evidence/literature/C##.json` before the merge is present in `assertionoutline.md` after it, with the
  claim, reason, evidence structure unchanged.
- **Rationale**: research's map merges the 357 `evidence/literature/` files into `assertionoutline.md` and
  `sources.md` and stops generating it with `tools/integrate.py`; the owner's words "dont lose the assertion outline"
  make completeness a hard acceptance condition, not a review judgement.
- **Alternatives considered**: keeping `evidence/literature/` (rejected by research's plan and the cap: 357 files).

## R13. Manual pages counted conservatively

- **Decision**: manual files count one each (FR-001 scope plus the master plan's moved-prose negative); the steer
  11.10 Q7 reading is reported beside it.
- **Rationale**: the owner said the test READMEs count after folding into the manual; counting the manual's files is
  the reading that cannot under-report. With research's 9 volumes the total is exactly 39; MG-1100's "14 final
  files" would give 44, so MG-1100's volume count decides whether the cap holds.

## R14. Split of the Round 8 row

- **Decision**: recommend MG-1099 as the zero-deletion count and plan, plus ids A-G (count-record.md section 12).
- **Rationale**: analyze found (HIGH) that the Round 8 row's scope includes deletions, which a zero-deletion pilot
  cannot pass; splitting lets MG-1099 pass on its own evidence while every deletion keeps X06, reader migration and
  per-path approval. Ids and ledger edits are the lead's.

## R15. Research's paper-side merge map (e34ec8af3, relayed by the lead 2026-12-10)

- **Decision**: the paper group uses research's map (`agents-1210/a9-paper-merge-map.md`, rulings section 26):
  562 -> 19 on research's branch (527 into topics, 7 records, 28 deleted with history in git; 11 topic files plus 8
  records, the 8th now `preregistration.json`, later the 400 USD protocol). This supersedes the composition given in
  R11; the total 19 and the projection (39) are unchanged.
- **Decision**: `assertionoutline.md` is kept whole as it stands (rulings 26.8); id D0's census checks that, and any
  reshaping needs a separate owner decision.
- **Decision**: each code reader the map names gets its own Round 8 step (count-record.md section 12, D1-D6:
  reproduce rules source, citations check, style-band sources, X1 census, corpus census, manuscript readers); D7 is a
  placeholder for research's second map (research files outside `docs/lab/paper`).
- **Finding**: record 1 has 555 paths under `docs/lab/paper`; the map counts 562 at 549c5d1ad (7 added later). They
  enter and leave with the merge, so the end total is unchanged.
- **Tool note** (research, Git 2.55): `git ls-files -- docs/lab/paper ':(exclude,icase)*holdout*'` returns 0 files;
  use `':(icase)docs/lab/paper/' ':(exclude,icase)*holdout*'`. Record 1's procedure uses `git ls-tree` on a commit and
  no exclude pathspec, so it is not affected.
