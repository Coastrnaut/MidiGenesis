# Contract: inspector findings and --findings (MG-1055)

## Library (include/midigenesis/shell/inspector.h)
- `std::vector<analysis::Finding> inspectorFindings(const Composition& song, const midi::ImportReport* report)` -
  hanging notes (not_estimable once when `report` is null) then register clashes; deterministic order.
- `std::vector<analysis::Finding> findingsForSelection(const Composition& song, const std::vector<analysis::Finding>&,
  const InspectorSelection&)` - filter + order (hard first).
- `inspect()` is unchanged.

## CLI
- `midigenesis adherence FILE (--brief B | --prompt T) [--findings]`: with the flag the document gains
  `"findings": <midigenesis.findings/1>`; exit codes unchanged (0 even with hard findings).
- `studio adherence --plan P [--brief B] --score S [--findings]`: result gains `findings`; params schema adds
  `"findings": {"type": "boolean"}`; output schema lists `findings` as optional.
