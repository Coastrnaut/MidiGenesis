# Research: MG-1152 F0b-4 both-arm synthetic ceiling receipt

All Technical Context items are resolved; no NEEDS CLARIFICATION remain. Each decision is a documented reversible
default of the autonomous run.

## R1. Where the path runs: one child per path in `mg_real_run`

- **Decision**: `mg_evidence f0b4-receipt` (Qt-free) starts `<study-binary> real_validation f0b4-path --mock yes ...`
  once per declared path through `runTimed` (the existing `mg_evidence_poll exec` launcher, 120 s per path). The child
  plays the path script through its arm's scripted mock adapter with the MG-1127 per-song cap check at C and prints one
  JSON result line.
- **Rationale**: the mock adapters, the transport spy (MG-1078) and the MG-1127 cap check are Qt code in `mg_real_run`;
  `mg_evidence` must stay Qt- and network-free. One child per path gives each path a fresh process (no shared state
  between paths, the M8 fresh-workspace principle) and a per-path spy count.
- **Alternatives**: (a) re-implement the cap arithmetic in `mg_evidence` over declared request sizes: rejected, it would
  not exercise the real cap check and would be a second pricing path. (b) one child running all 80 paths: rejected,
  shared process state between paths and one spy count for all. (c) a mode of `fullsong`: rejected, MG-1145 sets the
  rule that census/mock probes are separate subcommands, never `fullsong` modes.

## R2. Exit codes follow the canonical table (MG-1023)

- **Decision**: 0 G1 pass; 5 validation (G1 fail, receipt written); 2 usage; 3 io; 7 refused (nothing written). The
  spec was corrected in the plan phase (Clarifications) from its earlier 1/2.
- **Rationale**: `tools/evidence/cli.h` static-asserts its codes against `include/midigenesis/core/exit_codes.h`, where
  1 is `internal`. A G1 fail is a result, not a crash; a refusal before running is `refused`, as in `freeze check`.
- **Alternatives**: 1 for G1 fail (conflicts with the table); 7 for G1 fail (would not tell a fail receipt from no
  receipt).

## R3. "Committed and unmodified" domain check

- **Decision**: with `git -C <repo>` (via `runGit`): the domain path must be tracked (`ls-files --error-unmatch`), its
  working bytes must hash (`hash-object`) to the blob at `HEAD:<path>`, and `diff --quiet HEAD -- <path>` must be clean;
  the recorded commit is `log -1 --format=%H %cI -- <path>` (the last commit that changed it). Every path script the
  domain names gets the same check and its blob id is listed in the receipt. The repository is the one holding the
  domain file (`rev-parse --show-toplevel` from its folder).
- **Rationale**: RT must see that domain and denominator existed in history before the receipt (steer §8 B1); blob plus
  commit time is checkable from the repository alone.
- **Alternatives**: a hash given on the command line (not tied to history); requiring a signed tag (needs separate
  authorization).

## R4. Quiet-window signal

- **Decision**: a quiet window is active when the marker file `quiet-window` exists in the build-token folder
  (`<main checkout>/.claude/worktrees/build-tokens/`, found from `git rev-parse --git-common-dir` of the current
  repository), or at the path given by `--quiet-marker PATH` (tests plant it). Present: refuse with
  `f0b4.quiet_window` (exit 7) before reading anything else. Lead decision 2026-12-10 (reversible): this is the one
  machine-wide convention, shared with MG-1145 (and through it MG-1147); `--quiet-marker` and the environment
  variables `MG_QUIET_WINDOW` and `MG_PROTECTED_ROOTS` are test overrides only. This feature reads the marker only.
- **Rationale**: no machine-readable quiet-window signal exists today; the build-token folder is already the shared
  machine coordination point (`gate.lock`). A marker the lead creates and removes is simple and testable.
- **Alternatives**: a schedule table of windows (drifts from the real runs); asking the operator (blocking).

## R5. Protected roots

- **Decision**: protected roots are the absolute paths listed one per line (blank and `#` lines ignored) in the
  quiet-window marker file or in the sibling `protected-roots.txt` in the same build-token folder (the folder of
  `--quiet-marker` when that test override is given), plus each repeatable `--protected-root PATH`; the domain file, path scripts, price table, census, study binary and
  `--out` are resolved (`weakly_canonical`) and refused (`f0b4.protected_path`, exit 7) when inside any protected root.
  The quickstart passes the frozen bin-root, the freeze worktree, the reserve-build folder and the MidiGenesis-out run
  folders. The command reads only its named inputs and writes only `--out`.
- **Rationale**: FR-009 forbids touching the frozen bin-root and reserve binaries; the study build for the real
  receipt is a separate build named explicitly.

## R6. Determinism (FR-008)

- **Decision**: canonical JSON (`canonjson`), paths sorted by arm then id, stopped ids sorted, all money integer
  micro-USD, no absolute host paths (repo-relative domain path; binary named by sha256 only), and one `run_utc` field
  from the clock or `--now-utc` (tests). Two runs differ only in `run_utc`.

## R7. Scale-reference fields (FR-007)

- **Decision**: the domain may name `scale_reference: {source, fields[]}` where `source` is a committed JSON file of
  P-line records and `fields` a fixed list of field names. The receipt copies only those fields per record, each
  labelled with the record's `build` and `route`; a listed field missing in a record is refused (`f0b4.scale_field`,
  exit 7). C comes only from `--ceiling-micro-usd`; the receipt states `ceiling_source: "option"`.

## R8. Spy accounting

- **Decision**: each child prints its spy count (MG-1078 transport spy, reset at command start); `mg_evidence` sums
  them. Any nonzero count, a missing count or a child result not labelled `mock` refuses the whole receipt
  (`f0b4.spy_nonzero` / `f0b4.child_result`, exit 7, nothing written). `mg_evidence` itself never opens a key file;
  the child gets `--mock yes` and no key or authorization option.

## R9. Tests

- **Decision**: `qt.real_f0b4_path_mock` (child alone: done, ceiling on first request, ceiling mid-path, other end with
  a G4 refusal code, spy 0) and `evidence.r8_f0b4_receipt` (CMake script: builds a temporary git repo with planted
  40/40 domains; cases 4/4 pass, 5/0 fail naming the arm, 39 refused, uncommitted refused, modified refused, existing
  out refused, quiet marker refused, protected root refused, no `--mock` usage, C "1.5" usage, two runs byte-equal
  apart from `run_utc`). The receipt test is registered only when `mg_real_run` is built.
- **Rationale**: SC-001..SC-004 each map to one case; all mock, 0 sends (FR-010).

## Research inputs consulted (read-only, research/paper)

- `docs/lab/research-review-audit/agents-1210b/b102/part-1-methods.md` §1.1 (G1: at most 10% of declared synthetic GEN
  and P+ paths reach C), B1 row (RT reviews synthetic representativeness independently of the path builder; the F0b-4
  G1 PASS is an F0 receipt, not the B1 closure), M10 (floor before F0b-4).
- `specs/rp-191-floor-funding-trigger-record/spec.md` (floor record dated before any F0b-4 price receipt; this command
  is that receipt's producer and does not check the floor record, which is RT's ordering check).
- `specs/rp-190-400-usd-study-design/` (domain and denominator owned by research; this feature fixes only the format).
