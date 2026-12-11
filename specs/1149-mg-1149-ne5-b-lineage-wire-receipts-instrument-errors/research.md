# Research: MG-1149 NE5' b (Phase 0)

Every Technical Context unknown is resolved below. Each decision is a reversible lead default (autonomous run).

## R1 One endpoint, extended

- **Decision**: add MG-1149's code as sources and subcommands of the MG-1148 endpoint target (working name
  `mg_oracle_ne5`), registered with `mg_add_oracle_target` so `governance.oracle_independence` and MG-1148's
  configure-time link check cover it.
- **Rationale**: the endpoint identity hash (MG-1148 FR-003: binary plus sorted source list) then covers the Q10 code
  too, which is what the frozen version record must pin (FR-008). One program keeps F0 row 10's "checker links no mg_core
  product code" a single fact.
- **Alternatives**: a second oracle target (rejected: two identity hashes, and the Q10 report would not name the hash of
  the multiset code it relies on).

## R2 Input record contract

- **Decision**: NE5' reads a case directory with plain JSON Lines files whose fields are those named in q10-rule-v2 §4
  and the b98 §2.2 sidecar fields (contracts/q10-input-records.md). When MG-1134 fixes its record field list, any
  naming difference is handled by a fixed read-only field map in the same contract, never by reading product code.
- **Rationale**: MG-1134 is not specified yet; fixtures must be hand-built without a product run; the contract lets
  MG-1134 and MG-1149 meet at named fields.
- **Alternatives**: read MG-1134's writer output format directly (rejected: not fixed yet, and coupling to the writer's
  code would weaken independence).

## R3 NE5''s own answer reader

- **Decision**: a small reader for the declared note subset of accepted answers: explicit notes (role, channel, on
  tick, duration, pitch, velocity), `repeat`, `loop` and `pattern` expansion, `tool_ref` by result id, and a
  `copy` of tool notes. Any construct outside the subset makes the affected notes `unattributed` (reason
  `undeclared_construct`), never guessed. The subset is listed in contracts/q10-input-records.md.
- **Rationale**: q10-rule-v2 §4(1) requires NE5''s own reader; a full MGL parser in the oracle would duplicate the
  product and is not needed for Q10 (fail-closed covers the rest).
- **Alternatives**: link the product MGL parser (forbidden, FR-009); a full independent MGL grammar (rejected: size,
  no Q10 benefit).

## R4 Whitelisted transforms and export rules

- **Decision**: NE5' reproduces exactly the §2 whitelist: MGL repeat, loop, pattern expansion, merge, declared tick
  conversion and declared clamp at the song end E; export rules: declared tick rounding, clamp at E, role to track and
  channel map. A transform named in a record but not in the whitelist, or applied without a declaration, yields
  `unattributed` (reason `undeclared_transform`). Depth bound 32 (typed refusal above).
- **Rationale**: q10-rule-v2 §2, §4(2); R7-4a/4b/4e fixtures.

## R5 Multiplicity matching

- **Decision**: rebuilt events and SMF events are matched as multisets of canonical tuples (MG-1148). For each tuple,
  rebuilt sources are consumed in a stable order (window index, answer offset, transform chain); SMF copies beyond the
  rebuild count are `unattributed` (`multiplicity_exhausted`); rebuild copies missing from the SMF are an export
  difference (rebuild ≠ SMF, no note to label: origin "-").
- **Rationale**: R7-1a/1b/1c, B09, R7-4e; q10-rule-v2 §3(b), §4(3).

## R6 Classifier

- **Decision**: per song, collect every failure from three stages, then classify by §6 order and §7 precedence:
  record failures (instrument if the wire record is missing, or the wire record proves an intact answer, or label or
  identity is false; else ambiguous), rebuild failures (model; product-defect or route flags per the failure kind),
  sidecar failures (instrument, only when records are intact and rebuild passes). The class is model if any model
  failure, else instrument if any, else ambiguous; every other failure is a flag. A record failure removes the affected window from the
  rebuild and from the multiset comparison: SMF notes with an on tick in that window's declared range [start, end) are
  set aside (no origin failure for them), and a false run label or binary identity sets aside every window. Otherwise
  B13, R7-3e, R7-6c..6h, X03, X05 and X06 would also show a model-caused multiset difference and be misclassed. A record
  failure stops the rebuild of
  the affected window only; other windows are still rebuilt so model failures elsewhere are seen (X04).
- **Rationale**: q10-rule-v2 §6-§7; X04 needs both a model failure and an instrument flag in one song.
- **Note**: §6 decides stage 2 "with records intact" and stage 3 "with records intact and rebuild equal". Under §7
  precedence, a song with a record failure in one window and a rebuild failure in another is model with an instrument
  flag. The sidecar is checked only for notes whose window passed the record check and whose rebuild matched; a
  sidecar failure there is an instrument failure, so a song with an ambiguous record failure in one window and a
  sidecar failure in another is instrument (§7 "instrument-caused if any") with the ambiguous failure as a flag. No
  fixture row has that mix; the choice is the conservative one for the pilot no-go and is reversible.

## R7 Flags

- **Decision**: flag vocabulary fixed in data-model.md: `product_defect`, `product_defect_exporter`,
  `product_defect_silent_fallback`, `product_defect_partial_export`, `route_configuration_defect`, `instrument_flag`, `ambiguous_flag`.
  The expectation file maps the case file's free-text flag column to these names one to one.

## R8 Sets, pilot and sensitivity

- **Decision**: a set file lists cells (`cell_id`, `arm`, `case` = a song fixture id, `role` = pilot or main,
  `other_failing_checks` = none for all fixtures). The set report counts initiated cells and classes and flags per
  arm; pilot verdict is `no-go` iff any pilot song is instrument-caused (§8), else `go`; sensitivity membership is
  `excluded` iff the song's only failing check is Q10 with class instrument or ambiguous, else `stays_failure`.
- **Rationale**: q10-rule-v2 §8; P01-P05, S01-S04.

## R9 Q sealing, quiet windows, forbidden folders

- **Decision**: (a) console output is only the verdict line and the report path; per-arm counts are written only to the
  set report file. (b) NE5' refuses any input or output path with a component equal to `MidiGenesis-out` or
  `r6-holdout` (refusal `ne5.path.forbidden`), and its CTest reads only in-tree fixtures and writes only under the test
  build folder. (c) Quiet windows follow the one machine-wide convention (lead decision 2026-12-10, shared with MG-1145 and
  MG-1152): the marker file `.claude/worktrees/build-tokens/quiet-window` in the main checkout, with protected roots
  listed in it or in the sibling `protected-roots.txt`; no run starts while it exists. "No run on study cells before
  their last end record" is an operating rule: the quickstart and the operator runbook state it, and the feature's
  only automated run is the fixture CTest. The frozen bin-root, freeze worktree and reserve-build binaries are never
  named as inputs or outputs by the test.
- **Rationale**: FR-006, FR-010; the shared marker is the machine-readable quiet-window signal, and the fixture-only
  endpoint needs no second one.
- **Alternatives**: an environment flag that blocks runs (rejected: not machine-wide across agent shells;
  `MG_QUIET_WINDOW` stays a test override of the shared convention only).

## R10 Frozen version record and the changed-binary test

- **Decision**: `ne5 freeze --rule <f> --cases <f> --out <record>` creates the record with create-new semantics
  (refuses `ne5.freeze.exists` when present). Every Q10 run requires `--frozen <record>` and checks, before reading any
  song: own identity hash (MG-1148) = record's, sha256 of the given rule and case files = record's. Refusals:
  `ne5.version.changed_binary`, `ne5.version.changed_rule`, `ne5.version.changed_cases`. The test makes the changed
  binary by copying the endpoint into the test folder and appending one byte (trailing data; the program still loads)
  and runs the copy against a record frozen from the original.
- **Risk**: on macOS arm64 an appended byte may invalidate the ad-hoc code signature so the copy does not start. Then the
  test re-signs the copy ad hoc (`codesign -s - -f`, part of the Xcode command line tools already required by macos-ci)
  before running it; if that is not available the macOS step fails loudly, never skips.
- **Rationale**: FR-008, SC-004; the endpoint's identity hash includes the binary bytes, so one appended byte changes it.

## R11 Research input files in the tree

- **Decision**: byte copies of q10-rule-v2.md and q10-cases-v2.md under `tests/oracles/ne5/q10/inputs/` with
  `SOURCE.md` (path, research/paper commit 430ab711d, sha256). The test first checks both copies against the pinned
  sha256 values and refuses on mismatch; `expected.tsv` records the case file's sha256 and the test refuses when it
  differs (FR-007).
- **Rationale**: the freeze record must hash the files NE5' was built against, and the test must run offline from the
  tree. These are research input files, not Spec Kit files, so the single-home rule for specs does not apply.
- **Alternatives**: read from research/paper at test time (rejected: git access in a test, branch may move).
