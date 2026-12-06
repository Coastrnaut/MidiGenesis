# Feature Specification: Studio CLI guide and experiment cookbook

**Feature Branch**: `feat/mg-731-754-critique-cli-docs`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-738 (R6-072). Studio CLI guide and experiment cookbook: user and agent documentation for the studio family (overview, envelope, exit-code table, determinism flags, provider and consent rules, script mode) plus a cookbook with one worked, runnable recipe per Round 6 experiment family (ablation, calibration, persistence, edit contracts, provider fault grid, album), each executed by the docs test on fixtures with the mock provider only."

## Context

Theme T15 (scriptable studio CLI for experiments); informs paper reason C20-R3 and moves no claim. Round 6 experiments run the studio through its command line. A Claude Code session (desktop app Code tab or terminal) or the research lead must be able to learn and run the experiment procedures from the docs and the command catalog alone. Reproducibility checklists ask for complete, runnable procedures (Pineau et al. 2021, arXiv:2003.12206). The command catalog (MG-684) already documents each command's contract; this feature adds the guide a reader starts from and a cookbook of worked recipes, and checks both so they cannot drift from the commands.

## Clarifications

### Session 2026-12-06

- Q: Who reads the guide and how are recipes written? → A: Claude Code sessions and the research lead, from the Claude desktop app (Code tab) or a terminal, each in its own worktree. Every recipe is a plain command line that works the same from either; plain English, short sentences.
- Q: Where do the guide and the cookbook live? → A: The guide is the studio section of `docs/cli/README.md` (the public command-line reference, which already holds the exit-code and error-code tables; no separate exit-codes page). The cookbook is `docs/lab/reference/cli/cookbook-experiments.md`, beside the command catalog and the parity report (non-standard docs live under docs/lab; the R6 proposal named docs/cli/cookbook-experiments.md; reversible lead decision).
- Q: Which commands does each family's recipe use? → A: ablation: `lab arm` and `lab critic-ablation`; calibration: `lab plant`, `lab detect` and `lab rank`; persistence: `run --atomic` then `replay` of its transcript; edit contracts: `lock add`, an `edit apply` refused by the lock (exit 7), an allowed `edit apply` and `revision restore`; provider fault grid: `lab retry` on mock scripts with a fault schedule; album: `album create`, `album add-track`, `album order`, `album check`. Setup lines may use `midigenesis_ws import` to make a song folder.
- Q: How does the test read a recipe and its expected exit codes? → A: Each recipe has one fenced command block; every line is one `midigenesis_ws ...` command ending in `# exit N`; placeholders `{songs}` (the Round 6 test songs), `{mocks}` (the mock provider scripts) and `{work}` (a fresh work folder per recipe) are the only substitutions; lines run in order and stop at the first wrong exit code.
- Q: What does "documented in the guide" mean for a command? → A: The guide's command index has one row per studio command naming it as `studio <command>` with a one-line purpose and a link to its catalog entry; the check compares the rows with the command table both ways.
- Q: Which providers may a recipe use? → A: None except the in-process mock (`mock:<script>`) and replay; no real provider examples. A real-provider variant is named as an optional extension that needs consent and a budget; it is never run by the test and is out of pass. Offline only, zero outbound connections, 0 USD.
- Q: Which program runs the recipes? → A: The Release `midigenesis_ws` from the build; without it (Qt-free core build) the cookbook test prints `skip: ...` and its OK line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Learn the studio command family from one guide (Priority: P1)

A Claude Code session or the research lead opens the guide and learns, in short plain sentences, what the studio command family is, how a call opens a song, what the one JSON envelope holds, what each exit code means, how to make runs repeatable, when a provider may be contacted and how script mode works. Every studio command is listed with one line and a link to its catalog entry.

**Why this priority**: Without a guide, a reader must reverse-engineer the catalog; experiments then differ in how they call the studio.

**Independent Test**: `governance.r6_cli_docs`.

**Acceptance Scenarios**:

1. **Given** the committed guide and the studio command table, **When** the docs check runs, **Then** it reports 0 studio commands missing from the guide and 0 guide entries naming a command that does not exist.
2. **Given** the guide's exit-code table and error-code rows, **When** the docs check runs, **Then** every exit code and every error-code row of the command table appears with the same number, and no extra row exists.
3. **Given** a studio command or an exit code that is added to the command table but not to the guide, **When** the docs check runs, **Then** it fails and names the missing command or code.

---

### User Story 2 - Run each experiment family from a worked recipe (Priority: P1)

The reader copies a recipe from the cookbook and runs it as written: plain command lines on a fixture song, offline, with the mock provider where a provider is involved. One recipe exists per Round 6 experiment family: ablation, calibration, persistence, edit contracts, provider fault grid and album. Each recipe states the exit code each line must give and what to look at in the output.

**Why this priority**: The cookbook is what makes the procedures runnable; an example that does not run is worse than none.

**Independent Test**: `docs.r6_cli_cookbook_runs`.

**Acceptance Scenarios**:

1. **Given** the committed cookbook, **When** the cookbook test runs every recipe line through the studio command line on the fixtures, **Then** every line exits with its stated code and the run writes a transcript of every line with its exit code.
2. **Given** a recipe line that is changed so it no longer exits as stated, or names a command that does not exist, **When** the cookbook test runs, **Then** it fails and names the recipe and line.
3. **Given** the six experiment families, **When** the cookbook is checked, **Then** each family has exactly one recipe.

### Edge Cases

- The studio command line program is absent (Qt-free core build): the cookbook test prints `skip: ...` and its OK line; the docs check needs only files and the command table.
- A recipe needs a provider: it uses the mock provider (a mock script file in the fixtures) or a replay; any other provider in a recipe fails the cookbook check.
- A recipe writes files: it writes only inside the test's work folder, never in the source tree.
- A command is added later: the docs check fails until the guide lists it.
- A real-provider variant of a recipe: named in the cookbook as an optional extension that needs consent and a budget, never run by the test and out of pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guide MUST explain, in plain short sentences, the studio family's overview, how a call opens a song (`--project` or `--input`), the JSON envelope, the exit-code table, the determinism flags (`--clock`, `--seed`, `--dry-run`, `--base-revision`), the provider and consent rules (offline by default, mock and replay only in scripts, no silent switch, no resend), and script mode (`run`, `replay`, `--atomic`).
- **FR-002**: The guide MUST list every studio command of the command table with a one-line purpose and a link to its catalog entry.
- **FR-003**: `governance.r6_cli_docs` MUST fail when a studio command is missing from the guide, when the guide names a command that does not exist, when an exit code or error-code row differs between the guide and the command table, or when the cookbook names a command that does not exist.
- **FR-004**: The cookbook MUST hold exactly one recipe per experiment family (ablation, calibration, persistence, edit contracts, provider fault grid, album); each recipe has a purpose, its command lines with the expected exit code of each line, and what to read in the output; a step that needs a revision id (unknown before the run) is written as a script file run with `studio run --script`, whose lines chain revisions with `$ref`.
- **FR-005**: `docs.r6_cli_cookbook_runs` MUST run every recipe line as written (placeholders replaced by the fixture and work folder paths) through the Release studio command line, check each exit code, and write a transcript (recipe, line, exit code, error code).
- **FR-006**: Recipes MUST use only offline runs, the mock provider or replay; zero outbound connections and 0 USD. A real-provider variant is named as an optional extension and is not run.
- **FR-007**: This feature MUST NOT change product behaviour; it adds documentation and checks only.

### Key Entities

- **Guide**: the studio section of `docs/cli/README.md`, with the command index (one row per studio command) and the exit and error-code tables.
- **Recipe**: family name, purpose, one command block (each line a `midigenesis_ws` command ending in `# exit N`, placeholders `{songs}`, `{mocks}` and `{work}`), what to read in the output.
- **Cookbook transcript**: one line per recipe line run: recipe, line number, exit code, error code.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of studio commands are listed in the guide and 0 listed commands are unknown.
- **SC-002**: 100% of exit codes and error-code rows agree between the guide and the command table.
- **SC-003**: 6 of 6 experiment families have a recipe, and 100% of recipe lines exit with their stated code when run.
- **SC-004**: 0 outbound connections and 0 USD in the cookbook run.
- **SC-005**: The named tests pass: `ctest --preset windows-msvc-release -R "^(governance\.r6_cli_docs|docs\.r6_cli_cookbook_runs)"`; evidence: the cookbook transcript (`r6_cli_cookbook_transcript.txt` in the test binary folder).

## Assumptions

- Readers are Claude Code sessions and the research lead; every recipe is a plain command line that works the same from the desktop app Code tab or a terminal.
- The command catalog (MG-684) remains the full per-command contract; the guide links to it instead of repeating it.
- The cookbook test runs the Release `midigenesis_ws` from the build; fixtures are the Round 6 test songs and small mock scripts.
- The parity map and checks of MG-732 are the predecessor; the guide links to the parity report so readers know which commands share the studio's code.
