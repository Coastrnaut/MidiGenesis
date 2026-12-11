# w3-s20: missing and partly-done ideas (slice 20, pin f91f77541)

## Evidence comparison tool (`mg_evidence equiv compare`)
- R-IDEA-13000 (missing): list every differing leaf with ULP and tolerance flags; 0 fields compared must fail. The tool keeps only the first difference, so research needs a separate script to judge values.
- R-IDEA-13001 (missing): path-scoped `--exclude` with a value check. A bare name is dropped at every depth and can hide key-mode and verdict differences.
- R-IDEA-13002 (missing): tolerance class from whole key tokens or a schema. Substring matching gives `expected_*` the log/exp tolerance.
- R-IDEA-13003 (partly done): recompute one entry from its stored run folder and compare it with the record, ignoring the runner's 13 keys. Only full re-runs (`reproduce`) exist today.

## Build and run provenance
- R-IDEA-13005 (missing): `mg_evidence --version --json` should name its source commit, compiler and fpMode, as the other CLIs do.
- R-IDEA-13006 (missing): store the per-request timeout in AI run summaries and wire logs. Today it is checked only from the operator's command line.
- R-IDEA-13007 (missing): built-in model/effort/timeout provenance check per paid line. The check exists only as a research script.

## Exported MIDI comparison
- R-IDEA-13008 (partly done): a musical comparison of byte-different songs that covers every event type (CC, program, pitch bend, sysex, dangling note-ons). Evidence compare uses sha256 only, and `smf diff` stops at the first difference.

## Custody, offline and run tooling
- R-IDEA-13009 (missing): C++ MANIFEST/bin-root checks, custody tar pack/unpack with an inner index and holdout refusal, and an EOL check.
- R-IDEA-13010 (partly done): a no-shell runner that saves raw stdout, writes a run record and keeps prompt text out of logs. mg_job_run only manages the process tree.
- R-IDEA-13011 (partly done): an offline harness for Linux and macOS legs (namespace or sandbox, clean env and HOME, key check, no-wire count). The offline probe only reports endpoints.
- R-IDEA-13012 (missing): port the three pinned Track A Python helpers to C++. They fall outside the scripts/experiments retirement group G19.
- R-IDEA-13013 (missing): a pinned command that rebuilds the per-brief arm differences (ITT and per-protocol) from the attribute outputs (open item O6).
- R-IDEA-13015 (partly done): an expected test list per OS with skip reasons, checked against the run. Today only the `windows_only` label exists.

## Process and research
- R-IDEA-13018 (partly done): a committed "window closed" format for the quiet window (dup-of R-IDEA-0060).
- R-IDEA-13019 (missing): decide on the 0 USD engine seeds 6-10 (dup-of R-IDEA-8054).
- R-IDEA-13023 (partly done): remove the offline execution-root worktrees after XC-29 and report it.
- R-IDEA-13024 (missing): re-rate link directness with a second independent reader from full-text extracts.
- R-IDEA-13025 (partly done): the limitation sentence is in the manuscript, but the owner has not yet accepted the narrower literature scope, and the 12 newer contrary entries are unchecked.
