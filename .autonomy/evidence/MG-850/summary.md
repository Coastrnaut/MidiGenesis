# MG-850 (R6-274) evidence summary

Revision of the run: be8b738611c0b953395cc323a48997cf7666b199 (branch feat/mg-850-checks-round3-5-research, main merged).
Core presets: skipped (B6, the gate covers). `<slot>` stands for the slot checkout path.

| file | command | exit | sha256 |
|---|---|---|---|
| parity.md | python -I out/mg850-parity/run.py <slot> (Python originals vs subcommands, 150 cases) | 0 | 6911fb5b5bb703efe6b13ef1c8ecbdb9d9948b0eafc369951ca30922eddba9b7 |
| ctest-names-before.txt | ctest -N names before the change (1329) | 0 | 01981579e27f0e5fa35727c1d9207bcdf5199e2401531c3cb9f6e55f44817a34 |
| ctest-names-after.txt | ctest -N names after the switch-over (1329) | 0 | 01981579e27f0e5fa35727c1d9207bcdf5199e2401531c3cb9f6e55f44817a34 |
| ctest-names.diff | diff before after (empty; also empty after merging main b43c128d3) | 0 | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |
| test-count.log | ctest --preset windows-msvc-release -N -R <6 named tests> (Total Tests: 6) | 0 | 13553e1b43ef8649e6415c66856bad82b8249517dc67914bd3f97fc32001c864 |
| named-tests.log | ctest --preset windows-msvc-release -R <15 batch names + r6_repo_check_*> -j 8 (17/17) | 0 | 9670ff45349a67828ca82d85e5753f2c9df187dbda713716b24c0dc492b2b10a |
| full-release-ctest.log | ctest --preset windows-msvc-release -j 8 after merging main (1329/1329) | 0 | ee40499059eb194190ed317c0944c686e8bc8e4cad6e8c28afb633724a0a4121 |
