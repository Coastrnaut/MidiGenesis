# Research: MG-4831

## R1 Where do the Qt tests get their store?

- **Decision**: `qt::WindowsCredentialStore` over `mgtest::CountingWindowsApi` (MG-4741's stand-in for the Windows calls).
- **Rationale**: the store's own rules (key check, guard, codes) are still tested; only the calls to Windows are replaced. It runs on every platform.
- **Alternatives considered**: a plain map as a store (tests less of the product); the platform store picked by a global test setting (a
  test that forgets the setting reaches the real store).

## R2 How does the real program get a test store on Windows?

- **Decision**: use the store the program already has for tests on macOS and Linux (`TestFileKeyVault`), on Windows too.
- **Rationale**: one store, one way to switch it on, and the tests read the same folder everywhere.
- **File names**: the first 32 characters of the SHA-256 of prefix and label. The old names (hex of prefix and label) take about 100
  characters, too long beside a build folder path under Windows' limit of 260.
- **Alternatives considered**: a second program built for tests only (then the tests no longer check the program people use); a
  build option (the same objection).

## R3 What keeps a real key out of the test store?

- **Decision**: it accepts only keys that start with `sk-ant-test-`, and it exists only with all three test settings.
- **Rationale**: settings can be left behind in a shell; a rule about the key itself still holds then. Real Claude keys start with
  `sk-ant-api` or `sk-ant-admin`.
- **Alternatives considered**: encrypting the files (the program must be able to read them, so it hides little); refusing by the shape of
  a real key (a new shape would pass).

## R4 How does a test run "only in the gate and in CI"?

- **Decision**: a script started by CTest looks at `MG_GATE_RUN` and `GITHUB_ACTIONS` when the test starts.
- **Rationale**: it works for every preset and filter, and also in a build folder that a gate configured earlier.
- **Alternatives considered**: a label excluded in the agents' presets (a plain `ctest -R` still runs it); a configure option (stays in the
  build folder's cache after the gate).

## R5 What removes the entries of a killed test?

- **Decision**: a CTest clean-up fixture, and the same clean-up at the next start.
- **Rationale**: CTest runs clean-up fixtures after the tests that need them, whatever their result, also after a timeout.
- **Whose entries**: the name holds the process number and its start time; Windows gives a number again, but not with the same start time.
- **Alternatives considered**: entries that last only for the login session (the product's own calls choose how long they last);
  a second watching process (killed together with the test by the gate's job).

## R6 Is the Windows code of both stores still covered?

- The studio's store and the command line's store call Windows in separate code. The one test checks both: the first in its own process,
  the second through the real program with `MIDIGENESIS_KEYRING_TEST_REAL_STORE=<its work folder>`.
