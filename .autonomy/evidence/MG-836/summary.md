# MG-836 (R6-260) evidence summary

Revision tested: dc6bef9f (branch feat/mg-836-repo-check-skeleton, main merged at 3c1dc792).
Build: Release only, belownormal, -j 8. Core presets: skipped (B6, the gate covers them).

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| Named tests | ctest --preset windows-msvc-release -R "^(governance\.active_scope\|governance\.edit_paths\|docs\.artwork\|governance\.r6_repo_check_helpers\|governance\.r6_repo_check_batch_parity)" | 0 (7/7; the prefix also matches the two kept _negative tests) | named-tests.log | e2e53ced1fbdfa31dfaa88bfb96a5a0351e54bf2c3ab7be0e2f3c6b92a06acd9 |
| governance/docs | ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8 | see log | governance-docs.log | 4679f32212e11a246fe6352b5ab70c9c3124e0a00021b42145afa2260c494fc6 |
| Red run (batch parity) | planted stale parity record | 1 as expected | red-batch-parity.log | 5c27d1132a997ba5ed82cc449922b68a35e299376a3534b2ac8d262b10a3eba9 |
| Portability scan | grep for windows.h/COM/Win32 in tools/repo_check | only rule-stating comments | portability.log | f8ff0a02d8ae9ed511b631c385d38b161b2eab30f37a3fb9631b1eeb37e491a6 |
| Parity (Python vs C++) | python -I parity_run.py | all cases equal | parity.md | - |
| Full ctest, first merge (23986a40) | ctest --preset windows-msvc-release -j 8 | 8 (1286/1291) | full-release-ctest.log | 47fabf447514c31386b1ef57677559c15f85c88523b38cb706192b742b628dc1 |
| Reruns alone | test_studio_pages, test_crash_during_approval | 0, 0 | rerun-alone.log | 0c7ad02aba1f686f86555f8ef0653bcdf64a7be32250a2bb7b296401f3265be0 |
| Configure after final merge | cmake --preset windows-msvc | 0 | configure-final.log | c2ec9702a6e9a79a13a63a1d0d9d031ecc81220187d6d4c16299c760729aa260 |
| Release build after final merge | cmake --build --preset windows-msvc-release -j 8 | 0 | build-release-final.log | 6150c7ddce621966ff66f62ff1ca7f4b4d2a1a6ac381ea58029fbcc615b02784 |
| Full ctest after final merge (dc6bef9f) | ctest --preset windows-msvc-release -j 8 | 0 (1291/1291) | full-release-ctest-final.log | 03e9e2437704b2b859a90572cf5878e4482b75ac3aaf7d8fa1e6f0baad4d33ed |

First full run: core.r6_tension_realised, governance.round6_bootstrap and governance.round6_migration failed on main code
(fixed on main by fecadfad and 80484801); test_studio_pages and test_crash_during_approval failed under load and passed alone
(the hung mg_qt_tests process of the timeout was stopped before the final build). The final run after merging main is green.
