# Quickstart: MG-600 Review hub

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -R "core.shell_review_hub|test_review_hub" -j 6
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R core.shell_review_hub
```

Expected: `shell_review_hub_check: OK`; `test_review_hub` all pass, including "46/46 Review items within 2 steps" by
keyboard. See [contracts/review-hub.md](contracts/review-hub.md).

## Join seam for the Review page (MG-596)

`buildReviewHub(window, reviewPage, {adoptPages: true})` (src/gui/review_hub_wiring.h) returns the hub; add it to the
Review page container (`StudioPages::addToPage` when MG-596 lands) and route Ctrl+5 to `ReviewHub::showHistory()`.
`adoptPages` moves the Analyze and History pages into Review > Analysis and Review > History and leaves a placeholder in
the Round 3 workspace stack, so it belongs with the change that retires those two workspaces. Until the join, nothing in
the running studio calls `buildReviewHub`; the hub is exercised by `test_review_hub`.
