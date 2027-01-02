# Feature Specification: MG-4111 Every program names the commit it was built from

**Feature Branch**: `fix/record-build-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-4111: "midigenesis --version prints only 0.1.0, so a published build folder cannot show which commit it is"; acceptance AC-1..AC-4; lead ruling of 2026-12-22 on AC-3 and on the drop check.

## The fault, checked on 2026-12-22

- `midigenesis --version --json` already prints `sourceCommit`, with `-dirty` or `unknown` (MG-645). It is taken only when the build folder is configured. Builds never configure again by themselves, so a build folder keeps the commit of its last configure through every later build.
- Seen in a published drop: `C:/GIT/MidiGenesis-tmp/build-proto-1996e5c352/bin/midigenesis.exe --version --json` names `6322d454fcd43ccd4c460dda033c3e022799d299`, 7 commits behind the folder's 1996e5c352. A wrong commit is worse than none.
- Extent (research, 2026-12-22, C:/GIT/MidiGenesis-tmp/research-r/drops-commit.tsv): 22 of 38 drops report another commit than their folder name. This is the reason for the check at publishing time (US3); no old drop is changed.
- The text forms name no commit: `midigenesis --version` prints `midigenesis 0.1.0`; `mg_evidence --version` prints `mg_evidence/1 (MG-906)` and its JSON form has no commit.
- The commit already reaches two outputs: every export manifest holds the build object (`build`, the same object as `--version --json`), and the metrics batch's scorer digest is computed over a text that includes the commit (Assumptions).
- `cmake/merge_drops.cmake` (named in the lead's note) does not exist; `merge_drops.cmake` is a test of MG-4159 about song merges (tests/cli/studio/branch/), not about build drops. The drop check of US3 goes beside `cmake/drop_match.cmake` (MG-3693), which already reads a drop folder and its SHA256SUMS.

## Clarifications

### Session 2026-12-22

- Q: What do outputs other than `--version` keep (AC-3)? → A (lead ruling): export manifests keep their `build` object and `environment.toolchain.sourceCommit`; both name the same commit, from now on the true one. MIDI, MGL, project files and metric values contain no commit; the test searches one export for it and does not compare two. "Project files" means the song file `.mgproj`: the song archive and a workspace's stored versions keep the record of the build, commit included. Stored records are never rewritten.
- Q: What does a program say without git or outside a repository? → A (lead ruling): `unknown`, never an older value.
- Q: Which text forms change? → A (lead ruling): both `midigenesis --version` and `mg_evidence --version` show the commit. Other programs' text forms stay as they are; their JSON forms that use the shared build object get the true commit with no change of their own.
- Q: The metrics batch digest includes the commit; does it change? → A (lead ruling, then research's answer, 2026-12-22): the line stays and now gets the true commit, so the digest changes at every commit; tables that are compared must come from one build. No registered study compares the digest between builds (Assumptions).
- Q: Does the field `sourceCommit` of `--version --json` change? → A (research, 2026-12-22): no. The registered run check (scripts/experiments/run_experiment.py `VERSION_FIELDS`, tools/evidence/runner_checks.cpp, tools/evidence/selfcheck.cpp) compares it; its name and its format (40 hex characters, optional `-dirty`, or `unknown`) stay as they are.
- Q: Short or full commit? → A: the text forms show the first 10 characters; the JSON field `sourceCommit` keeps the full 40 characters with its `-dirty` suffix, as its readers expect (MG-645).
- Q: How is scenario 3 of US1 (a new commit after the last configure) tested without a second build? → A: the step that takes the commit runs on its own against a temporary git repository the test creates (two commits, a changed file, no repository), and the test checks the value it writes each time; the full-build check of US2 is read from the build tool's log after the shared build. Where git is missing, the test says so by name and checks only the `unknown` case.
- Q: How long may taking the commit add to a build? → A: at most 5 seconds on this repository (one `git rev-parse` and one `git status`); a build with no change of commit writes nothing, so nothing is compiled.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A program says which commit it is (Priority: P1)

Someone holding a program (a published drop, a slot build, a gate build) asks it which commit it was built from and gets the commit of its last build, not of its last configure.

**Why this priority**: every record that names a build relies on this answer; today it can be wrong by many commits.

**Independent Test**: build, commit a change, build again without configuring; `--version` names the new commit.

**Acceptance Scenarios**:

1. **Given** a clean checkout at commit C, **When** `midigenesis --version` runs, **Then** it prints `midigenesis 0.1.0 commit <first 10 characters of C>`, and `--version --json` has `"sourceCommit": "<C>"`.
2. **Given** the same tree with a changed file, **When** the program is built and `--version` runs, **Then** the text form ends `commit <C10> with changes` and the JSON form has `"<C>-dirty"`.
3. **Given** a build folder configured at C and built again after a new commit D without configuring, **When** `--version` runs, **Then** it names D (the fault of 2026-12-22).
4. **Given** a source tree that is not a git repository, or a computer without git, **When** the program is built and `--version` runs, **Then** it prints `commit unknown` and `"sourceCommit": "unknown"`, never an earlier commit.
5. **Given** `mg_evidence --version` and `mg_evidence --version --json`, **When** they run, **Then** the text form ends `commit <C10>` (or `with changes`, or `unknown`) as in scenarios 1-4, and the JSON result has `sourceCommit` with the same value as `midigenesis --version --json`.

---

### User Story 2 - A new commit costs one small file (Priority: P1)

A developer commits and builds again; only one small source file is compiled again, so the build stays fast.

**Why this priority**: the commit must be taken at every build, which must not make every build a full rebuild.

**Independent Test**: build twice at the same commit, then once after a commit; count the compiled files.

**Acceptance Scenarios**:

1. **Given** a built tree, **When** it is built again with no change at all, **Then** no source file is compiled again.
2. **Given** a built tree, **When** a commit is made and the tree is built, **Then** exactly one source file is compiled again (the one that holds the commit); programs that contain it are linked again.

---

### User Story 3 - A published drop names its own commit (Priority: P2)

Whoever publishes a drop folder (`build-proto-<sha>`) runs one check; it refuses the drop when a program in it names another commit.

**Why this priority**: drops are read by Music and research; a drop that names the wrong commit misleads every later record.

**Independent Test**: the check on a planted drop folder whose program names another commit.

**Acceptance Scenarios**:

1. **Given** a drop folder `build-proto-<sha>` whose programs all name `<sha>` (clean), **When** the check runs, **Then** it ends with exit 0 and names each program it read.
2. **Given** a drop whose `midigenesis.exe` names another commit, **When** the check runs, **Then** it ends with exit 1 and names the program, the commit it names and the folder's commit.
3. **Given** a drop whose program names `<sha>-dirty` or `unknown`, **When** the check runs, **Then** it refuses the same way (a drop is built from a clean commit).
4. **Given** a folder whose name has no commit, without `-DCOMMIT`, **When** the check runs, **Then** it refuses with exit 3 and writes nothing.

---

### User Story 4 - Outputs other than the build object do not change (Priority: P1)

A song exported by two builds of different commits is the same song: its MIDI, MGL, project file (`.mgproj`) and metric values are byte for byte the same.

**Why this priority**: golden files, hashes and stored records compare these bytes; a commit inside them would break every comparison at every commit.

**Independent Test**: export a fixture song and search the outputs for the build's commit; a planted output that contains it is caught.

**Acceptance Scenarios**:

1. **Given** a fixture song exported with `midigenesis` (MIDI, MGL, project), and analysed with every metric, **When** the outputs are searched for the 40-character and the 10-character commit of the program, **Then** neither occurs, except in the manifest's `build` object and its `environment.toolchain.sourceCommit`.
2. **Given** a planted copy of the MIDI file, of the MGL text or of the project file that contains the commit, **When** the same search runs, **Then** it finds the commit in each.
3. **Given** the existing golden tests, **When** they run on a build of this branch, **Then** they pass unchanged (no golden file changes on this branch).
4. **Given** the guide pages whose checked examples show `midigenesis --version` (docs/guides/quickstart.md, two examples), **When** the documentation check runs, **Then** the examples show the new text form with the commit left open (`midigenesis 0.1.0 commit ...`), so they hold at every commit.

### Edge Cases

- A build without git, a source tree outside a repository and a git command that fails all give `unknown`; the earlier value is never kept.
- Builds made before this feature may name the commit of their last configure. For them, the drop folder's name and its SHA256SUMS are the reliable source; stored records that name such a commit are never rewritten.
- A tree with only untracked files counts as changed, as in MG-645.
- `--version` with another argument keeps its usage error (exit 2).
- Several build trees of one checkout each take the commit at their own build.
- Taking the commit adds at most 5 seconds to a build (Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The commit and whether the tree had changes MUST be taken at every build, not only at configure; the value MUST be `unknown` when git or the repository is not there.
- **FR-002**: `midigenesis --version` MUST print `midigenesis <version> commit <10 characters>`, followed by ` with changes` for a changed tree, or `midigenesis <version> commit unknown`; `--version --json` MUST keep its fields, with `sourceCommit` naming the commit of the build.
- **FR-002a** (2026-12-31, "every program"): the text forms of `midigenesis_ws --version` and `midigenesis_ws_mcp --version` MUST end with the same commit text.
- **FR-003**: `mg_evidence --version` MUST print its version followed by the same commit text as FR-002; its JSON result MUST add `sourceCommit` with the same value as `midigenesis --version --json` of the same build.
- **FR-004**: A build with no change MUST compile no file again; a build after a commit MUST compile exactly one file again.
- **FR-005**: MIDI, MGL, project files and metric values MUST NOT contain the commit; "project files" means `.mgproj`, not the song archive, which keeps the record of the build. Export manifests keep their `build` object and `environment.toolchain.sourceCommit`, which names the same commit; the search of an export leaves out these two members and nothing else. No golden file and no stored record changes on this branch.
- **FR-006**: A drop check (`cmake -DDROP=<folder> [-DCOMMIT=<sha>] -P cmake/drop_commit.cmake`) MUST run `--version --json` of each of midigenesis, midigenesis_ws, midigenesis_ws_mcp and mg_evidence found in the drop's `bin/` (a missing one is named; none found is exit 3), compare `sourceCommit` with the folder's commit, end with exit 0 when all match, 1 naming each program that differs (another commit, `-dirty`, `unknown`), 3 when the folder or its commit cannot be found; it MUST write nothing.
- **FR-007**: The tests MUST plant: a build-time value of another commit (scenario 3 of US1, through the step that takes the commit, run on a planted repository), no git (scenario 4), a changed tree, a drop with one program of another commit, a `-dirty` drop, a folder without a commit, and a MIDI file, an MGL text and a project file that contain the commit.

### Key Entities

- **Build commit**: 40 hexadecimal characters, optionally followed by `-dirty`, or `unknown`; taken at each build.
- **Drop folder**: `build-proto-<sha>` with `bin/` and `SHA256SUMS` (resume rules of 2026-12-21).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 scenarios of US1 give the stated text and JSON value.
- **SC-002**: 0 files compiled on a build without change; 1 file compiled after a commit; taking the commit adds at most 5 seconds.
- **SC-003**: 4 of 4 drop cases of US3 give their exit code and message; the drop of the fault (a program 7 commits behind its folder) is refused.
- **SC-004**: 0 occurrences of the commit in the exported MIDI, the MGL text, a saved project file and all metric values; 3 of 3 planted copies are caught; 0 golden files changed; 2 of 2 checked examples of `midigenesis --version` in docs/guides/quickstart.md show the new text form, and the documentation check passes.

## Assumptions

- The metrics batch scorer digest (src/analysis/metrics_batch.cpp:222-228) is computed over a text that holds the commit, so with this feature it changes at every commit instead of at every configure. Readers found by search: `studio metrics-batch` prints it with `source_commit` (src/cli/studio/studio_metrics_batch.cpp:93, 120); every row of a metrics table carries it (`scorer_sha256`); the Lakh tools refuse a table whose rows differ in it (tools/evidence/lakh.cpp:558, lakh_stats.cpp:154) and a genre table whose digest differs from the Lakh table's (tools/evidence/lakh_stats.cpp:586); the groove reference records it (tools/evidence/groove_reference.cpp:609-610). After this feature, a table scored by a build at another commit than the Lakh table is refused where it was accepted when both builds had the same stale configure. Research (2026-12-22): no registered study compares the digest between builds; lakh.cpp and lakh_stats.cpp compare it only between rows and tables of one study, and groove_reference.cpp only records it. So the computation stays as it is and gets the true commit; tables that are compared must come from one build. The hashed text holds the commit with its `-dirty` part, so a build with uncommitted changes never gives the digest of the clean commit. Two builds at the same commit with different uncommitted changes still give the same digest; hashing the program file itself is out of scope for this feature.
- `studio replay --require-build` compares the whole build object, the commit included. With this feature it refuses a transcript (`studio.replay.build`, exit 7) as soon as the replaying program was built from another commit than the recording one; before, two builds with the same stale configure were taken as one. That is what the option asks for. Without it, a replay by another build only gives a warning and `build_match: false`.
- Programs that print only a text `--version` (midigenesis_mcp, midigenesis_studio_core, midigenesis_ws text form) keep their text; the drop check reads the programs whose JSON form prints the shared build object.
- Drops are published by hand by the integration builder (resume rules); the drop check is the step they run before updating build-proto-LATEST.txt.
