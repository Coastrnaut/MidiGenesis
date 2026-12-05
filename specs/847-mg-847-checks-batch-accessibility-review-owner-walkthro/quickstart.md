# Quickstart: MG-847

```bash
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target mg_repo_check -j 8
build/windows-msvc/Release/mg_repo_check.exe accessibility-review
build/windows-msvc/Release/mg_repo_check.exe owner-walkthrough --self-test
build/windows-msvc/Release/mg_repo_check.exe screenshot-inventory check
ctest --preset windows-msvc-release -R "^(governance\.(accessibility_review|owner_walkthrough|screenshot_inventory)|ux\.screenshot_inventory_plan|governance\.r6_repo_check_batch_parity)" -j 8
```

Expected: the OK lines of contracts/cli.md; 8 tests pass (7 named plus ux.screenshot_inventory_plan).
