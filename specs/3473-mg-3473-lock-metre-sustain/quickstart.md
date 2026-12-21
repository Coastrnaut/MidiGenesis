# Quickstart

Build `mg_core_tests` and `mg_oracle_smf`, then run `ctest --preset agent-ninja-release -R "^core\.lock_metre_sustain$"`.
Expected: `lock metre oracle: OK`. The files are in `<build>/tests/lock_metre_oracle`.
