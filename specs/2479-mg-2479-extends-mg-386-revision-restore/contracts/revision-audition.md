# Contract: revision audition (MG-2479)

```text
// include/midigenesis/workspace/revision_audition.h (mg_core, no Qt)
Result<Audition>    beginAudition(WorkspaceService&, std::string_view branch, std::string_view target, PlaybackPosition now);
Result<AuditionEnd> endAudition(WorkspaceService&, std::string_view branch, const Audition&);
Result<BrowseState> browseState(WorkspaceService&, std::string_view branch, PlaybackPosition now);
bool sameBrowseState(const BrowseState&, const BrowseState&);
```

Errors: those of `previewRestore` for the target (ws.restore.unknown, ws.blob.*, ws.envelope.*, ws.version.content), ws.service.branch, ws.store.*. Nothing is written by any function.
