# MG-844 (R6-268) evidence summary

Branch feat/mg-844-checks-ux-inventory, merged main dc7106908 before the final run; revision recorded at commit time (git log).

| Step | Command | Result |
|---|---|---|
| Configure | cmake --preset windows-msvc | exit 0 (configure-final.log) |
| Release build | cmake --build --preset windows-msvc-release -j 8 (below normal) | exit 0, 0 errors (build-release-final.log) |
| Full Release ctest | ctest --preset windows-msvc-release -j 8 (below normal) | 1325/1325 passed, 0 load timeouts (full-release-ctest.log) |
| Core Release | windows-msvc-core* | skipped (B6, gate covers) |
| Named tests | ctest -R strict anchors | Total Tests: 4; 11 related tests pass (named-tests.log) |
| ctest -N names | before vs after, sorted | 0 differences (ctest-names.diff empty) |
| Parity | python -I parity_run.py | every case agrees (parity.md, tests/repo_check/parity/r6-268.json) |
| Planted cases | --plant fixtures through each subcommand | 67/67 (red-planted.log) |
| Portability | grep scan | 0 rule hits (portability.log) |
| Checklists | grep -c '- [ ]' | 0 unchecked |

## sha256

- parity.md: c139240cdad7c99fa08f5d85392dd2e212048117402f2754e4fc5d32cb082c33
- parity_run.py: 6ca503ee2cdc88ccc55723048d97ff5b41a63b2b3e9a3ea32bd796ea73b7bd6d
- old-ctest.log: 031bfb8e879bcfe5f370bb73af0a293205ebb27d1b670afaa6c34b7e1af3220c
- named-tests.log: bb2dcbab5a885feea8ff377dd4654110c405fa8bfa438ec727add39b03b72727
- ctest-names-before.txt: c057c4743562009a5f7276dae11aca603507423c4aa30cffc5399629854e5bd6
- ctest-names-after.txt: c057c4743562009a5f7276dae11aca603507423c4aa30cffc5399629854e5bd6
- ctest-names.diff: e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
- red-planted.log: 843ef98e876cbfff70824ecb2bc24ea5c44a40eff44e21fddb17ba23ae71cd1c
- portability.log: 51d26dababc127c69a60a7a573db3bb07628963fcb5a670b11d1b9760ac32f4c
- full-release-ctest.log: 9ae358ee4552967b04c4047f44fb64fa467ac596a0989a7505aeba885d2964f8
- build-release-final.log: 5f6e9463c31337a305825d507a287bc627cb4c71fc768a786a3d9592ab9b5e91
- tests/repo_check/parity/r6-268.json: af1cb5fb39a72dca8842bab33552e8f8298827b785776b463c8039210121ffc3
