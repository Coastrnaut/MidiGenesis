# Feature Specification: MG-1206 CLI invoker

**Feature Branch**: `feat/mg-1205-1209-cli-adapter` (group A of the Claude Code CLI experiment backend, MG-1205..1209)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Ledger entry MG-1206 (predecessor MG-1205). Scope: start `claude -p` as a bounded child process with explicit
arguments, working folder, timeout and cancellation; never `--bare`. Acceptance: against the fake, the arguments are
recorded exactly, a timeout kills the child and records a timeout, cancel stops it, and `--bare` never appears. Sources:
gap analysis docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md (feature A2) and the research amendment
v2 (research/paper f663de224, section 3, read only). Owner request 2026-12-11 ~17:00 EST (verbatim in spec 1205).

## Background

The invoker is the one place that starts Claude Code for an experiment cell. It decides the exact command line, the
child's environment, the folder the child runs in and the limits on how long it may run. Everything a cell's record
later says about isolation comes from what the invoker did, so the command line must be fixed by rule, not assembled by
each caller.

The command line is built from the flag table of MG-1205: every required flag in a fixed order; optional flags
(`--max-turns`, `--effort`) only when the flag report says the installed Claude Code lists them; `--bare` never.

Names used below:
- **invocation**: what a caller asks for: model id, system prompt, turn cap, effort, allowed MCP tool names, MCP
  configuration file, and which optional flags the installed CLI supports.
- **command line**: the argument list the invoker builds from an invocation.
- **child environment**: the environment variables the child receives, built from an allow-list (see FR-004).
- **cell folder**: a new empty folder created for one run, outside any repository, removed afterwards.
- **run result**: what one run produced: started or not, exit code, the bytes the child wrote to its output, whether a
  wall-clock limit, an idle limit or a cancel ended it, the elapsed time and the exact command line and environment
  names used.

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "never stop a run to ask"): recommended defaults taken as reversible lead decisions.

- Q: How does the system prompt reach the child, given the installed CLI has no `--system-prompt-file`? → A: As the
  `--system-prompt` argument. A system prompt longer than 24,000 bytes is refused before anything starts
  (`cli.prompt_too_long`), because the Windows command line is limited to 32,767 characters.
- Q: How does the user prompt reach the child? → A: On standard input (print mode reads it there), so its size is not
  limited by the command line; standard input is closed after it is written.
- Q: Which inherited variables may the child see? → A: Only an allow-list of operating-system variables the program
  needs to run and to find its own sign-in (path, system folders, temp folders, the user's home and application-data
  folders, user name, locale), plus the fixed isolation variables. Every credential-named variable is dropped even if a
  caller asks to add it.
- Q: Does a cancel or timeout stop the child's own children? → A: The invoker stops the child process it started (its
  own PID only). MCP servers that the child starts over standard input and output end when their input closes; a
  process-tree stop is recorded as a known limitation for group B to revisit.
- Q: Where does the cell folder live? → A: Under the system temporary folder by default (or a caller-chosen work root);
  a folder that lies inside a git repository (a `.git` entry in it or any parent) is refused (`cli.cwd_in_repo`).

## Owner rulings that apply (2026-12-11 ~17:40 EST via the PM, verbatim "yea approved as recommended")

- **Q2**: only experiment lanes started explicitly with `--backend cli` use the CLI; the in-app path never does. The
  invoker is a service-layer function with no product entry point; MG-1208's factory rule enforces the entry point.
- **Q3**: no dollar cap. Each cell has a turn cap and a time cap: the invoker enforces the time cap (wall clock and idle)
  and passes the turn cap when the CLI supports it. `--max-budget-usd` is never passed.
- **Q6**: Claude Code's stored credentials are never read, copied or logged; the invoker opens no credential file and
  never copies a credential-named variable into the child.
- **Q7**: CLI transcripts go only to the run folder under out/ (gitignored), are never committed, and only their hashes
  are recorded: the invoker saves the child's output to a caller-given transcript folder only when one is given, and
  reports its SHA-256.
- **Q8**: research v2's isolation flags and variables are used on every run and are visible in the run result.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start one isolated, bounded Claude Code run (Priority: P1)

An experiment lane (later, MG-1208 and group C) asks the invoker to run one cell. The invoker builds the fixed command
line, starts the child in a fresh empty folder with the allow-listed environment, writes the prompt to its input, and
collects its output until it ends.

**Why this priority**: every CLI cell goes through this path.

**Independent Test**: run the invoker against the fake and read the fake's record.

**Acceptance Scenarios**:

1. **Given** an invocation with model `claude-opus-5-5`, a system prompt and two allowed tools, **When** the invoker runs
   the fake, **Then** the fake's recorded arguments equal the command line the invoker reports, in order, and include
   `-p`, `--output-format stream-json`, `--verbose`, `--include-hook-events`, `--model claude-opus-5-5`, `--tools ""`,
   `--setting-sources project,local`, `--settings {"disableAllHooks":true}`, `--disable-slash-commands`,
   `--disallowedTools Skill,Agent`, `--permission-mode dontAsk`, `--no-session-persistence`, `--strict-mcp-config` and
   `--allowedTools` with exactly the two tool names.
2. **Given** any invocation, **When** the command line is built, **Then** `--bare` is not in it; an invocation whose
   values contain the text `--bare` is refused (`cli.bare_refused`) and nothing starts.
3. **Given** a parent environment with `ANTHROPIC_API_KEY`, `ANTHROPIC_BASE_URL` and an unrelated variable set, **When**
   the invoker runs the fake, **Then** the fake's recorded environment holds none of them, holds the isolation variables
   `CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC=1`, `CLAUDE_CODE_DISABLE_CLAUDE_MDS=1`,
   `CLAUDE_CODE_DISABLE_AUTO_MEMORY=1` and `DISABLE_AUTOUPDATER=1`, and holds the allow-listed system variables.
4. **Given** any run, **When** the fake records its working folder, **Then** it is a new empty folder outside any git
   repository, and that folder no longer exists after the run.

---

### User Story 2 - Stop a run that takes too long or is cancelled (Priority: P1)

**Why this priority**: a hanging child must never block a lane; a person must be able to stop a cell.

**Independent Test**: fake in hang, silent hang and slow modes with short limits; a cancel from another thread.

**Acceptance Scenarios**:

1. **Given** a wall-clock limit of 1 s and the fake in hang mode, **When** the run passes the limit, **Then** the child
   is stopped and the run result is a timeout failure `cli.timeout`, keeping the output received so far.
2. **Given** an idle limit of 1 s and the fake in silent hang mode, **When** no output arrives for 1 s, **Then** the
   child is stopped and the result is `cli.idle_timeout`.
3. **Given** a running child, **When** the caller cancels, **Then** the child is stopped within 1 s of the cancel and the
   result is `cli.cancelled`.
4. **Given** the fake in slow mode within the limits, **When** it ends, **Then** the run completes normally (each line
   resets the idle limit).

---

### User Story 3 - Refuse unsafe or impossible invocations before starting (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an empty model or an alias such as `opus`, **When** the command line is built, **Then** it is refused
   (`cli.model_invalid`): only a full model id starting with `claude-` is accepted.
2. **Given** a system prompt over 24,000 bytes, **Then** `cli.prompt_too_long` and nothing starts.
3. **Given** a program path that does not exist, **Then** nothing is started and no folder is left behind: the MG-1209 auth
   preflight refuses it as `cli.binary_unreadable` (it hashes the program file first); a program that exists but cannot be
   started gives `cli.start_failed`.
4. **Given** a work root inside a git repository, **Then** `cli.cwd_in_repo` and nothing starts.
5. **Given** the flag report says `--max-turns` is absent, **When** a turn cap is requested, **Then** `--max-turns` is not
   passed and the run result records `max_turns: not_controlled_by_cli`; when present, `--max-turns N` is passed.

### Edge Cases

- An allowed tool name with characters outside `[A-Za-z0-9_-]` (after the `mcp__<server>__` prefix) is refused
  (`cli.tool_name_invalid`).
- A caller-supplied extra variable that would replace an isolation variable is ignored and the isolation value kept.
- Child output larger than 64 MiB stops the child (`cli.output_too_large`).
- A child that exits by itself before its input is fully written is not an error of the invoker; its exit code is
  reported.
- Windows variable names are compared without regard to case (`Path` and `PATH` are the same variable).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The invoker MUST build the command line by rule from an invocation, in this order: `-p`,
  `--output-format stream-json`, `--verbose`, `--include-hook-events`, `--model <id>`, `--tools ""`,
  `--setting-sources project,local`, `--settings {"disableAllHooks":true}`, `--disable-slash-commands`,
  `--disallowedTools Skill,Agent`, `--permission-mode dontAsk`, `--no-session-persistence`, `--strict-mcp-config`, then
  `--mcp-config <file>` when given, `--allowedTools <comma-separated names>` when tools are given, `--max-turns <N>` when
  N > 0 and supported, `--effort <level>` when set and supported, and `--system-prompt <text>` when not empty.
- **FR-002**: The invoker MUST never pass `--bare`, `--max-budget-usd`, `--fallback-model`, `--dangerously-skip-permissions`
  or `--allow-dangerously-skip-permissions`, and MUST refuse (`cli.bare_refused`) any invocation in which any value equals
  or contains `--bare`.
- **FR-003**: The invoker MUST accept only a full model id starting with `claude-` (`cli.model_invalid` otherwise), an
  effort of `low`, `medium`, `high`, `xhigh` or `max` (`cli.effort_invalid`), a system prompt of at most 24,000 bytes
  (`cli.prompt_too_long`) and tool names of the form `mcp__<server>__<tool>` with `[A-Za-z0-9_-]` parts
  (`cli.tool_name_invalid`).
- **FR-004**: The child environment MUST contain only: allow-listed inherited variables (PATH, PATHEXT, SYSTEMROOT,
  SYSTEMDRIVE, WINDIR, COMSPEC, TEMP, TMP, TMPDIR, USERPROFILE, HOMEDRIVE, HOMEPATH, HOME, APPDATA, LOCALAPPDATA,
  PROGRAMDATA, PROGRAMFILES, USERNAME, USER, LOGNAME, LANG, LC_ALL, LC_CTYPE, XDG_CONFIG_HOME, XDG_DATA_HOME,
  XDG_RUNTIME_DIR, NUMBER_OF_PROCESSORS, PROCESSOR_ARCHITECTURE, OS), the isolation variables of User Story 1 scenario 3,
  `CLAUDE_CODE_MAX_OUTPUT_TOKENS=<n>` when an output cap is set, and caller-given extra variables that are neither
  credential-named nor isolation variables.
- **FR-005**: A variable is credential-named when its name, compared without case, contains API_KEY, AUTH_TOKEN,
  OAUTH_TOKEN, SECRET, PASSWORD or ACCESS_KEY, starts with ANTHROPIC_ or AWS_, or is CLAUDE_CODE_USE_BEDROCK,
  CLAUDE_CODE_USE_VERTEX, CLAUDE_CODE_USE_FOUNDRY or GOOGLE_APPLICATION_CREDENTIALS; such a variable MUST never enter the
  child environment.
- **FR-006**: Each run MUST use a new empty cell folder under the work root (default: the system temporary folder) and
  MUST refuse a work root inside a git repository (`cli.cwd_in_repo`); the folder MUST be removed after the run.
- **FR-007**: The invoker MUST write the prompt to the child's standard input and close it, read the child's output
  until it ends, and enforce a wall-clock limit (`cli.timeout`), an idle limit reset by each output byte
  (`cli.idle_timeout`), an output size limit of 64 MiB (`cli.output_too_large`) and caller cancellation
  (`cli.cancelled`, polled at least every 100 ms), stopping only the child it started. Defaults: wall clock 600 s,
  idle 120 s; a caller may set both.
- **FR-008**: The run result MUST report: started, exit code, output bytes, the end reason (exited, timeout, idle
  timeout, cancelled, output too large, start failed), elapsed milliseconds, the command line, the child environment's
  variable names (no values), the cell folder path, and `max_turns` / `effort` control (passed or not controlled by CLI).
- **FR-009**: When a transcript folder is given, the invoker MUST save the child's output there as one file named by the
  caller and report its SHA-256; without one, nothing is written outside the cell folder.
- **FR-010**: The argument and environment builders MUST be Qt-free (core library); only the process start lives in the
  Qt service layer. The invoker MUST read no credential file.
- **FR-011**: A program that exists but cannot be started gives `cli.start_failed`; a program file that cannot be read is
  refused earlier by the MG-1209 preflight as `cli.binary_unreadable`. In both cases no folder is left behind.
- **FR-012**: The user prompt MUST reach the child only on standard input (never as an argument); the system prompt only as
  the `--system-prompt` argument (see Clarifications).

### Key Entities

- **CliInvocation**: model, system prompt, turn cap, effort, allowed tools, MCP config path, supported optional flags.
- **Child environment**: name to value map (allow-list plus isolation plus filtered extras).
- **CliRunResult**: see FR-008.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every test invocation, the fake's recorded arguments equal the reported command line (100%) and
  contain no `--bare` (0 occurrences).
- **SC-002**: With 6 credential-named variables set in the parent, the fake records 0 of them.
- **SC-003**: A hanging fake is stopped within 1.5 s of a 1 s limit (wall and idle), and within 1 s of a cancel.
- **SC-004**: 0 cell folders remain after the tests; 0 runs start inside a git repository.
- **SC-005**: All tests of this feature run offline in under 60 s and start no real `claude`.

## Assumptions

- Claude Code in print mode reads the user prompt from standard input when no prompt argument is given (help text of
  2.1.332: `-p, --print` "useful for pipes"); confirmed on the first dev-fixture cell.
- `--settings` accepts a JSON string (help text of 2.1.332: "Settings file or JSON string to load more settings from").
- The exact isolation variable names come from research amendment v2 section 3 (official docs checked 2026-12-11);
  `DISABLE_AUTOUPDATER` follows the gap analysis (turn auto-update off for the run).

## Out of Scope

- Parsing the stream (MG-1207), the provider and factory (MG-1208), the auth preflight before each run (MG-1209), the MCP
  tool bridge (group B), real CLI cells (owner Q1 note and PM GO).
