# Contract: workspace/stale_edit.h (MG-1623 part)

Namespace `mg::ws`; pure, Qt-free, no service access.

- `std::optional<std::pair<Tick, Tick>> changedRange(const Composition& base, const Composition& prepared)`: the ticks from
  the first to the last note that exists in only one of the two songs (compared per track id by start, duration, pitch,
  velocity and articulation); nullopt when none differs.
- `std::vector<ContextFinding> harmonyFindings(const Composition& base, const Composition& head, Tick begin, Tick end)`: the
  chords and key findings of the bars of `[begin, end)`.
- `std::string harmonyWarning(const Composition& base, const Composition& head, Tick begin, Tick end)`: "" without a finding,
  otherwise "The harmony under this part changed after it was prepared: <findings>."
- `std::string harmonyWarning(const Composition& base, const Composition& head, const Composition& prepared)`: the same for
  `changedRange(base, prepared)`; "" when no note differs.

Studio: the sentence follows the existing refusal text after one space. The existing text is never changed.

Approval inbox: `InboxItem::harmony` holds the sentence for an out-of-date candidate ("" otherwise, or when a version cannot
be read); `InboxItem::text()` ends with it, and a refused approval (`ws.service.stale`, code unchanged) adds it to its message.
