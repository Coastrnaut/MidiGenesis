# Research: MG-3531 first slice

## R1. Which of the 19 flows are still open

- **Decision**: re-map every flow against the current tests by reading the test bodies, not only their names. Covered now:
  W7-20 and W7-44 (gui.r6_end_user_failure_paths, MG-835), W7-58 (test_document_workspace
  newOnAttachedSongDoesNotEmptyMain: the window asks, Cancel keeps main, "Empty this song" is one undoable version),
  W7-73 (test_studio_shutdown failureDialogNamesRetryAndCloseAnyway), W7-91 (cli.r6_exit_codes_exact), W7-116
  (test_studio: the sample extension is enabled explicitly and generates into the selected track as a proposal).
- **Rationale**: the audit is from 2026-12-02; MG-835 and later features closed several flows.
- **Alternatives**: trusting the audit's states (would duplicate covered tests).

## R2. W7-57 is a product gap, not a test gap

- **Decision**: leave W7-57 open with backlog MG-1672 AC-1. `newSongCommand` asks only when a song workspace is attached;
  a classic file song with unsaved changes is replaced at once (Undo brings it back, the file path is detached).
- **Rationale**: a test that passes today would assert the gap; a test that fails would break the build. The lead's rule:
  a broken flow is reported, not fixed.
- **Alternatives**: a QEXPECT_FAIL test (hides a known gap in a green run; rejected).

## R3. The in-app propose path

- **Decision**: drive `RoleToolSession::clientTools` for a proposing role (music_theorist) on a CompositionState with a
  locked track; call the `song_propose_change` handler directly with the generated input; then stage each accepted
  proposal through `CompositionState::stage` (the session review's step) and reject it afterwards.
- **Rationale**: this is the path the studio's composer session uses (core.role_tool_use shows the coordinator stages
  tool proposals for approval). The handler re-checks ranges itself, so direct calls also exercise inputs a strict
  schema would block on the wire.
- **Alternatives**: the MCP server path (already fuzzed elsewhere; the finding asks for the in-app path).

## R4. Generator

- **Decision**: std::mt19937 seeded 3531; case i takes class i % 6; 512 cases. The text pools are fixed strings in the test
  (valid patches on MEL and BASS, a valid plan, truncations at a drawn length, random printable and control bytes, an
  over-limit reason and change).
- **Rationale**: mt19937 output is fixed by the C++ standard, so the cases are the same on every platform.

## R5. W7-60 evidence of release

- **Decision**: the workspace lock (`workspace.lock`) is an OS byte-range lock with a JSON description whose state reads
  "released" after a normal close. After the studio exits: the description must read released, and a write by
  `midigenesis_ws` (compose, which adds draft branches) must exit 0. The script then plants the fault itself (the
  description rewritten to "held") and requires its release check to refuse it before printing OK.
- **Rationale**: the OS lock always goes with the process, so only the description shows whether the close was normal.

## R6. Planted faults

- **Decision**: docs.user_flows and studio.startup_workspace run their planted cases inside the script (like
  docs.failure_paths); core.propose_change_fuzz has a second CTest entry in planted mode whose program prints its
  caught line only when the invariant caught the planted approval; the piano-roll test reads MG_3531_PLANT=phantom and the
  planted run is recorded by hand in the quickstart (like MG-835's GUI plants).

## R7. Guide facts

- S-18: the piano roll draws in software by default; with acceleration chosen (MIDIGENESIS_ROLL_RENDER=auto or on) it
  falls back to software when the context is lost, a remote desktop session starts, no OpenGL context exists, the
  OpenGL version is too old or only a software renderer exists. The studio announces "Piano roll drawing switched to
  software rendering: <reason>. Editing is unchanged." once per switch (test_render_fallback,
  core.pianoroll_render_fallback).
- C-06: `midigenesis_ws studio run --atomic` commits once at the end on a draft branch, so a run killed at any point
  leaves main as before or with every change (cli.r6_studio_script_kill_census); a per-line run may leave the lines
  before the kill committed.
