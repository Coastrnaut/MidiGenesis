# RP-178 auditor brief (end-user bug and usability audit; research, doc-only)

Owner request (2026-12-04): "check through the software and program again for more fixes and bugs, its needs to be
easy and fully tested for end users". Spec: specs/rp-178-end-user-bug-audit/spec.md (read it, with plan.md and
contracts/finding-format.md). You audit ONE area and write ONE file.

## Tree and programs
- Worktree (read source, docs and tests here, read-only): C:/GIT/MidiGenesis/.claude/worktrees/research-paper
  (branch research/paper; current main merged in at b12537c8; origin/main = f75e3cb3). Use absolute paths; never cd to
  C:/GIT/MidiGenesis itself and never write there.
- Programs: copies of the Release build (main 3c6faaa9, built 2026-12-04 11:19) in
  C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/rp178/bin/ :
  midigenesis.exe (legacy CLI), midigenesis_studio.exe (the studio WINDOW, Qt Widgets, WIN32 subsystem),
  midigenesis_ws.exe (workspace CLI), midigenesis_mcp.exe and midigenesis_ws_mcp.exe (MCP servers over stdio),
  mg_core_tests.exe, mg_qt_tests.exe, mg_studio_tests.exe (test programs), midigenesis_visualhost.exe.
- Qt runtime: prefix every run with `PATH="/c/Qt/6.11.1/msvc2022_64/bin:$PATH"` (Git Bash). Without it the programs
  fail with "Qt6Sql.dll not found"; that is an environment limit of the copy, not a finding by itself.

## Hard safety rules (violating any of these ends the audit)
1. Offline only: no network, no provider calls, no spend, no LM Studio / localhost model server, no downloads.
2. Never open, read, copy or reference the contents of C:/GIT/MidiGenesis/claude-api.txt or any real key/credential
   file. If a flow needs a key, use an obviously fake string like `sk-ant-FAKE-RP178-not-a-key` and only where the
   program does not connect without consent; stop before any consent is accepted.
3. Every program run: wrap in `timeout 120` (a kill at the limit on a user path is itself a finding).
4. The studio window and the Qt test programs: ONLY with `QT_QPA_PLATFORM=offscreen` (or `-platform offscreen`)
   plus `timeout`. Never let a window appear on the owner's desktop. `midigenesis_studio.exe --help` with no offscreen
   setting opens a window (lead observation): do not repeat that.
5. Scratch profile: run with `APPDATA`, `LOCALAPPDATA`, `USERPROFILE`, `HOME`, `TEMP`, `TMP` set to
   .../out/rp178/<your-area>/profile/... so nothing touches the owner's settings; all other outputs in
   .../out/rp178/<your-area>/. Never write to build/, .claude/worktrees/slot-*, gate worktrees, or the main checkout.
6. Write ONLY your area file in docs/lab/eng-support/bug-audit/. No edits to src/, tests/, CMake, presets, specs,
   docs/guides or any other file. Do not commit, stash, reset, merge or switch branches. Never touch
   .specify/feature.json. Never write the words "pat"+"ent" or "ip pol"+"icy". No AI attribution.
7. No building. If a test program needs a filter, use its own command line (e.g. Qt Test function names).

## What to look for (end-user eyes)
Crashes; hangs; silent failures (exit 0 but nothing done, or error swallowed); data loss (unsaved work, overwrite
without asking, revision lost); controls or options that do nothing; wrong, cryptic, untranslated or inconsistent
messages; exit codes that disagree with the message; behaviour that differs between studio window / workspace CLI /
MCP for the same action; first-run confusion; accessibility gaps (keyboard-only paths, missing accessible names, color
only cues); help text or docs that do not match the program; missing undo; locks not respected; unclear recovery
after a failure. Prefer real reproductions on the programs; otherwise a file:line trace showing how a user reaches it.

## Finding format (exactly; see specs/rp-178-end-user-bug-audit/contracts/finding-format.md)
```
### F<area>-<nn> [blocker|major|minor|polish] <one-line title>
- Impact: <who hits it, what they lose>
- Reproduction (run|trace): `<exact command>` → observed: `<short output excerpt>`   (or file:line trace)
- Expected: ...
- Actual: ...
- Location: <file>:<line>
- Fix: <proposed change, concrete>
- Acceptance test: <test that passes when fixed, fails now; name the observable>
- Dedup: new | covered:<MG-id or chore name>
```
Severity: blocker = crash, data loss, or a flow that cannot be completed; major = wrong result or a silent failure a
user would act on; minor = confusing message, inconsistency, missing feedback; polish = wording/presentation.
Dedup sources: docs/lab/engineering/rounds/round6/round6-plan.md (experiment work MG-644..MG-827),
docs/lab/engineering/rounds/round7/backlog.md, and the queued chores: wizard steering sliders, calibration split v2,
prompt-kit keywords, SMF invented key/tempo. Grep them for your finding's subject before writing "new".
Unverified suspicions go under `### L<area>-<nn>` with: suspicion, why not verified, what would verify it.

## Area file layout (docs/lab/eng-support/bug-audit/area-<n>-<slug>.md)
```
# RP-178 area <n>: <name>
Tree: research/paper b12537c8 (main f75e3cb3) | Programs: Release 3c6faaa9 | Date: 2026-12-04 | Auditor: area <n>
## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
## Findings
## Leads
## Environment notes
```
Flow ids W<area>-<nn>. Fill the coverage column from a quick grep of tests/ (area 7 does the full map).

## Report back (<= 200 words)
Counts by severity, the ids of blocker/major findings with one line each, flows walked, anything you could not run.
