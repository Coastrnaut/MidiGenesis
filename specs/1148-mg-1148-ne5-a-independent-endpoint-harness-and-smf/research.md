# Research: MG-1148 NE5' a

No NEEDS CLARIFICATION remained in the Technical Context. Each decision below is a documented reversible default.

## R1. Where the endpoint lives and how it is built

- **Decision**: a new oracle target `mg_oracle_ne5` in `tests/oracles/ne5/`, registered with `mg_add_oracle_target`
  (default list `oracles`), reusing the MG-1037 independent reader (`smf.cpp`), reporting pairing (`tuples.cpp`),
  `sha256.cpp` and `metric_family/json.cpp`.
- **Rationale**: the oracle list is what `governance.oracle_independence` already checks (no product link, include
  directory or product header include); reusing the MG-1037 reader keeps one independent SMF parser (FR-004) whose
  error offsets and pairing are already contract-tested.
- **Alternatives**: a `tools/` program (rejected: tools may link mg_core and are not covered by the oracle check); a
  second SMF reader written for NE5' (rejected: duplicates MG-1037 without adding independence from the product).

## R2. Configure-time link check

- **Decision**: `IndependenceCheck.cmake` defines `mg_ne5_assert_independent(<target>)`, called through
  `cmake_language(DEFER DIRECTORY <top> CALL ...)` so it sees every link added later. It walks the same closure as
  `_mg_oracle_link_closure` (LINK_LIBRARIES, INTERFACE_LINK_LIBRARIES, aliases) and reads INCLUDE_DIRECTORIES and
  INTERFACE_INCLUDE_DIRECTORIES; any item named `mg_*` (other than `mg_oracle_*`), any `Qt*` item, or an include
  directory equal to or under `<source>/include` or `<source>/src` stops configuration with `message(FATAL_ERROR
  "ne5 independence: <target>: links product library <name>")` or `"... product include directory <dir>"`.
- **Rationale**: FR-002 asks for a configure-time refusal; the oracle check runs only at test time. Planted variants
  cannot sit in the main build (configuration would always fail), so `ne5.link_check` configures two planted
  `LANGUAGES NONE` projects (an INTERFACE target linking a stand-in `mg_core`, one naming the product include folder)
  plus one clean project, which needs no compiler and takes seconds. Product header includes in source text are
  caught by `governance.oracle_independence` (its source scan), which gains planted target `mg_oracle_planted_ne5`.
- **Alternatives**: only the test-time oracle check (rejected: FR-002 wording, F0 receipt row 10 asks that the checker
  cannot link product code at all); a generator-expression check at build time (rejected: harder to plant and read).

## R3. Endpoint identity hash

- **Decision**: a POST_BUILD step runs `HashSources.cmake`, writing `mg_oracle_ne5.sources` beside the binary: one
  line `<sha256>  <path relative to the source root>` per source, sorted by path. At run time the endpoint reads its
  own binary through `argv[0]` (made absolute with `std::filesystem`; refused with exit 3 when it does not name an
  existing file) and the manifest beside it. `endpoint_hash = sha256("ne5-endpoint-v1\n" + binary_sha256 + "\n" +
  sources_sha256 + "\n")`; all three values go into every report and `--identity` prints them.
- **Rationale**: FR-003 names both the binary and the sorted source list; relative paths keep the hash independent of
  the checkout folder; a POST_BUILD step stays current even with `CMAKE_SUPPRESS_REGENERATION` ON (a configure-time
  hash would go stale after a source edit).
- **Alternatives**: OS calls for the own path (rejected: standard C++ only, no platform seams in oracles); hashing
  sources at configure time (rejected: stale).

## R4. Song input form (window list, role map)

- **Decision**: NE5' reads a small song input file (`ne5-song-v1` JSON, contracts/ne5-reports.md): song id, SMF path
  (relative to the song file), SMF division, window list (id, start tick, end tick in that division), role map (track
  name to role). An absent or unreadable window list fails the song as `missing_record`; a division that differs from
  the SMF header fails as `division_mismatch`.
- **Rationale**: the spec assumes the window list and role map come from MG-1133/MG-1134 run records and are read as
  data, not defined here. Fixing NE5''s own input form now lets fixtures be hand-written today; the adapter from the
  MG-1134 sidecar into this form belongs to MG-1149 (it reads that sidecar for lineage anyway). MG-1144 (D1) and
  MG-1145 (G1) stay predecessor edges from the allocation (their record formats feed the later run inputs); no code
  of theirs is consumed by this slice.
- **Alternatives**: parse MG-1134 records directly (rejected: their schema is not merged yet and would bind this slice
  to product formats it must stay independent from).

## R5. Canonical event and ordering

- **Decision**: canonical event = (role, channel 0-15, track name, on tick, off tick, pitch, velocity) in raw source
  ticks (no 480 PPQ rescale, unlike the MG-1037 tuple layer, whose tuples drop the channel); pairs come from
  `oracle::pairNotes` (reporting mode). Order: role and track by byte-wise string compare, the integers numerically,
  in tuple field order. Identical events are one TSV line with count N.
- **Rationale**: q10-rule-v2 §4 step 3 names exactly this tuple with multiplicity; raw ticks avoid any rounding
  (FR-004).

## R6. Failure codes and fail-closed rules

- **Decision**: codes `smf_refused` (with offset, track, status), `missing_record`, `division_mismatch`,
  `missing_window`, `empty_track`, `unmapped_role`, `track_id_ambiguous` (two note tracks with the same name or a note
  track with no name), `unclosed_note`, `unmatched_off`. A song passes only with zero failures. On `smf_refused` (which
  includes the SMPTE division refusal of the reader) no TSV is written, only the JSON report with verdict `fail`.
  Every other failure still writes the TSV (useful for review) but the JSON verdict is `fail` and the exit code is 5 (MG-1023 table).
- **Rationale**: spec edge cases (never close notes silently, never guess a role) and US2 AS4 (no partial multiset as
  valid).

## R7. Path and window guards (FR-008, FR-009)

- **Decision**: the endpoint opens only `--song`, the SMF it names, its own binary and its manifest; writes only
  `<out>/<song_id>.multiset.tsv` and `<out>/<song_id>.ne5.json`, refusing (exit 7, nothing written) when either exists
  or when any input or output path has a component equal to `MidiGenesis-out` or `r6-holdout`. In this feature NE5' is
  run only by its CTest tests on repository fixtures; CTest runs and gates do not start while the machine-wide
  quiet-window marker `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout (the one convention of
  MG-1145 and MG-1152, lead decision 2026-12-10), so no separate quiet-window switch is built into the endpoint. Study inputs are out of scope (design v6.9 §11).
- **Rationale**: the frozen bin-root and freeze worktree paths are machine-specific and must not be committed
  (Principle I); fixture-only use plus the named-component refusal covers the run folders that have fixed names.
- **Alternatives**: the endpoint reading the shared marker and `protected-roots.txt` itself (not needed here: it runs
  only on repository fixtures through CTest; MG-1149 freezes the version and owns study-time runs).

## R8. Test shape

- **Decision**: `Ne5Multiset.cmake` reads `contract/cases.txt`, first re-derives each `mid/*.mid` from `hex/` with
  `mg_oracle_smf --hex2mid` and checks `manifest.sha256`, then per case runs the endpoint into a fresh work folder and
  compares: exit code; the TSV after its header line byte for byte with `expected/<case>.multiset.tsv`; the header's
  hash equal to `--identity`; the JSON verdict and failure codes with `expected/<case>.verdict.txt`. It runs each pass
  case twice into two folders and compares whole files (SC-004), and checks the no-overwrite and refused-path cases.
  Judged by exit code (FATAL_ERROR on any failure), like `oracle.lock_contract`, so `governance.r6_test_honesty` needs
  no entry.
