# Quickstart: verify MG-1199

From the slot root, after configure and a Release build (through the build token; tests through the test pool):

1. Before the change, on the same commit: `ctest --preset agent-ninja-release -R "^governance\.temp_leak$"` → save the
   per-subject verdicts (evidence/old-new-verdicts.txt, "old" column).
2. `ctest --preset agent-ninja-release -R "^governance\.temp_leak_selftest$"` → OK; its log shows FAIL for
   `leak.txt` and `held.txt` and OK for the clean subject.
3. Default-tier run of the subjects plus the check, `-j 24`: `-R "<17 subjects>|^governance\.temp_leak$"` → the check
   prints `first-run 17, re-run 0` and OK; save as the "new" column. Old = new for all 17.
4. `-R "^governance\.temp_leak$"` alone → `first-run 0, re-run 17` and OK.
5. `ctest --preset agent-ninja-tier-extended -R "r6_e51|temp_leak_extended"` → OK, first-run 1.
6. `ctest --show-only=json-v1` on the default tier: research.r6_e51 and governance.temp_leak_extended absent.
7. `-R "^(governance|docs)\.|^build\.tier" -j 8` → all pass.
8. After the next two gates: governance.temp_leak times from the manifests into evidence/timing.md.
