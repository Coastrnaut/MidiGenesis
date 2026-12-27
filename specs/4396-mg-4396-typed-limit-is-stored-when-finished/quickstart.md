# Quickstart: MG-4396

Needs a Release build of this branch. No network, no provider, no key; the settings are files in temporary folders.

1. **Red on the old code**: the new test file on the commit before the repair: `ctest -R "^backlog\.mg_4396\."`. Expected: every case marked
   "(red before)" in the test file fails.
2. **Green on the branch**: the same command.
3. **Neighbours**: `^backlog\.mg_4318\.`, `^backlog\.mg_4379\.`, the tests of the Provider studio, the Models page and the transcript time.
4. **Plants**: each planted fault of [tasks.md](tasks.md) makes the named case fail.
5. **By eye (optional)**: Provider studio, Max cost: type 0.25 slowly; the field shows only what is typed; press Enter.
