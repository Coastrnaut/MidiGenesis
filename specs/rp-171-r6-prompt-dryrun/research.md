# Research: findings of the dry-run (RP-171)

Baseline origin/main fc24fa1b. Class: S = feature-specific, T = template-wide (gets a validator check).

| ID | Section | Property | Evidence | Class | Decision (fix) |
|----|---------|----------|----------|-------|----------------|
| F1 | R6-230 | completability | `fix/r5-prompt-key-parser` (0770f7e8) is not an ancestor of origin/main; no feature owns its merge; R6-230 must refuse until `merged` | S | New feature R6-246 merges it (pre-freeze product feature, so it precedes R6-230); tempo branch 16d16a5c is red phase only, default `excluded`, recorded by R6-246; validator: the owner of the key-parser merge precedes R6-230 |
| F2 | R6-230, R6-002, P6 | provision | R6-003 prints `midigenesis --version --json` with 4 fields, no source commit; the runner checks "each binary" (midigenesis_ws, midigenesis_studio_core have no such flag) | S | R6-003 adds source commit and Qt flag; the runner and R6-230 check each configuration tree through its `midigenesis --version --json`; validator: R6-003 acceptance names the source commit |
| F3 | R6-230 | existence | CMakePresets: release and fp-fast-probe both use configure preset windows-msvc (binaryDir build/windows-msvc); build presets cannot target out/r6-evidence | S | CONFIGS text: `cmake --preset <configure> -B <dir>`, `cmake --build <dir> --config Release`; fp-fast-probe via CXXFLAGS=/fp:fast at first configure |
| F4 | R6-230, R6-245, R6-235, P6, every experiment | contradiction | `out/r6-evidence/<commit>` and `out/r6-holdout/` are relative; each agent works in its own slot (P1) so the paths resolve to different trees | T | P1 `{main}` placeholder (the main checkout) and an explicit exception for the two shared gitignored dirs; validator: every such path is prefixed `{main}/` |
| F5 | R6-221 and every experiment | contradiction | implement prompt runs `run_experiment.py Exx` without `--bin-root` (P6 requires it) | T | implement template adds `--bin-root {main}/out/r6-evidence/<commit>`; validator check |
| F6 | R6-230 | testability | failure "a build-changing feature merges after the freeze" maps to no test | S | governance.r6_evidence_build_record also fails on changes to build inputs after the freeze commit without a new record |
| F7 | R6-245 | testability | "24 file hashes" but 12 briefs + 12 sidecars + 12 songs = 36 files | S | 36 file hashes; hash-file format defined |
| F8 | R6-245 | provision | "the brief schema" does not exist on main; R6-004 (which writes sidecars) runs after R6-245 and may not be read | S | R6-245 commits tests/fixtures/r6/brief-targets.schema.json; R6-004 writes its sidecars to it |
| F9 | R6-245 | existence | "MGL language documentation" unnamed | S | name docs/mgl/README.md, docs/mgl/mgl-1.schema.json, docs/samples/*.mgl; no build; R6-235 checks the songs at unseal |
| F10 | R6-245 | contradiction | writes to the main checkout although P1 says work only in `{slot}` | T | covered by F4 (P1 exception) |
| F11 | R6-245 | testability | "the agent read an instrument file" is not detectable | S | authoring record lists every file read; the governance test fails on an instrument path; prompts.md allowed for the preamble and own section |
| F12 | R6-066 and 24 more | provision | Data and fixtures name R6-004 (and others) outside the predecessor closure | T | finalize step adds fixture-producer edges; validator check on the Data and fixtures line |
| F13 | R6-196 and 13 more | contradiction | engineering files under docs/lab/round6/ (contracts/, operator/, metric-cards/, ...): CLAUDE.md makes docs/lab outside docs/lab/engineering research-owned, and docs/lab/round6/ is the generator output | T | move to docs/lab/engineering/rounds/round6/...; validator: feature files under docs/lab/ only in docs/lab/engineering/, rendered text names docs/lab/round6/ only for research inputs |
| F14 | R6-196, R6-181 | contradiction | "16-field form"; entries have 23 fields (FIELDS) | T | count and names rendered from FIELDS; validator: every "N-field" / "N fields" mention equals len(FIELDS) |
| F15 | R6-196 | provision | acceptance uses the studio cookbook families (R6-072) not in the closure | S | add R6-072 as predecessor |
| F16 | R6-196 | completability | adds `--entry` to scripts/r6/run_experiment.py but its files omit it (batch disjointness blind) | S | add the file |
| F17 | R6-090 | contradiction | "Optional entries (the operator-authored arm) appear with not_run": no optional entry exists (optional extensions live outside the batches) | S | text: no optional entry is registered; optional extensions never enter the manifest |

No finding: R6-066 file/command names (plan_bridge.cpp, mgl_compile_guard.cpp, `midigenesis mgl compile`, `midigenesis_ws import`, MemoryWorkspaceStore, exit codes 4/5/7 of R6-061) and R6-221 commands (`studio reproduce`, `studio lab arm`, `studio adherence`, KeyEvidence::NotesOnly, R6-166 grammar) all exist on main or come from predecessors.
