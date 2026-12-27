# Contract: excluded-bar listing (MG-2531)

```text
int contextSongBars(const Composition& c);                                   // context_scope.h, the builder's own count
std::map<StableId, std::string> contextTrackRefs(const Composition& c, const PrivacyPolicy& p);  // the builder's references
Result<ExcludedBarListing> excludedBars(const Composition& c, const ContextScope& scope, const PrivacyPolicy& p);
Status checkExcludedBars(const ExcludedBarListing& l, const Json& context, int songBars);
std::string excludedBarsText(const std::vector<ExcludedBarRow>& rows, int firstSentBar, int lastSentBar);
```

`excludedBars` validates the scope like `buildScopedContext` (same error codes). Sends nothing, reads no key, never reads the
metadata map or note content into the rows. The text speaks of notes ("Notes not sent: ..."): chord symbols and sections
can still be sent. A context cut at its note limit adds a `note_limit` row and its counts (amendment 2026-12-22).
