# Research: MG-2720

## R1 Entry point shape
- Decision: a new `studio auto revise` command calling `mg::orch::runArm`.
- Rationale: R-IDEA-7373:res2 names the MG-682 bounded revision (res1) as the loop that lacks a product entry point;
  `runArm` is only called from tests/orchestration/revision. A new command leaves `auto run` byte-identical.
- Alternatives: `auto run --located FILE` (feeds the MG-760 loop's located family, a different algorithm, and changes
  the auto run contract); an MCP tool (out of scope; the ask is the studio CLI of MG-767).

## R2 Where the revised song comes from
- Decision: `ArmRecord` gains `std::optional<mgl::Project> best` (set when the arm ran; not part of `json()`).
- Rationale: the record already tracks `best` internally; exposing it avoids a second realisation in the CLI and keeps
  the MG-682 record JSON unchanged (its tests compare dumps).
- Alternatives: re-run the accepted round's seed in the CLI (duplicates logic; located repair applies cumulative transactions so a single seed cannot rebuild it).

## R3 Constraint input
- Decision: a JSON file `{"track","from_bar","to_bar","kind","bound"|"lo","hi"}` parsed by a new core function
  `locatedConstraintFromJson` (shape errors `revision.constraint_json`, reported by the CLI as `studio.parse.constraint`,
  exit 4; semantic errors such as an unknown track are `revision.bad_constraint`, reported as
  `studio.validation.revision_bad_constraint`, exit 5).
- Rationale: matches the MG-682 contract fields; a file keeps shell quoting out of tests.

## R4 Commit
- Decision: `ws::envelopeFromProject(best)` committed to `auto/revise-N` with kind `agent_patch` by the agent actor of
  the auto loop, reason `auto revise N <arm> record sha256 <hex>`; branch made from main as a draft.
- Rationale: same write path as the MG-760 loop's stage step, so the no-promote and lock rules are the service's.

## R5 Run numbering
- Decision: N = 1 + the highest `auto/revise-K` branch in the workspace.
- Rationale: mirrors `auto/run-N`; no separate store.

## R6 Matrix test source of truth
- Decision: the test reads `studio auto --help --json` (the MG-684 catalog), takes every entry whose id starts with
  `auto `, and fails when one is not in its own run list; it also reads each entry's declared exit codes to assert 8 and
  10 are absent.
- Rationale: a new command cannot slip past the no-promote check.

## R7 Exit codes
- Decision: 2 `studio.usage.arm|rounds|seed_base|constraint` (missing), 3 `studio.io.plan|constraint|brief`,
  4 `studio.parse.plan|constraint|brief`, 5 `studio.validation.revision_bad_constraint|_initial|_timeline|_bad_options` (the core `revision.*` codes passed through),
  7 `studio.host.no_persistent_store` and `ws.*` refusals. Declared exits {0,1,2,3,4,5,7} like the other auto rows.
