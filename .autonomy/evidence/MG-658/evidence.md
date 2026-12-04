# MG-658 (R6-251) evidence: direct tests for Round 5 requirements

Branch `feat/mg-658-test-hardening`, slot-5. Final revision tested: 9d7fafb6 (merge of main at 250eb8fd).
All runs were offline, used 0 USD and made no provider calls. Builds and tests ran at below-normal priority with `-j 8`.

| Step | Command | Exit | Log | sha256 |
|---|---|---|---|---|
| Configure | `cmake --preset windows-msvc` | 0 | configure-final.log | 0d63e486759bf7a9a1461232b475d4eef7e0d152bee002b4c58d0da2b42c83eb |
| Release build | `cmake --build --preset windows-msvc-release -j 8` | 0 | build-release.log | 6d36c8d24d94affabf689ad77fa0ffef22da7136bff49ae81b9df87b21cdedb3 |
| Count check | `ctest --preset windows-msvc-release -N -R "<named regex>"` | 0 | count-check.log (Total Tests: 7) | 358a1af129f5671ce9329dbabdf77d6500af5bae4f6eda84a4728eaf437a808c |
| Named tests | `ctest --preset windows-msvc-release -j 8 -R "<named regex>"` | 0 | named-tests-release.log (7/7 passed) | 15517aa8658883859e18b77a729788f4393695d8359f412ca03ec8fe504c5547 |
| Full Release suite | `ctest --preset windows-msvc-release -j 8` | 8 | full-release-ctest.log (1231/1235 passed) | 5fe5123fff01d699a0afbc32416785c2f53cc28dd36423d35723135ef987d8bb |
| Rerun of the 4 failures, run alone | `ctest --preset windows-msvc-release -j 1 -R "<4 failures>"` | 8 | full-release-rerun.log (2/4 passed) | ab45b18612661ae2763db36861079165cbb5074200aa44c4607cf818f9bc207e |
| Planted defects | scratch runner (see planted-defects.md), at a973c655 | 8 per defect | planted-defects.md | 78250d9a74d5ec4636e097471be055d94c5eea1d33b41cbec4b3cc8f3ddc11c9 |
| Planted defects (machine form) | same | — | planted-defects.json | 1280002c010ec817fab3de387dd37c0bd75f829948c4d642f04d19f6dcbeb068 |

Named regex: `^(core\.lead_rule_idempotent|governance\.round5_journey_record_hygiene|core\.judge_mock_label_everywhere|core\.theme_recurrence_known_answers|unit\.mcp_mgl_registers_bounds|core\.r6_metric_expressive_known_answers|core\.r6_metric_groove_known_answers)$`

## Full suite failures after the final merge of main

| Test | Full run | Alone | Cause |
|---|---|---|---|
| test_studio_pages | Failed | Passed | load |
| usability.task_success_smoke | Failed | Passed | load |
| mcp.r6_promote_merge | Failed | Failed | on main: MG-654 tests predate MG-655 locked-section conflicts; fixed on main in 2569e82e (test files only, not yet in this branch) |
| cli.r6_ws_promote_merge | Failed | Failed | same as above |

This branch changes none of the files involved. The earlier full run at 59f99624 gave 1222/1227, and its 5 load failures passed 5/5 when run alone.
That run's log was superseded by the run above; its WIP commit is 67943d4b in the branch history.

## Other checks

- SC-003: `git diff --stat HEAD^2 HEAD -- src include` after the merge is empty (no product source change).
- core-release build and tests: skipped (B6, gate covers). SC-005 is verified by the lead's gate.
- Checklists: `grep -c "\- \[ \]" specs/658-*/checklists/*.md` gives 0 for build.md (27/27) and requirements.md (16/16).
- FR-013 privacy: the evidence files contain no credentials or tokens. The only user-profile path, a Python interpreter path in an earlier named-test log, was redacted. All remaining paths point inside the slot, the build tree or the Qt install.
