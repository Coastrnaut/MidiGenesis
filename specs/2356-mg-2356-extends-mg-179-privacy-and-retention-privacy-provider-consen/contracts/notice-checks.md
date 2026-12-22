# Contract: notice checks (mg_core, include/midigenesis/ai/privacy_summary.h)

```cpp
// PrivacySummaryInput gains: bool importedMaterial = false;
std::vector<std::string> noticeStaleIds(const PrivacySummary& shown, const PrivacySummaryInput& current);
std::vector<std::string> noticeDisclosureGaps(const PrivacySummary& notice, std::string_view summaryText);
```

- `send_rights` text: "Imported material (from a MIDI file or a song text) is sent only after you confirm you may send it, each time."
- noticeStaleIds: ids differing in text or sent flag, missing or extra; "retention_facts" when facts, source or date differ;
  "recipient_header" when the recipient or the leaves-this-computer flag differs.
- noticeDisclosureGaps: summary fields with count > 0 whose required words are absent (see research.md map).
- Tests: `backlog.mg2356.ac01` (staleness, 11 inputs flipped, planted stale notice), `backlog.mg2356.ac02` (rights line,
  4 provider kinds unchanged without the flag, planted notice missing the line), `backlog.mg2356.ac03` (disclosure, planted
  composition line without chords). Each prints `planted fault (...): caught` and `mg2356_notice_check <mode>: OK`.
