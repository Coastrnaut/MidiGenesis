# Research: every test program guarded

## R1 How every program gets the guard

- **Decision**: a CMake function that runs at the end of the configure step visits every folder of the build, takes each program defined
  under `tests/` and adds one ready-compiled object file whose start-up code applies the rule before `main()`.
- **Rationale**: a new program gets it without any line of its own (FR-006); one compile for all; no `main()` changes in sixty files.
- **Alternatives considered**: a call in each `main()` (easy to forget); an own `add_test_executable` command (a plain `add_executable`
  would slip past it); a library with a start-up object (the linker drops an object that nobody names).

## R2 Order at the start

- **Decision**: the start-up object runs before other start-up objects where the compiler allows it (MSVC `init_seg(lib)`, GCC and Clang
  on Linux `init_priority(101)`). On macOS only "before `main()`" is promised.
- **Rationale**: the product reads the variable at each use, not at start-up, so "before `main()`" is enough; the earlier order is a margin.

## R3 When `0` is followed

- **Decision**: the runners know their command line. `0` is followed when the first argument is `provider_smoke` and a later `--key-file` has
  a value that is not empty. The programs outside the runners never follow it.
- **Rationale**: the lead's rule: only a named paid path. `mg_real_run` is not a guarded program and keeps its variable.
- **Consequence**: `provider_smoke --skip-claude` without a key file no longer reaches the local model; `hybrid_run` does that.

## R4 `hybrid_run`

- **Decision**: the guard remembers that the person wrote `0`. `hybrid_run` then registers the port of its endpoint as allowed, after
  checking that the host is this computer. Keys, model programs and all other addresses stay closed.
- **Alternatives considered**: a third path that turns the guard off (contradicts the rule); opening the port without `0` (a changed habit).

## R5 The report and the check

- **Decision**: with `MG_TEST_GUARD_REPORT=1` a guarded program prints one line that starts with `mg-test-start-guard/1` and ends with status
  86. The check first looks for this text in the file and starts only programs that carry it.
- **Rationale**: a program without the guard could do real work when started without arguments, so it is never started. Status 86 keeps a
  forgotten setting from looking like passed tests.
- **Alternatives considered**: an option on the command line (sixty programs read their own arguments); trusting CMake's own record that it linked
  the file (the check would then only repeat the claim).

## R6 Which programs there are

From the generated build files of the parent commit: 3 runners, 1 paid client, about 60 programs of `tests/` (MG-4742 research R5 lists them;
since then `mg_budget_journal_check` and `mg_test_bounded_child` were added), and the programs of `src/`, `tools/` and `plugins/`. No
program outside `tests/` starts from a test folder's source file.

## R7 Do existing tests depend on a missing guard?

Three test files remove the variable for a short time in their own process (`test_cli_tool_loop.cpp`, `test_credentials_multikey.cpp`,
`test_mg4741_credential_guard.cpp`). They use recording stand-ins, or start a harmless system program or a runner that sets the variable
again. Under CTest the variable is always `1`, for which the guard does and prints nothing.
