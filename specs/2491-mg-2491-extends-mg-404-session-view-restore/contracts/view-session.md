# Contract: view session additions (MG-2491)

```text
std::size_t reconcileViewSession(ViewSession&, const std::vector<StableId>& trackIds, const std::vector<StableId>& noteIds);
OpeningViewport openingViewport(const std::optional<std::string>& stored);
Result<RestoredView> readViewForBranch(ws::WorkspaceService&, std::string_view branchId);   // errors: ws.store.*
void clampViewSession(ViewSession&, std::int64_t lengthTicks, int rows, int viewportW, int viewportH);
```

JSON: `"selected": [id, ...]` after `"active"`, present only when non-empty. Errors unchanged: shell.view.too_large, shell.view.out_of_range, shell.view.malformed.
