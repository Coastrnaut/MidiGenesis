# RP-170 Golden, oracle and hash-fixture churn (Rounds 3-5)

> Note 2026-12-05: the Python scripts named here were current when this was written. The Round 6 tooling work (MG-836..869) has since replaced most of them with `mg_repo_check`, `mg_ledger` or `cmake -P` under the same CTest names; `docs/lab/process/cpp-tooling-renames.md` maps the old names to the current tools.

Research write-up for the engineering session. It is a proposal only: no product change and no MG id.
Script: `docs/lab/eng-support/tools/rp170_golden_churn.py` (stdlib, read-only git, `python -I`). JSON goes to the
gitignored `out/rp170/golden-churn.json`. Two runs gave byte-identical output.
Spec: `specs/rp-170-golden-churn/`.

## Window and definitions

- origin/main at `6ddeb8b0` has 1,929 commits (1,586 non-merge). Rerun with
  `--ref 6ddeb8b0e1f9e4240af4114debce01147f2188ce` to reproduce these numbers. The window is the whole history, because the
  repository starts at a squashed import on 2026-11-30.
- The Rounds 3-5 subset starts at `c33f5354` (2026-11-30 18:00) and runs to 2026-12-03 20:55, about 75 hours. It has
  146 feature merges. All headline numbers below use this subset.
- **Fixture class**:
  - files under `tests/fixtures/**`;
  - `*oracle*.json`, `*sha256*`, `regression/library_*.txt` and `corpus.json`;
  - test sources in which a line changes only in a 16+ digit hex literal. "Strict" means that every changed
    non-comment line is such a line.
- **Re-pin event**: one modification (status M) of an existing fixture-class file. Additions, deletions and renames
  do not count (0 renames).
- **Separate re-pin commit**: a commit with a re-pin event and no product change (nothing under `src/`, no CMake file).

## Results

| Measure (Rounds 3-5) | Value |
|---|---|
| Re-pin events | 76 (28 co-changed with product code, 48 in separate commits) |
| Commits with a re-pin | 29, of which 16 are separate re-pin commits |
| Commits whose message says re-pin, moved pins or goldens refreshed/regenerated | 10 |
| Lines per re-pin event | median 2, p90 6, total 379 (per commit: median 4) |
| Feature branches with a separate re-pin commit | 8 of 146 (5.5%); any re-pin: 15 of 146 (10.3%) |
| Lead fix-ups on main after a merge (separate re-pin commit outside any branch) | 5 |
| Re-pins after a failed gate recorded in a message | 0 real. The rule matched 3, all MG-616 corpus work ("red on the unrepaired corpus" is a TDD red phase, not a lead gate) |
| Product hash constants re-pinned (`kModelReferenceSha256`, `kMglSchemaSha256`) | 3 commits after the import |

The line counts understate the cost. Each MCP golden stores the whole `tools/list` reply on one JSON line of up to
231,953 bytes. A "2-line" re-pin rewrites about 232 KB that nobody can review by eye.

### Top churners

| # | File | Re-pins R3-5 (all) | Separate | Owning test | Assertion |
|---|---|---|---|---|---|
| 1 | tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl | 19 (33) | 10 | `tests/cmake/mcp_stdio_test.cmake` via mcp stdio tests | exact bytes (STREQUAL after CR strip and `@VERSION@`) |
| 2 | tests/fixtures/mcp/interop/modern_2026-07-28.expected.jsonl | 14 (28) | 7 | same | exact bytes |
| 3 | tests/fixtures/mcp/interop/resources_2026-07-28.expected.jsonl | 5 (5) | 3 | same | exact bytes |
| 4 | tests/fixtures/mgl/corpus/corpus.json | 3 | 3 | `tests/unit/test_mgl_corpus.cpp` | exact MIDI/text SHA-256 per plan; a changed pin must keep its previous hash and a reason |
| 5 | tests/core_standalone/songwriter_guide_check.cpp | 2 | 1 | itself | exact SHA-256 of the composed prompts, plus a byte-size budget |
| 6 | tests/fixtures/mgl/compile/oracle.json | 2 | 1 | `tests/unit/test_mgl_compiler.cpp` | exact: hand-computed notes for exact.mgl, plus a `reference_midi_sha256` "regression lock, not an independent oracle" |
| 7-15 | the nine corpus songs and ex11 (`tests/fixtures/mgl/corpus/**.mgl`) | 2 each | 2 | `test_mgl_corpus.cpp`, `mgl_lint_check.cpp` | the songs are inputs that MG-616 edited on purpose; the exact MIDI hash is in corpus.json, lint counts are a property |
| 16 | tests/fixtures/round5/pre-repair/pre_repair.json | 2 | 2 | `mgl_theme_follow_check.cpp`, `test_mgl_corpus.cpp` | exact text and MIDI SHA-256 |
| 17 | tests/fixtures/round5_journeys/oracles/provider_failure_offline.json | 1 | 1 | `round5_journeys_check` | exact canonical JSON (has `--write-oracles`) |
| 18 | tests/fixtures/listening_loop/* | 1 each | 0 | `preference_loop_check.cpp` | property (computed shares, text) |

Of the 76 events, 38 (50%) were the three MCP goldens. Of the 33 MCP golden commits in all history, 29 changed the
`tools/list` line and 4 changed `resources`. None was a pure hash swap.

### Triggers

These are the product subsystems in the same commit or the nearest earlier product commit; one event can count for
several:

| Subsystem | Events |
|---|---|
| src/mcp | 10 |
| src/mgl | 9 |
| src/composer | 6 |
| src/analysis | 5 |
| src/cli | 5 |
| unknown | 4 |
| src/orchestration | 3 |
| src/gui | 2 |
| others | 1 each |

By hand, the separate commits fall into three groups:

1. **Tool-catalog changes** (a tool added or a description edited) re-pin the MCP goldens. This is 10 of the 16
   separate commits, including 4 of the 5 lead fix-ups. Those fix-ups follow merges such as "interop fixtures after merging MG-623, MG-627
   and MG-630". Each branch regenerated the golden against its own catalog, so after two merges the file was stale
   again: a semantic merge conflict that git does not show.
2. **Cascading hashes.** A model-reference or schema text edit changes `kModelReferenceSha256`. That constant is
   embedded in the MCP `resources` description and in the composed-prompt pins (MG-617, MG-620, MG-628). One doc
   edit therefore re-pins four places: a header, two goldens and `songwriter_guide_check.cpp`, plus
   `ab-protocol.md`, which is outside the fixture class.
3. **Intended behaviour changes**: MG-616 corpus repair and MG-637 TENSION/CADENCE. These moved `corpus.json`,
   `oracle.json` and the journey oracle. The re-pins are correct and carry reasons.

Good practice already in place: `regression_tool repin` writes `library_v(N+1).txt`, never overwrites and requires a
reason (v2 and v3 came from MG-637). `corpus.json` keeps `previous_midi_sha256` plus a reason. The MCP goldens have
neither.

## Estimated time cost

These are assumptions, not measurements; substitute your own numbers:

- 16 separate commits × 10 min (rebuild the server, regenerate, check the diff, commit) = 160 min;
- 28 co-changed events × 2 min = 56 min;
- 5 lead fix-ups × 30 min (a clean rebuild, the MCP suite, and blocking the merge queue) = 150 min.

That is about **6 hours over 75 hours of Rounds 3-5**, roughly 8% of wall time if the lead's serial work is the
bottleneck. About 60% of it is MCP golden churn.

## Proposals (engineering backlog)

**P1. Structured MCP interop oracle instead of whole-stdout bytes.**
Problem: 38 of 76 events and 4 of the 5 lead fix-ups come from one-line, 232 KB goldens.
Acceptance criteria:
- (a) The stdio test keeps exact checks on protocol shape: ids, jsonrpc, exactly one of result/error, line count and
  stderr.
- (b) `tools/list` is compared as the sorted set of tool names plus a per-tool schema digest stored one tool per line,
  so adding a tool changes exactly one line.
- (c) Embedded content hashes are masked like `@VERSION@` (`@MODEL_REF_SHA@`, `@SCHEMA_SHA@`) and checked against the
  header constants instead.
- (d) Replay over the 33 historical MCP golden commits: at most 1 changed golden line per added tool and 0 golden
  changes for a model-reference text edit.

**P2. One `--update-goldens` front end with a diff report.**
Problem: there are three regeneration paths with different rules (`mcp_refresh_goldens.py`, `regression_tool repin`,
`round5_journeys_check --write-oracles`), and the corpus and composed-prompt pins are edited by hand.
Acceptance criteria:
- (a) One command regenerates every golden class from the built binaries.
- (b) It writes a report listing every changed file with old and new hashes, changed line or tool counts, and the
  reason given with `--reason`, which is mandatory.
- (c) It refuses to run on a dirty tree or a stale build.
- (d) After a merge, running it on main reproduces each of the 4 historical MCP lead fix-ups byte for byte.

**P3. Separate determinism hashes from behaviour goldens.**
Problem: one class of hashes guards reproducibility, the other is a convenience snapshot ("regression lock, not an
independent oracle"), but both look the same and are re-pinned the same way.
Acceptance criteria:
- (a) Each pinned hash is labelled `determinism` or `behaviour` in a manifest.
- (b) A `determinism` pin can change only with a regression-library-style new version and reason. Changing one in
  place fails CI.
- (c) `behaviour` pins that guard structure get a property or tolerance check next to the hash. For example:
  hand-computed notes as in exact.mgl, metric values within a stated tolerance, strong-beat fit ≥ a threshold.
- (d) The manifest lists every hash constant now in `tests/` and `include/`.

**P4. CI check that every re-pin cites its cause.**
Problem: 16 separate re-pin commits, of which 11 do not use re-pin wording; `corpus.json` records reasons and the MCP goldens
do not.
Acceptance criteria:
- (a) A governance check fails when a commit modifies a fixture-class file without one of: a product change in the
  same commit, a `Re-pin-cause: <sha or MG id>` line in the message, or a reason entry in the fixture.
- (b) Replayed over Rounds 3-5, it flags no more than the 11 separate commits that lack such wording today. A negative
  self-test covers each of the three allowed forms.

**P5. Stop hash cascades.**
Problem: one model-reference edit re-pins the header, two goldens, the prompt pins and a doc (3 commits).
Acceptance criteria:
- (a) Derived artefacts read the hash from the header at test time instead of copying it.
- (b) A model-reference text edit then changes exactly one checked-in hash.

## Keep exact (the paper relies on these)

The paper's X1 determinism result (72/72 `generate`, 60/60 `mgl compile` byte-identical) and its pinned-build claims
rest on exact replay. None of the proposals weakens these tests:

- `cli.mgl_compile_deterministic_midi`, `cli.mgl_compile_deterministic_project` and `cli.mgl_corpus_reproduce`:
  run-to-run byte comparisons. They were never re-pinned in the window.
- `cli.reproduce`.
- `core.regression_library` with `tests/fixtures/regression/library_vN.txt`, which pins the SMF export bytes, stays
  versioned and needs a reason.
- The `midi_sha256` corpus pins in `test_mgl_corpus.cpp` and the pre-repair text and MIDI pins in
  `mgl_theme_follow_check.cpp` and `melody_guards_check.cpp`. They keep their previous hash and reason.
- The hand-computed exact.mgl oracle in `oracle.json`.

## Limitations

- Failed gates are rarely recorded: gate runs re-run steps in place, and only passing manifests are committed. The
  post-failed-gate count rests on messages and is a lower bound. The lead fix-up count is a proxy.
- Trigger attribution for commits outside a branch falls back to the nearest product commit on first-parent order,
  which is noisy. The three groups above were checked by hand from the commit messages.
- Doc pins outside the fixture class are not counted, for example the composed-prompt pins in `ab-protocol.md`.
