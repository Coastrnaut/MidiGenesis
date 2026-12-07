# Contract: `.github/workflows/linux-ci.yml`

- name `linux-ci`; triggers and paths-ignore identical to windows-ci; permissions contents: read; concurrency group
  `linux-ci-<ref>`, cancel-in-progress false.
- One job `build-test-linux-gcc`, `runs-on: ubuntu-latest`, `timeout-minutes: 180`, env `QT_QPA_PLATFORM: offscreen`.
- Steps in order: checkout (fetch-depth 0); apt packages; Qt 6.8.3 linux_gcc_64 (cached); compiler cache decision;
  configure `linux-gcc`; build `linux-gcc-release`; determinism step (`core.r7_note_identity`,
  `core.r7_linux_build_part1`, `core.r7_linux_build_part2`); windows_only skip report; Release suite (the three
  determinism tests excluded, already run); upload Testing/Temporary logs (always).
- No continue-on-error, no secrets, no self-hosted or larger runner.
